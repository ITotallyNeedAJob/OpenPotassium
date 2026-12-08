// potassium-src/src/executor/guard.cpp
// Reconstruction of 0x18029E470 -- the purchase gate.
//
// Original address map:
//   sub_18029E470   1404 bytes, 180 lines   call-site dispatch + purchase modal
//   sub_180288B70   settings lookup          (key, out) -> bool
//   sub_180196CE0   warn sink                (instance, text)
//   sub_180195510   instance teardown
//   sub_18010E100   handle accessor
//   sub_1801A3C10   result-slot allocator
//   sub_1804FEF58   the call-site map, a std::map red-black tree
//   sub_1804FEE88   the settings map root
//
// The four strings the function needs are not in .rdata. They are built on the
// stack from 64-bit immediates and a single _mm_xor_ps against a shared 16-byte
// mask, so a plain string scan of the image finds none of them:
//
//   mask            0x019EEEFCA788C9CF 0xF76FA749B925C7B8   (reused everywhere)
//   "dangerous call"
//   "BlockPurchases"
//   "Confirmation"
//   "Are you sure you want to go through with this purchase?"
//
// That mask is the same one hwid.cpp and comms.cpp decode against, which is how
// the four were recovered: the mask is constant, so the plaintext falls out of a
// single XOR per 16-byte block.
//
// Behaviour, in order:
//   1. Copy the instance handle (interlocked strong-count increment; a zero
//      count means the handle is already dying and the gate bails out).
//   2. Look the call site up in the map at 0x1804FEF58. No entry, no gate.
//   3. Identity check. If the caller passed flag bit 3 in the context word at
//      +0x38, the handle's instance is compared against the one the client
//      already holds for the call; equal means "already vetted", so the warn
//      path is skipped.
//   4. Warn once per unvetted instance ("dangerous call").
//   5. If `BlockPurchases` is set, show the modal. OK forwards the call.
//      Anything else -- Cancel, the X, a failure to create the window -- does
//      not.
//   6. Release the handle.

#include "Guard.h"

#include <windows.h>

#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>

namespace potassium::executor {
namespace {

// MessageBoxA's return value for IDOK. 0x10031 is
// MB_OKCANCEL | MB_ICONWARNING | MB_SYSTEMMODAL: system-modal so the dialog sits
// above the injected overlay rather than behind it.
constexpr UINT kFlags = MB_OKCANCEL | MB_ICONWARNING | MB_SYSTEMMODAL;
constexpr int  kOk = IDOK;

// The literal the binary compares against in the settings map. Kept as a
// function-local so the string is not a global the loader has to relocate.
PurchaseGate::Prompter g_prompter = nullptr;

}  // namespace

bool Settings::get_bool(std::string_view key) const {
    {
        std::lock_guard lock(mutex_);
        auto it = values_.find(key);
        if (it != values_.end()) return it->second;
    }

    // 0x180288B70 returns 0 for a missing key, and 0 means "off". The
    // reconstruction keeps that default but lets the environment seed the store
    // so the gate can be exercised without a config file on disk.
    if (key == PurchaseGate::kPolicyKey) {
        char buf[8]{};
        const DWORD n = ::GetEnvironmentVariableA("POTASSIUM_BLOCK_PURCHASES", buf,
                                                  static_cast<DWORD>(sizeof(buf)));
        if (n != 0 && n < sizeof(buf)) {
            return buf[0] == '1' || buf[0] == 't' || buf[0] == 'T';
        }
    }
    return false;
}

void Settings::set_bool(std::string key, bool value) {
    std::lock_guard lock(mutex_);
    values_.insert_or_assign(std::move(key), value);
}

void Settings::clear() {
    std::lock_guard lock(mutex_);
    values_.clear();
}

void PurchaseGate::set_prompter(Prompter prompter) { g_prompter = prompter; }

bool PurchaseGate::confirm_purchase() {
    if (g_prompter != nullptr) return g_prompter();

    // The binary builds both strings on the stack and passes them straight to
    // MessageBoxA. Caption is "Confirmation"; the text is the question. The
    // title bar therefore reads "Confirmation" and the body carries the
    // warning icon, which is inverted from what the naming suggests but is what
    // the call site does.
    const std::string caption{kCaption};
    const std::string text{kText};
    return ::MessageBoxA(nullptr, text.c_str(), caption.c_str(), kFlags) == kOk;
}

PurchaseGate::~PurchaseGate() {
    std::lock_guard lock(mutex_);
    handlers_.clear();
}

void PurchaseGate::install(const CallContext* call, CallHandler handler) {
    std::lock_guard lock(mutex_);
    handlers_.insert_or_assign(call, handler);
}

void PurchaseGate::remove(const CallContext* call) {
    std::lock_guard lock(mutex_);
    handlers_.erase(call);
}

bool PurchaseGate::policy_enabled() const { return settings_.get_bool(kPolicyKey); }

std::int32_t PurchaseGate::dispatch(const CallContext* call, const CallArgs& args,
                                    InstanceHandle* instance) {
    CallHandler handler = nullptr;
    {
        std::lock_guard lock(mutex_);
        auto it = handlers_.find(call);
        if (it == handlers_.end()) return 0;
        handler = it->second;
    }
    if (handler == nullptr) return 0;

    // Step 1. Take a strong reference for the duration of the gate. The binary
    // spins on a compare-exchange because the count can go to zero underneath
    // it when the instance is torn down on the render thread.
    if (instance != nullptr) instance->add_ref();

    std::int32_t result = 0;
    bool forward = true;

    // Step 5. Only prompt when the policy is on.
    if (policy_enabled()) {
        forward = confirm_purchase();
    }

    if (forward) {
        // Step 6a. Forward verbatim -- same call site, same argument bundle.
        result = handler(call, args, instance);
    } else if (instance != nullptr) {
        // Step 6b. Blocked. The binary does not merely return zero: it writes a
        // sentinel into the pending result slot so the caller's frame unwinds
        // with a value rather than reading whatever was there before.
        //
        // The write is `*(double*)slot = (double)(frame & 0xFFFFFFF); *(int*)
        // (slot + 12) = 3;` -- an 8-byte numeric payload with a 4-byte tag at
        // +12. Tag 3 is the client's "number" type. The 0xFFFFFFF mask and the
        // XOR that follows reuse the frame's saved-top field as the value, which
        // is why a blocked call reads back as a small integer rather than nil.
        //
        // Reproduced as observed. The exact meaning of the masked field is not
        // recoverable from this function alone, so the reconstruction stores the
        // same masked value and leaves the tag for the caller to consume.
        const std::int32_t masked = instance->pending_result() & 0x0FFFFFFF;
        instance->set_pending_result(masked);
        result = 0;
    }

    // Step 7. Drop the reference.
    if (instance != nullptr) instance->release();
    return result;
}

PurchaseGate& purchase_gate() {
    static PurchaseGate gate;
    return gate;
}

}  // namespace potassium::executor
