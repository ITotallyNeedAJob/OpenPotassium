// Export resolver — reconstruction of sub_14115F7D2 / sub_14115F614.
//
// The original does not call GetProcAddress. It walks the export directory of
// an already-mapped image by hand, binary-searches the name pointer table with
// a case-sensitive compare, translates the hit into an ordinal, and follows
// forwarded exports recursively — including forwarders that name an ordinal
// with the #NNN spelling.
//
// Two behaviours differ from the real GetProcAddress and matter:
//   * a forwarder to a module already loaded resolves through the cached
//     module handle, not through a fresh LoadLibrary
//   * a forwarder that names a different module recurses into this same
//     function with the *name after the dot*, so the recursion depth is the
//     length of the forwarder chain
#include "export_resolver.hpp"
#include "string_cipher.hpp"

namespace potassium {
namespace {

constexpr uint16_t kMZMagic    = 0x5A4D;
constexpr uint32_t kPEMagic    = 0x00004550;
constexpr int      kExportNameLeeway = 0xFFFF;  // 64 KiB: above this the name is an ordinal

// The compare is the hot path — it runs once per binary-search step.
// `keyed` selects the XOR variant; the resolver passes it through unchanged so
// the caller can compare an encrypted literal against a plain export name.
int NameCompare(const uint8_t* a, const uint8_t* b, bool keyed) {
    const uint8_t* start = a;
    uint8_t ca;
    uint8_t cb;
    do {
        ca = *a++;
        cb = *b++;
        if (keyed) {
            const uint32_t offset = static_cast<uint32_t>(a - start) - 1u;
            ca ^= CipherByte(offset);
        }
    } while (ca != 0 && ca == cb);
    if (ca < cb) return -1;
    return ca > cb ? 1 : 0;
}

// Returns the module handle if `name` is already resident, else loads it.
// The original tries GetModuleHandleA first so a forwarder into ntdll.dll does
// not bump a reference count it never releases.
HMODULE AcquireModule(const char* name) {
    HMODULE handle = GetModuleHandleA(name);
    if (handle == nullptr) handle = LoadLibraryA(name);
    return handle;
}

}  // namespace

FARPROC ResolveExport(HMODULE module, const uint8_t* procName, uint8_t keyed) {
    if (module == nullptr || procName == nullptr) return nullptr;
    if (*reinterpret_cast<const uint16_t*>(module) != kMZMagic) return nullptr;

    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(
        reinterpret_cast<const uint8_t*>(module) + dos->e_lfanew);
    if (nt->Signature != kPEMagic) return nullptr;

    const IMAGE_DATA_DIRECTORY& dir =
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (dir.VirtualAddress == 0) return nullptr;

    const auto* exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(
        reinterpret_cast<const uint8_t*>(module) + dir.VirtualAddress);

    uint32_t ordinal = 0;
    if (reinterpret_cast<uintptr_t>(procName) > kExportNameLeeway) {
        // Named import: binary-search the sorted name pointer table.
        if (exports->NumberOfNames == 0) return nullptr;
        const auto* names = reinterpret_cast<const uint32_t*>(
            reinterpret_cast<const uint8_t*>(module) + exports->AddressOfNames);

        int32_t lo = 0;
        int32_t hi = static_cast<int32_t>(exports->NumberOfNames) - 1;
        while (lo <= hi) {
            const int32_t mid = (lo + hi) >> 1;
            const auto* candidate = reinterpret_cast<const uint8_t*>(module) + names[mid];
            const int cmp = NameCompare(procName, candidate, keyed != 0);
            if (cmp < 0) {
                hi = mid - 1;
            } else if (cmp > 0) {
                lo = mid + 1;
            } else {
                ordinal = *reinterpret_cast<const uint16_t*>(
                    reinterpret_cast<const uint8_t*>(module) +
                    exports->AddressOfNameOrdinals + 2 * mid);
                break;
            }
        }
        if (lo > hi && ordinal == 0) {
            // Nothing matched. 0xFFFFFFFF then fails the bound check below.
            ordinal = 0xFFFFFFFFu;
        }
    } else {
        ordinal = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(procName)) -
                  exports->Base;
    }

    if (ordinal >= exports->NumberOfFunctions) return nullptr;

    const uint32_t rva = reinterpret_cast<const uint32_t*>(
        reinterpret_cast<const uint8_t*>(module) + exports->AddressOfFunctions)[ordinal];
    if (rva == 0) return nullptr;

    // A function RVA that lands inside the export directory is a forwarder.
    if (rva >= dir.VirtualAddress && rva < dir.VirtualAddress + dir.Size) {
        const char* forwarder = reinterpret_cast<const char*>(module) + rva;
        const char* dot = std::strchr(forwarder, '.');
        if (dot == nullptr) return nullptr;

        char moduleName[MAX_PATH] = {};
        const size_t prefix = static_cast<size_t>(dot - forwarder);
        if (prefix >= MAX_PATH) return nullptr;
        std::memcpy(moduleName, forwarder, prefix);
        moduleName[prefix] = '\0';

        HMODULE target = AcquireModule(moduleName);
        if (target == nullptr) return nullptr;

        const char* after = dot + 1;
        // '#123' is an ordinal forwarder; anything else is a name.
        if (after[0] == '#') {
            uint32_t value = 0;
            for (const char* p = after + 1; *p >= '0' && *p <= '9'; ++p) {
                value = value * 10u + static_cast<uint32_t>(*p - '0');
            }
            return ResolveExport(target, reinterpret_cast<const uint8_t*>(
                                 static_cast<uintptr_t>(value)), keyed);
        }
        return ResolveExport(target, reinterpret_cast<const uint8_t*>(after), keyed);
    }

    return reinterpret_cast<FARPROC>(reinterpret_cast<uint8_t*>(module) + rva);
}

}  // namespace potassium