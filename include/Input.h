#pragma once
// Input surface. Reconstructed from the three functions that sit between the
// Win32 message pump and the overlay's own input state.
//
// The interesting one is refresh_raw_input. When the overlay is not focused it
// still needs to see mouse and keyboard, so it re-registers both HID collections
// with RIDEV_INPUTSINK and keeps a record of what was registered before, so the
// registrations can be put back when the overlay closes.

#include <cstdint>

namespace potassium::win {

// Opaque mirrors of the client's own structs. Defined in input.cpp with an
// offsetof assert per field; only forward-declared here because nothing outside
// that unit may touch the layout.
struct Context;
struct InputState;

// 0x1802C46F0. Re-registers the generic mouse and keyboard collections with
// RIDEV_INPUTSINK. Devices that were already registered by the host are captured
// into a displacement list first, because RegisterRawInputDevices replaces the
// flags wholesale rather than merging them. Returns false when the enumeration
// or the registration failed, in which case nothing was changed.
bool refresh_raw_input();

// 0x1802C46F0's restore half. Puts the displaced registrations back.
void restore_raw_input();

// 0x1800E2920, split in two.
//
// keybind_label is the draw half: "..." while armed, "None" when unbound, and
// null when the caller should resolve and show the key name. The binary formats
// that name into a 0x20-byte stack buffer; the name table lives outside the
// function, so the lookup is the caller's job.
const char* keybind_label(std::uint32_t event_id, std::uint32_t binding);

// capture_key is the update half.
//
// `event_id` is the sequence number of the most recent input event, 0 when the
// queue is empty -- the binary reads it as the last element of the input-event
// queue. `clicked` is the widget's hit test for this frame. Returns true on the
// frame a key is captured; VK_ESCAPE clears the bind rather than binding Escape.
bool capture_key(std::uint32_t event_id, bool clicked, std::uint32_t* binding);

// Clears the armed marker. The binary keeps it in a single global; tests need to
// start from a known state.
void reset_keybind_capture();

// 0x1800D6ED0. Per-frame mouse bookkeeping: the cursor lock the aim features
// drive, foreground-window resolution, and the raw-input device-change record.
void update_mouse_data(Context* context, InputState* input);

}  // namespace potassium::win
