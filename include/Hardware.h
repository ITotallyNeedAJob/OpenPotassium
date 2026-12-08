#pragma once
// HWID module. Reconstructed from 0x1801FBD50 (8,538 bytes, the largest app
// function in the module), 0x1801FB810 (SMBIOS/disk serial via IOCTL),
// 0x1801FB010 (registry value reads), and 0x180337530 (MoveFileExW).
//
// What it collects, in call order:
//   1. Volume serial + volume label + volume filesystem name (GetVolumeInformationW
//      per drive letter A..Z, skipping ERROR_NOT_READY).
//   2. Machine GUID (HKLM\SOFTWARE\Microsoft\Cryptography\MachineGuid,
//      RegGetValueW with RRF_RT_REG_SZ).
//   3. Computer name (GetComputerNameA) and BIOS identifiers (ProductId,
//      BIOSVersion) through RegGetValueW.
//   4. Physical drive serial number (\\.\PhysicalDrive0, IOCTL 0x2D1400 =
//      IOCTL_STORAGE_QUERY_PROPERTY with StorageDeviceProperty).
//   5. Volume UUID / disk signature via the same storage property path.
//
// Each field is folded through the string hash below and concatenated as
// "<field>" .. with a separator written between the components. Component
// failure is not fatal: the failing field contributes the literal "Unknown"
// (0x1801FBD50 pushes it before CreateFileA fails in 0x1801FB810).

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace potassium::hwid {

// Registered as the worker-callback result type in the original: the module
// returns the identifier where the engine expects the licence key.
using Identifier = std::string;

struct VolumeFingerprint {
    std::string root;       // "C:\"
    std::string label;
    std::string filesystem;
    std::uint32_t serial = 0;
};

struct PhysicalDriveInfo {
    std::string model;      // STORAGE_DEVICE_DESCRIPTOR.product_id
    std::string serial;     // STORAGE_DEVICE_DESCRIPTOR.serial_number
    std::string path;       // "\\.\PhysicalDrive0"
    bool valid = false;
};

class Collector {
public:
    Collector();
    ~Collector();

    // Full identifier. Idempotent: the first call computes and caches.
    const Identifier& identifier();

    // Individual components, exposed so the executor's UI can show them.
    std::vector<VolumeFingerprint> volumes();
    PhysicalDriveInfo               primary_drive();
    std::string                     machine_guid();
    std::string                     computer_name();
    std::string                     bios_product_id();
    std::string                     bios_version();

private:
    void recompute();
    std::string fold_fields() const;

    Identifier              cached_;
    bool                    computed_ = false;
    std::vector<VolumeFingerprint> volumes_;
    PhysicalDriveInfo       drive_{};
    std::string             machine_guid_;
    std::string             computer_name_;
    std::string             product_id_;
    std::string             bios_version_;
};

// 0x1801FB810 — storage property query for one drive index. Returns an empty
// struct when CreateFileA fails or the first DeviceIoControl returns no length.
PhysicalDriveInfo query_physical_drive(int index);

// 0x1801FB010 — RegGetValueW wrapper that throws the module's exception type on
// failure. Returns UTF-8; an empty result means the value existed but was empty.
std::string read_registry_string(void* key, std::wstring_view value_name);

// 0x180337530 — atomic replace used when the collector rewrites its cache file.
bool replace_file(const std::wstring& source, const std::wstring& destination);

}  // namespace potassium::hwid
