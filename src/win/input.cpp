// potassium-src/src/win/input.cpp
// Reconstruction of the input glue.
//
// Original address map:
//   sub_1802C46F0     966 bytes   raw-input re-registration + displacement log
//   sub_1800E2920     473 bytes   keybind widget capture
//   sub_1800D6ED0     714 bytes   per-frame mouse / foreground tracking
//   sub_180185870                 sort by usage page
//   sub_1802C6710                 commit displacement list
//   sub_1804F6BC8                 global: displaced registration vector
//   dword_1804F6C18               global: the armed keybind marker
//
// The overlay does not poll GetAsyncKeyState for the features themselves -- that
// would miss input delivered while the game window has focus. It asks the OS to
// deliver raw input to a sink window instead. That is why 0x1802C46F0 exists at
// all, and why it has to remember what it displaced: RegisterRawInputDevices
// replaces the registration for a usage page outright, so failing to restore
// leaves the host without input.
//
// The structs below are mirrors, not reconstructions: every field is placed by
// an offset recovered from the disassembly and pinned by a static_assert. None
// of them is ever instantiated -- they exist only so the bodies can say
// `ctx->cursor_locked` instead of `*(bool*)((char*)ctx + 0xBB)`. The largest is
// 5 KB, which costs nothing as a cast target and would be unacceptable as a
// local.

