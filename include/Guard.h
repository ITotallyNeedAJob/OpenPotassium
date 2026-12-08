#pragma once
// Purchase gate. Reconstructed from 0x18029E470.
//
// The module does not block marketplace calls outright. It intercepts the
// namecall dispatch for the purchase path, and if the `BlockPurchases` setting
// is on, it puts a modal in front of the call and only forwards it when the
// user clicks OK. A script that calls PromptPurchase in a loop gets one dialog
// per call, which is the point.
//
// Nothing here knows about Roblox. The gate is a call-site -> handler map plus a
// policy check; the instance identity test is a single pointer compare so the
// gate costs nothing when the object is already the one the client expects.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <string_view>

namespace potassium::executor {

// A refcounted handle to the instance the intercepted call is being made on.
// The binary keeps this as a shared_ptr; +8 is the strong count and +12 the weak
// count, both bumped with _InterlockedCompareExchange / _InterlockedExchangeAdd
// rather than the CRT helpers.
class InstanceHandle {
public:
    virtual ~InstanceHandle() = default;

    void add_ref() const noexcept {
        std::int32_t expected = refs_.load(std::memory_order_relaxed);
        while (expected != 0 &&
               !refs_.compare_exchange_weak(expected, expected + 1,
                                            std::memory_order_acq_rel)) {
        }
    }

    void release() const noexcept {
        if (refs_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete this;
        }
    }

    // +0x48 in the binary. Non-zero means the call carries a result slot index.
    std::int32_t result_slot() const noexcept { return result_slot_; }
    void         set_result_slot(std::int32_t slot) noexcept { result_slot_ = slot; }

    // +0x48 of the object hanging off the handle. The purchase path writes the
    // blocked result here.
    std::int32_t pending_result() const noexcept { return pending_result_; }
    void set_pending_result(std::int32_t value) noexcept { pending_result_ = value; }

private:
    mutable std::atomic<std::int32_t> refs_{1};
    std::int32_t                      result_slot_ = 0;
    std::int32_t                      pending_result_ = 0;
};

// The call the gate is sitting in front of. Only two fields are read: the
// object's own address (used as the map key) and the flag byte at +0x38.
struct CallContext {
    std::byte    reserved[0x38];
    std::uint8_t flags;  // +0x38, bit 3 = "instance already vetted, skip the warn"
};
static_assert(offsetof(CallContext, flags) == 0x38, "call context flags");

// Arguments 2, 3, 5 and 6 are forwarded to the handler untouched and are never
// read by the gate, so their meaning is not recoverable from this function
// alone. Bundling them keeps the signature honest instead of inventing four
// names that would only look like knowledge.
struct CallArgs {
    std::uint64_t arg2 = 0;
    std::int64_t  arg3 = 0;
    std::int64_t  arg5 = 0;
    std::int64_t  arg6 = 0;
};

// Signature of the handler the client registered for the call site.
using CallHandler = std::int32_t (*)(const CallContext* call, const CallArgs& args,
                                     InstanceHandle* instance);

// Policy lookup. The binary reads it out of the settings map keyed by the
// literal `BlockPurchases`; absent means off, which is why the gate is a no-op
// on a fresh install.
class Settings {
public:
    bool get_bool(std::string_view key) const;

    // Test seam: the selftest drives the gate without touching the real store.
    void set_bool(std::string key, bool value);
    void clear();

private:
    mutable std::mutex                  mutex_;
    std::map<std::string, bool, std::less<>> values_;
};

class PurchaseGate {
public:
    PurchaseGate() = default;
    ~PurchaseGate();

    PurchaseGate(const PurchaseGate&) = delete;
    PurchaseGate& operator=(const PurchaseGate&) = delete;

    // Installs a handler for one call site. Re-installing replaces.
    void install(const CallContext* call, CallHandler handler);
    void remove(const CallContext* call);

    // The dispatch the hook calls. Forwards when the gate is off, when no
    // handler is registered, or when the user confirms; otherwise returns 0
    // without calling through.
    std::int32_t dispatch(const CallContext* call, const CallArgs& args,
                          InstanceHandle* instance);

    // The modal on its own, so it can be exercised without a live call.
    // Returns true when the user confirmed.
    static bool confirm_purchase();

    // The policy store. Public because the binary keeps the same map in a global
    // that the settings UI writes to directly -- the gate only reads it.
    Settings& settings() noexcept { return settings_; }
    const Settings& settings() const noexcept { return settings_; }

    // Overrides the MessageBox in tests. Returning true means "user said OK".
    using Prompter = bool (*)();
    static void set_prompter(Prompter prompter);

    static constexpr std::string_view kPolicyKey = "BlockPurchases";
    static constexpr std::string_view kCaption = "Confirmation";
    static constexpr std::string_view kText =
        "Are you sure you want to go through with this purchase?";
    static constexpr std::string_view kWarning = "dangerous call";

private:
    bool policy_enabled() const;

    mutable std::mutex                 mutex_;
    std::map<const CallContext*, CallHandler> handlers_;
    Settings                           settings_;
};

// Process-wide gate. The binary keeps it in a single global map at 0x1804FEF58.
PurchaseGate& purchase_gate();

}  // namespace potassium::executor
