// potassium-src/src/win/hwid.cpp
// Reconstruction of 0x1801FBD50 (collector), 0x1801FB810 (physical drive),
// 0x1801FB010 (registry), 0x180337530 (atomic replace).
//
// Original address map:
//   sub_1801FBD50  entry, 8,538 bytes   volume + machine + drive fold
//   sub_1801FB810   1320 bytes          \\.\PhysicalDrive0 STORAGE_DEVICE_DESCRIPTOR
//   sub_1801FB010   1445 bytes          RegGetValueW with ERROR_MORE_DATA retry loop
//   sub_180337530    262 bytes          MoveFileExW(MOVEFILE_REPLACE_EXISTING)

#include "Hardware.h"

#include <windows.h>
#include <winioctl.h>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstring>
#include <format>
#include <string>

namespace potassium::hwid {
namespace {

constexpr wchar_t kMachineGuidKey[] = L"SOFTWARE\\Microsoft\\Cryptography";
constexpr wchar_t kMachineGuidValue[] = L"MachineGuid";
constexpr wchar_t kHardwareKey[] = L"HARDWARE\\DESCRIPTION\\System\\BIOS";
constexpr wchar_t kProductIdValue[] = L"ProductId";
constexpr wchar_t kBiosVersionValue[] = L"BIOSVersion";

// 0x2D1400 = CTL_CODE(IOCTL_STORAGE_BASE, 0x21, METHOD_BUFFERED, FILE_ANY_ACCESS)
constexpr DWORD kStorageQueryProperty = 0x2D1400;
constexpr DWORD kStorageDeviceProperty = 0;

// 0x1801FB810 pushes this before CreateFileA and folds it again on every
// failure branch, so every failed field reads the same.
inline constexpr std::string_view kUnknown = "Unknown";

// Fields are joined with a NUL so an empty component cannot collapse two
// neighbours into the same identifier.
inline constexpr char kSeparator = '\0';

std::string narrow(std::wstring_view in) {
    if (in.empty()) return {};
    const int need = ::WideCharToMultiByte(CP_UTF8, 0, in.data(), static_cast<int>(in.size()),
                                           nullptr, 0, nullptr, nullptr);
    if (need <= 0) return {};
    std::string out(static_cast<std::size_t>(need), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, in.data(), static_cast<int>(in.size()), out.data(), need,
                          nullptr, nullptr);
    return out;
}

std::wstring widen(std::string_view in) {
    if (in.empty()) return {};
    const int need = ::MultiByteToWideChar(CP_UTF8, 0, in.data(), static_cast<int>(in.size()),
                                           nullptr, 0);
    if (need <= 0) return {};
    std::wstring out(static_cast<std::size_t>(need), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, in.data(), static_cast<int>(in.size()), out.data(), need);
    return out;
}

// STORAGE_PROPERTY_QUERY: PropertyId, QueryType, (padding), AdditionalParameters[1]
struct StorageQuery {
    DWORD property_id = static_cast<DWORD>(kStorageDeviceProperty);
    DWORD query_type = 0;  // PropertyStandardQuery
    BYTE  extra[1] = {0};
};

// The three registry reads on the hot path all use RRF_RT_REG_SZ with a
// two-pass size query, the same shape 0x1801FB010 compiles to.
std::wstring reg_string(HKEY root, const wchar_t* subkey, const wchar_t* value) {
    DWORD bytes = 0;
    LSTATUS st = ::RegGetValueW(root, subkey, value,
                                RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, nullptr, &bytes);
    if (st != ERROR_SUCCESS || bytes < sizeof(wchar_t)) return {};

    std::wstring buf(bytes / sizeof(wchar_t), L'\0');
    for (int attempt = 0; attempt < 4; ++attempt) {
        DWORD got = bytes;
        st = ::RegGetValueW(root, subkey, value, RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr,
                            buf.data(), &got);
        if (st == ERROR_SUCCESS) {
            buf.resize(got / sizeof(wchar_t));
            while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
            return buf;
        }
        if (st != ERROR_MORE_DATA) return {};
        bytes = got;
        buf.assign(bytes / sizeof(wchar_t), L'\0');
    }
    return {};
}

std::string trim(std::string s) {
    auto not_space = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

// Reads a NUL-terminated CHAR string out of a STORAGE_DEVICE_DESCRIPTOR at the
// given offset. Offset 0 means "absent".
std::string descriptor_string(const BYTE* base, DWORD total, DWORD offset) {
    if (offset == 0 || offset >= total) return {};
    const char* p = reinterpret_cast<const char*>(base + offset);
    const std::size_t room = total - offset;
    const std::size_t len = ::strnlen(p, room);
    return trim(std::string(p, len));
}

}  // namespace

PhysicalDriveInfo query_physical_drive(int index) {
    PhysicalDriveInfo info{};
    info.path = std::format("\\\\.\\PhysicalDrive{}", index);

    HANDLE h = ::CreateFileA(info.path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                             OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        info.serial = std::string(kUnknown);
        return info;
    }

    struct HandleGuard {
        HANDLE h;
        ~HandleGuard() {
            if (h != INVALID_HANDLE_VALUE && h != nullptr) ::CloseHandle(h);
        }
    } guard{h};

    StorageQuery query{};

    // Pass 1: the returned length lives in the high DWORD of the 8-byte output.
    DWORD out_len = 0;
    char  size_buf[8] = {};
    DWORD returned = 0;
    if (!::DeviceIoControl(h, kStorageQueryProperty, &query, sizeof(query) - 3, size_buf,
                           sizeof(size_buf), &returned, nullptr)) {
        info.serial = std::string(kUnknown);
        return info;
    }

    DWORD bytes_needed = 0;
    std::memcpy(&bytes_needed, size_buf + 4, sizeof(bytes_needed));
    if (bytes_needed == 0 || bytes_needed > (1u << 20)) {
        info.serial = std::string(kUnknown);
        return info;
    }

    // Pass 2: the descriptor itself. The client reads v9[8] -- the dword at +0x20,
    // which is SerialNumberOffset in STORAGE_DEVICE_DESCRIPTOR -- and treats 0 as
    // "no serial", falling back to the same Unknown literal used on open failure.
    std::string buffer(bytes_needed, '\0');
    if (!::DeviceIoControl(h, kStorageQueryProperty, &query, sizeof(query) - 3, buffer.data(),
                           bytes_needed, &out_len, nullptr)) {
        info.serial = std::string(kUnknown);
        return info;
    }

    const auto* desc = reinterpret_cast<const STORAGE_DEVICE_DESCRIPTOR*>(buffer.data());
    if (desc->Version >= sizeof(STORAGE_DEVICE_DESCRIPTOR) - 2) {
        info.serial = descriptor_string(reinterpret_cast<const BYTE*>(buffer.data()), out_len,
                                        desc->SerialNumberOffset);
        info.model = descriptor_string(reinterpret_cast<const BYTE*>(buffer.data()), out_len,
                                       desc->ProductIdOffset);
    }

    if (info.serial.empty()) info.serial = std::string(kUnknown);
    info.valid = info.serial != kUnknown;
    return info;
}

std::string read_registry_string(void* key, std::wstring_view value_name) {
    if (key == nullptr || value_name.empty()) return {};
    const std::wstring name(value_name);

    DWORD bytes = 0;
    LSTATUS st = ::RegGetValueW(static_cast<HKEY>(key), nullptr, name.c_str(), RRF_RT_REG_SZ,
                                nullptr, nullptr, &bytes);
    if (st != ERROR_SUCCESS || bytes < sizeof(wchar_t)) return {};

    std::wstring buf(bytes / sizeof(wchar_t), L'\0');
    for (int attempt = 0; attempt < 8; ++attempt) {
        DWORD got = bytes;
        st = ::RegGetValueW(static_cast<HKEY>(key), nullptr, name.c_str(), RRF_RT_REG_SZ, nullptr,
                            buf.data(), &got);
        if (st == ERROR_SUCCESS) {
            buf.resize(got / sizeof(wchar_t));
            while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
            return narrow(buf);
        }
        if (st != ERROR_MORE_DATA) return {};
        bytes = got;
        buf.assign(bytes / sizeof(wchar_t), L'\0');
    }
    return {};
}

bool replace_file(const std::wstring& source, const std::wstring& destination) {
    if (source.empty() || destination.empty()) return false;
    return ::MoveFileExW(source.c_str(), destination.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

Collector::Collector() = default;
Collector::~Collector() = default;

// Each GetVolumeInformationW call walks one drive letter. ERROR_NOT_READY means
// a removable drive with no media and is skipped silently; every other failure
// contributes nothing to the fold.
std::vector<VolumeFingerprint> Collector::volumes() {
    if (!volumes_.empty()) return volumes_;

    std::array<wchar_t, 4> root = {L'C', L':', L'\\', L'\0'};
    for (wchar_t letter = L'A'; letter <= L'Z'; ++letter) {
        root[0] = letter;
        wchar_t label[MAX_PATH + 1] = {};
        wchar_t fs_name[MAX_PATH + 1] = {};
        DWORD   serial = 0;
        DWORD   max_component = 0;
        DWORD   flags = 0;

        if (!::GetVolumeInformationW(root.data(), label, MAX_PATH, &serial, &max_component, &flags,
                                     fs_name, MAX_PATH)) {
            continue;
        }

        VolumeFingerprint fp{};
        fp.root = narrow(std::wstring_view(root.data(), 3));
        fp.label = narrow(label);
        fp.filesystem = narrow(fs_name);
        fp.serial = serial;
        volumes_.push_back(std::move(fp));
    }
    return volumes_;
}

PhysicalDriveInfo Collector::primary_drive() {
    if (!drive_.valid) drive_ = query_physical_drive(0);
    return drive_;
}

std::string Collector::machine_guid() {
    if (machine_guid_.empty()) {
        const std::wstring guid = reg_string(HKEY_LOCAL_MACHINE, kMachineGuidKey, kMachineGuidValue);
        machine_guid_ = guid.empty() ? std::string(kUnknown) : narrow(guid);
    }
    return machine_guid_;
}

std::string Collector::computer_name() {
    if (!computer_name_.empty()) return computer_name_;

    std::array<char, MAX_COMPUTERNAME_LENGTH + 1> name{};
    DWORD size = static_cast<DWORD>(name.size());
    if (::GetComputerNameA(name.data(), &size)) {
        computer_name_.assign(name.data(), static_cast<std::size_t>(size));
    } else {
        computer_name_ = std::string(kUnknown);
    }
    return computer_name_;
}

std::string Collector::bios_product_id() {
    if (product_id_.empty()) {
        const std::wstring v = reg_string(HKEY_LOCAL_MACHINE, kHardwareKey, kProductIdValue);
        product_id_ = v.empty() ? std::string(kUnknown) : narrow(v);
    }
    return product_id_;
}

std::string Collector::bios_version() {
    if (bios_version_.empty()) {
        const std::wstring v = reg_string(HKEY_LOCAL_MACHINE, kHardwareKey, kBiosVersionValue);
        bios_version_ = v.empty() ? std::string(kUnknown) : narrow(v);
    }
    return bios_version_;
}

// Fixed field order. The separator is written before every component except the
// first, exactly like the original's append loop; "Unknown" is a real component
// and not a placeholder that gets filtered out.
std::string Collector::fold_fields() const {
    std::string out;
    auto append = [&out](std::string_view field) {
        if (!out.empty()) out.push_back(kSeparator);
        out.append(field);
    };

    for (const auto& vol : volumes_) append(vol.root);
    if (volumes_.empty()) append(kUnknown);

    append(computer_name_);
    append(machine_guid_);
    append(drive_.valid ? drive_.serial : std::string(kUnknown));
    append(product_id_);
    append(bios_version_);
    return out;
}

void Collector::recompute() {
    volumes();
    primary_drive();
    machine_guid();
    computer_name();
    bios_product_id();
    bios_version();
    cached_ = fold_fields();
    computed_ = true;
}

const Identifier& Collector::identifier() {
    if (!computed_) recompute();
    return cached_;
}

}  // namespace potassium::hwid