#include "Input.h"

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace potassium::win {
namespace {

// HID usages, from hidusage.h:
//   0x01 / 0x02   Generic Desktop / Mouse
//   0x01 / 0x06   Generic Desktop / Keyboard
// The binary tests `((usage - 2) & 0xFFFB) == 0`, a branchless way to say
// `usage == 2 || usage == 6`.
constexpr USHORT kUsagePageGeneric = 0x01;
constexpr USHORT kUsageMouse = 0x02;
constexpr USHORT kUsageKeyboard = 0x06;

constexpr DWORD kInputSink = RIDEV_INPUTSINK;

// The size the binary passes to both enumeration calls: 0x10, hard-coded
// because RAWINPUTDEVICE is 16 bytes.
constexpr UINT kDeviceSize = sizeof(RAWINPUTDEVICE);

}  // namespace

// --- mirrored layouts ------------------------------------------------------
//
// At namespace scope, not in the anonymous namespace: the header forward-declares
// these names in potassium::win, and a definition inside an unnamed namespace
// would be a different type.

// The overlay's own context, passed as a1 to 0x1800D6ED0.
struct Context {
    std::uint32_t flags;  // +0x000, bit 0x400 = cursor position is screen space

    std::byte reserved0[0x0A0 - 0x004];
    HWND      window;  // +0x0A0

    std::byte reserved1[0x0BB - 0x0A8];
    bool      cursor_locked;  // +0x0BB

    std::byte reserved2[0x0E0 - 0x0BC];
    void*     device_store;  // +0x0E0
    float     cursor_pos[2]; // +0x0E8, client space unless flags & 0x400

    std::byte reserved3[0x0BA9 - 0x0F0];
    bool      raw_tracking;  // +0x0BA9
};
static_assert(offsetof(Context, flags) == 0x000, "Context::flags");
static_assert(offsetof(Context, window) == 0x0A0, "Context::window");
static_assert(offsetof(Context, cursor_locked) == 0x0BB, "Context::cursor_locked");
static_assert(offsetof(Context, device_store) == 0x0E0, "Context::device_store");
static_assert(offsetof(Context, cursor_pos) == 0x0E8, "Context::cursor_pos");
static_assert(offsetof(Context, raw_tracking) == 0x0BA9, "Context::raw_tracking");

// One entry in the per-frame window list. The binary reaches the HWND through
// `*((HWND*)*v8 + 9)`, i.e. +0x48 of the pointed-to object, and the device id
// through `*(DWORD*)entry`, i.e. +0.
struct InputEntry {
    std::int32_t device_id;  // +0x00

    std::byte reserved[0x48 - 0x04];
    HWND      window;  // +0x48
};
static_assert(offsetof(InputEntry, device_id) == 0x00, "InputEntry::device_id");
static_assert(offsetof(InputEntry, window) == 0x48, "InputEntry::window");

// The per-frame input state, passed as a2.
struct InputState {
    std::byte reserved0[0x118];
    std::int32_t hwnd_count;  // +0x118

    std::byte reserved1[0x120 - 0x11C];
    InputEntry** entries;  // +0x120
};
static_assert(offsetof(InputState, hwnd_count) == 0x118, "InputState::hwnd_count");
static_assert(offsetof(InputState, entries) == 0x120, "InputState::entries");

// The record is 28 bytes with the qword at +4, i.e. unaligned. pack(4) is the
// smallest packing that reproduces the binary's layout; natural alignment would
// pad it to 32 and the count arithmetic would walk off the end.
#pragma pack(push, 4)
struct DeviceRecord {
    std::int32_t  type;  // 4 = pointer moved to a different device
    std::int32_t  pad0;
    std::int32_t  pad1;
    std::int32_t  device_id;
    std::uint64_t spare0;
    std::int32_t  spare1;
};
#pragma pack(pop)
static_assert(sizeof(DeviceRecord) == 28, "28-byte raw-input record");
static_assert(offsetof(DeviceRecord, device_id) == 12, "DeviceRecord::device_id");

// The device-tracking store, reached through Context::device_store. Its vector
// sits near the end of a 5 KB object, which is why it is a mirror and never a
// local.
struct DeviceStore {
    std::byte    reserved0[0x10C];
    std::int32_t fallback_id;  // +0x10C

    std::byte     reserved1[0x1420 - 0x110];
    std::int32_t  count;     // +0x1420
    std::int32_t  capacity;  // +0x1424
    DeviceRecord* data;      // +0x1428
};
static_assert(offsetof(DeviceStore, fallback_id) == 0x10C, "DeviceStore::fallback_id");
static_assert(offsetof(DeviceStore, count) == 0x1420, "DeviceStore::count");
static_assert(offsetof(DeviceStore, capacity) == 0x1424, "DeviceStore::capacity");
static_assert(offsetof(DeviceStore, data) == 0x1428, "DeviceStore::data");

namespace {

// --- raw input -------------------------------------------------------------

std::vector<RAWINPUTDEVICE> g_displaced;
bool                        g_registered = false;

void sort_devices(std::vector<RAWINPUTDEVICE>& devices) {
    std::sort(devices.begin(), devices.end(),
              [](const RAWINPUTDEVICE& a, const RAWINPUTDEVICE& b) {
                  if (a.usUsagePage != b.usUsagePage) return a.usUsagePage < b.usUsagePage;
                  return a.usUsage < b.usUsage;
              });
}

bool contains(const std::vector<RAWINPUTDEVICE>& devices, const RAWINPUTDEVICE& needle) {
    return std::any_of(devices.begin(), devices.end(), [&](const RAWINPUTDEVICE& d) {
        return d.usUsagePage == needle.usUsagePage && d.usUsage == needle.usUsage;
    });
}

// --- keybind ---------------------------------------------------------------

// dword_1804F6C18. One global, not one per row: only a single bind can be
// armed at a time, which is correct for a rebind UI and is also why the value
// is an event id rather than a bool.
std::uint32_t g_armed_event = 0;

// The device id of the last type-4 record, or the store's fallback. Walks
// backwards because the newest record wins.
int last_device_id(const DeviceStore& store) {
    if (store.data == nullptr) return store.fallback_id;
    for (std::int32_t i = store.count - 1; i >= 0; --i) {
        if (store.data[i].type == 4) return store.data[i].device_id;
    }
    return store.fallback_id;
}

// Appends one record, growing at 1.5x with a floor of 8. This is sub_1800C3880's
// growth policy, kept because the store's capacity is part of its state.
void append_record(DeviceStore& store, const DeviceRecord& record) {
    if (store.count == store.capacity) {
        const std::int32_t grown_to = store.capacity != 0 ? store.capacity + store.capacity / 2 : 8;
        const std::int32_t next = grown_to > store.count + 1 ? grown_to : store.count + 1;
        auto* resized = static_cast<DeviceRecord*>(
            std::realloc(store.data, static_cast<std::size_t>(next) * sizeof(DeviceRecord)));
        if (resized == nullptr) return;
        store.data = resized;
        store.capacity = next;
    }
    store.data[store.count++] = record;
}

}  // namespace

bool refresh_raw_input() {
    UINT count = 0;
    if (::GetRegisteredRawInputDevices(nullptr, &count, kDeviceSize) == static_cast<UINT>(-1)) {
        return false;
    }
    if (count == 0) return false;

    std::vector<RAWINPUTDEVICE> current(count);
    if (::GetRegisteredRawInputDevices(current.data(), &count, kDeviceSize) ==
        static_cast<UINT>(-1)) {
        return false;
    }
    current.resize(count);
    sort_devices(current);

    std::vector<RAWINPUTDEVICE> wanted;
    wanted.reserve(2);

    for (const RAWINPUTDEVICE& device : current) {
        if (device.usUsagePage != kUsagePageGeneric) continue;
        if (device.usUsage != kUsageMouse && device.usUsage != kUsageKeyboard) continue;

        // Ask for the collection as a sink. hwndTarget stays null: the sink
        // window is resolved by the message pump, not by the registration.
        RAWINPUTDEVICE sink{};
        sink.usUsagePage = kUsagePageGeneric;
        sink.usUsage = device.usUsage;
        sink.dwFlags = kInputSink;
        sink.hwndTarget = nullptr;
        wanted.push_back(sink);

        // Remember the host's own registration only once.
        if (!contains(g_displaced, device)) g_displaced.push_back(device);
    }

    if (wanted.empty()) return false;

    if (!::RegisterRawInputDevices(wanted.data(), static_cast<UINT>(wanted.size()),
                                   kDeviceSize)) {
        // Nothing changed, so nothing needs restoring.
        g_displaced.clear();
        return false;
    }

    g_registered = true;
    return true;
}

void restore_raw_input() {
    if (!g_registered || g_displaced.empty()) return;
    ::RegisterRawInputDevices(g_displaced.data(), static_cast<UINT>(g_displaced.size()),
                              kDeviceSize);
    g_displaced.clear();
    g_registered = false;
}

const char* keybind_label(std::uint32_t event_id, std::uint32_t binding) {
    // "..." while armed, "None" when unbound, otherwise the key name. The binary
    // formats the name into a 0x20-byte stack buffer; the name table itself is
    // outside this function, so the reconstruction returns the placeholder and
    // leaves the lookup to the caller.
    if (g_armed_event == event_id) return "...";
    if (binding == 0) return "None";
    return nullptr;  // caller resolves the key name
}

void reset_keybind_capture() { g_armed_event = 0; }

bool capture_key(std::uint32_t event_id, bool clicked, std::uint32_t* binding) {
    if (binding == nullptr) return false;

    // Step 1. Were we already armed when this frame started? The comparison is
    // against the *current* event id, not a stored boolean, so arming survives
    // any number of frames in which no new input arrives -- and is broken by the
    // first one that does. In practice that means the capture engages once the
    // user stops moving the mouse after clicking, which is the behaviour you
    // want and is not obvious from the code.
    const bool was_armed = (g_armed_event == event_id);

    // Step 2. The widget draws keybind_label(...) and hit-tests itself. A click
    // re-arms against the newest event id, which is why a moving cursor keeps
    // pushing the arm forward instead of capturing.
    if (clicked) g_armed_event = event_id;

    // Step 3. Nothing to do unless we were armed on entry. This is the step that
    // makes the arming click cost one frame.
    if (!was_armed) return false;

    // Step 4. Scan every virtual key. The binary unrolls 1, 2, 4, 5, 6 and then
    // loops 1..255; the effect is a plain full scan, first pressed key wins.
    for (int vk = 1; vk < 256; ++vk) {
        if (::GetAsyncKeyState(vk) < 0) {
            // VK_ESCAPE clears the bind instead of binding Escape, because
            // otherwise there is no way out of the capture without rebinding.
            *binding = (vk == VK_ESCAPE) ? 0u : static_cast<std::uint32_t>(vk);
            g_armed_event = 0;
            return true;
        }
    }

    // Step 5. Nothing pressed. The binary disarms here when the capture window
    // has lost mouse ownership; that test needs the overlay's window state, so
    // the arm is left in place and the next frame retries.
    return false;
}

void update_mouse_data(Context* ctx, InputState* input) {
    if (ctx == nullptr) return;
    if (ctx->window == nullptr) return;

    POINT cursor{};
    const BOOL have_cursor = ::GetCursorPos(&cursor);

    // If the cursor is locked, drive it back to the stored position every frame.
    // The 0x400 flag means the stored position is already screen space, so the
    // ClientToScreen is skipped.
    if (ctx->cursor_locked) {
        POINT target{static_cast<LONG>(ctx->cursor_pos[0]), static_cast<LONG>(ctx->cursor_pos[1])};
        if ((ctx->flags & 0x400) == 0) {
            ::ClientToScreen(ctx->window, &target);
        }
        ::SetCursorPos(target.x, target.y);

        // Re-read: if the lock was cleared by the write above, this frame is
        // done. The binary re-tests the same byte for exactly this reason.
        if (ctx->cursor_locked) return;
    }

    if (!have_cursor) return;
    if (!ctx->raw_tracking) return;

    // Resolve which device is under the cursor.
    const HWND under = ::WindowFromPoint(cursor);
    if (under == nullptr) return;

    if (input == nullptr || input->entries == nullptr || input->hwnd_count <= 0) return;

    int device = 0;
    for (std::int32_t i = 0; i < input->hwnd_count; ++i) {
        const InputEntry* entry = input->entries[i];
        if (entry == nullptr) continue;
        if (entry->window == under) {
            device = entry->device_id;
            break;
        }
    }
    if (device == 0) return;

    auto* store = static_cast<DeviceStore*>(ctx->device_store);
    if (store == nullptr) return;

    if (last_device_id(*store) == device) return;

    DeviceRecord record{};
    record.type = 4;
    record.device_id = device;
    append_record(*store, record);
}

}  // namespace potassium::win
