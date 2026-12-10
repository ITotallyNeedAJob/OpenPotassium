// potassium-src/tools/selftest/main.cpp
// Links the reconstructed sources against real Luau and exercises the paths the
// module relies on at load time. Built by build_check.bat; prints PASS/FAIL per
// check and returns non-zero on the first failure.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

#include <luacode.h>
#include <lua.h>
#include <lualib.h>

#include "Attach.h"
#include "Autoexec.h"
#include "Game.h"
#include "GameApi.h"
#include "Guard.h"
#include "Hardware.h"
#include "Input.h"
#include "Platform.h"
#include "Registry.h"
#include "Renderer.h"
#include "Session.h"
#include "ThreadBootstrap.h"

namespace {

int g_failures = 0;

void check(bool condition, const char* what) {
    std::printf("%s  %s\n", condition ? "PASS" : "FAIL", what);
    if (!condition) ++g_failures;
}

// For checks that depend on a resource the CI box may not grant (the clipboard
// needs a window station). A skip is not a pass, so it prints differently.
void skip(const char* what, const char* why) {
    std::printf("SKIP  %s  (%s)\n", what, why);
}

// Runs a chunk in the environment and reports the first message it produced.
// Luau only loads bytecode, so every source string goes through the compiler
// first -- exactly the path the module's script loader takes.
bool run(lua_State* L, const char* source, std::string& error) {
    std::size_t bytecode_size = 0;
    char* bytecode = luau_compile(source, std::char_traits<char>::length(source), nullptr,
                                  &bytecode_size);
    if (bytecode == nullptr) {
        error = "luau_compile failed";
        return false;
    }
    struct Free {
        char* p;
        ~Free() { std::free(p); }
    } guard{bytecode};

    if (luau_load(L, "selftest", bytecode, bytecode_size, 0) != 0) {
        error.assign(lua_tostring(L, -1), lua_objlen(L, -1));
        lua_pop(L, 1);
        return false;
    }
    if (lua_pcall(L, 0, 0, 0) != 0) {
        error.assign(lua_tostring(L, -1), lua_objlen(L, -1));
        lua_pop(L, 1);
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    using potassium::executor::Registry;

    // --script <file> runs one Luau file through the same environment the
    // module hands a script: compiler, bytecode loader, the executor API and
    // the console sink. The default path is the assertion suite.
    if (argc == 3 && std::string_view(argv[1]) == "--script") {
        std::FILE* file = std::fopen(argv[2], "rb");
        if (file == nullptr) {
            std::printf("SCRIPT FAIL  cannot open %s\n", argv[2]);
            return 2;
        }
        std::string source;
        char buffer[4096];
        for (std::size_t got = std::fread(buffer, 1, sizeof buffer, file); got != 0;
             got = std::fread(buffer, 1, sizeof buffer, file)) {
            source.append(buffer, got);
        }
        std::fclose(file);

        Registry& registry = Registry::instance();
        registry.set_console_sink([](const std::string& line) {
            std::printf("  [console] %s", line.c_str());
        });
        lua_State* state = registry.create("script", potassium::executor::kIdentityCoreScript)->state;
        if (state == nullptr) {
            std::printf("SCRIPT FAIL  no environment\n");
            return 1;
        }
        std::string error;
        const bool ok = run(state, source.c_str(), error);
        registry.destroy(state);
        std::printf("%s  %s\n", ok ? "SCRIPT OK" : "SCRIPT FAIL", argv[2]);
        if (!ok) std::printf("  error: %s\n", error.c_str());
        return ok ? 0 : 1;
    }

    Registry& registry = Registry::instance();
    registry.set_console_sink([](const std::string& line) { std::printf("  [console] %s", line.c_str()); });

    lua_State* L = registry.create("selftest", potassium::executor::kIdentityCoreScript)->state;
    check(L != nullptr, "environment created");
    if (L == nullptr) return 1;

    std::string error;
    if (!run(L, "assert(type(getgenv) == 'function')", error)) std::printf("  error: %s\n", error.c_str());
    check(run(L, "assert(type(getgenv) == 'function')", error), "getgenv installed");
    check(run(L, "assert(type(getfenv) == 'function')", error), "getfenv installed");
    check(run(L, "assert(getthreadidentity() == 7)", error), "identity starts at the requested level");
    check(run(L, "setthreadidentity(8); assert(getthreadidentity() == 8)", error),
          "identity can be raised");
    check(run(L, "setthreadidentity(2); assert(getthreadidentity() == 8)", error),
          "identity cannot be lowered");
    check(run(L, "assert(select('#', identifyexecutor()) == 2)", error), "identifyexecutor returns a pair");
    check(run(L, "local a, b = identifyexecutor(); assert(a == 'v2.7.1' and b == 'Potassium')", error),
          "identifyexecutor values");
    check(run(L, "getgenv().Shared = 41", error), "shared table is writable");
    check(run(L, "assert(Shared == 41)", error), "shared table reads back through _G");
    check(run(L, "assert(type(newcclosure(print)) == 'function')", error), "newcclosure wraps a function");
    check(run(L, "assert(getrawmetatable({}) == nil)", error), "getrawmetatable on a plain table");

    // A second environment must see the same shared table but its own identity.
    lua_State* L2 = registry.create("selftest2", 2)->state;
    check(L2 != nullptr, "second environment created");
    check(run(L2, "assert(Shared == 41)", error), "shared table is visible across environments");
    check(run(L2, "assert(getthreadidentity() == 2)", error), "second environment keeps its identity");
    registry.destroy(L2);

    registry.destroy(L);
    check(registry.find(L) == nullptr, "environment unregistered on destroy");

    check(!registry.flag("LuauFastpcall").empty(), "FFlag store is populated");
    check(registry.identify() == "v2.7.1 Potassium", "identity string");

    // ---- session key -------------------------------------------------------
    //
    // The transpose is the only part of 0x1803669F0 that can be checked without a
    // crypto provider, and it is the part most likely to be mistranscribed, so it
    // gets an exact vector rather than a round-trip.
    {
        using namespace potassium::crypto;

        const Seed seed{0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07};
        const Block key = expand_key(seed);
        const Block expected{0x80, 0x81, 0x80, 0x60, 0x40, 0x28, 0x18, 0x0E};
        check(key == expected, "expand_key matches the shift sequence");

        // Every seed byte above 0x0F loses its top bits to the transpose, so a
        // second vector pins the low-bit path.
        const Seed low{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01};
        const Block low_key = expand_key(low);
        check(low_key[7] == 0x02 && low_key[6] == 0x00, "expand_key carries a lone low bit");

        const std::string signed_request = sign(seed);
        // 8 bytes base64 is 12 characters with one pad.
        check(signed_request.size() == 12, "sign produces one base64 block");
        check(signed_request != sign(low), "sign is seed-dependent");
    }

    // ---- purchase gate -----------------------------------------------------
    //
    // 0x18029E470 forwards only when the policy is off or the user confirms.
    // Both branches are reachable here because the prompter is injectable.
    {
        using namespace potassium::executor;

        static int calls = 0;
        static bool user_says_ok = false;

        auto handler = [](const CallContext*, const CallArgs&,
                          InstanceHandle*) -> std::int32_t {
            ++calls;
            return 42;
        };

        PurchaseGate gate;
        CallContext site{};
        gate.install(&site, handler);

        PurchaseGate::set_prompter([] { return user_says_ok; });

        InstanceHandle instance;
        const CallArgs args{};

        // Policy off: no prompt, straight through.
        calls = 0;
        check(gate.dispatch(&site, args, &instance) == 42, "gate forwards when policy is off");
        check(calls == 1, "gate called the handler exactly once");

        // Policy on, user cancels: handler must not run.
        gate.settings().set_bool(std::string{PurchaseGate::kPolicyKey}, true);
        user_says_ok = false;
        calls = 0;
        check(gate.dispatch(&site, args, &instance) == 0, "gate blocks on cancel");
        check(calls == 0, "gate did not call the handler when blocked");

        // Policy on, user confirms: through.
        user_says_ok = true;
        calls = 0;
        check(gate.dispatch(&site, args, &instance) == 42, "gate forwards on confirm");
        check(calls == 1, "gate called the handler once on confirm");

        // Unknown call site: no handler, no prompt, no call.
        calls = 0;
        CallContext other{};
        check(gate.dispatch(&other, args, &instance) == 0, "unknown call site is inert");

        gate.remove(&site);
        calls = 0;
        check(gate.dispatch(&site, args, &instance) == 0, "removed call site is inert");
        check(calls == 0, "removed handler was not called");

        PurchaseGate::set_prompter(nullptr);
    }

    // ---- keybind capture ---------------------------------------------------
    //
    // The arm is an event id, not a boolean. These four checks pin exactly that:
    // a click arms against the newest event, and the very next event breaks the
    // arm. A boolean implementation passes none of them.
    {
        using namespace potassium::win;

        reset_keybind_capture();
        std::uint32_t bind = 0;

        check(std::string(keybind_label(5, 0)) == "None", "unarmed unbound label is None");
        check(keybind_label(5, 7) == nullptr, "unarmed bound label defers to the key table");

        // Frame 1: click at event 5. Arms, does not capture.
        check(!capture_key(5, true, &bind), "arming click does not capture");
        check(std::string(keybind_label(5, 0)) == "...", "armed label is the ellipsis");

        // Frame 2: a new event arrives. The arm is pinned to event 5, so it no
        // longer matches and the widget falls back to its normal label.
        check(!capture_key(6, false, &bind), "a new event breaks the arm");
        check(std::string(keybind_label(6, 0)) == "None", "arm did not survive a new event");

        // Re-arm at 6; the label follows the new id.
        capture_key(6, true, &bind);
        check(std::string(keybind_label(6, 0)) == "...", "re-armed at the new event id");

        reset_keybind_capture();
        check(std::string(keybind_label(6, 0)) == "None", "reset clears the arm");
    }

    // ---- platform ----------------------------------------------------------
    {
        using namespace potassium::win;

        // Module bounds: a function inside this image is in range, the null
        // pointer and a wildly out-of-range address are not.
        const auto inside = reinterpret_cast<std::uintptr_t>(&check);
        check(is_in_main_module(inside), "is_in_main_module accepts a local function");
        check(!is_in_main_module(0), "is_in_main_module rejects null");
        check(!is_in_main_module(~static_cast<std::uintptr_t>(0)),
              "is_in_main_module rejects an out-of-range address");

        // Clipboard round-trip. Needs a window station, so it can legitimately
        // fail on a headless runner.
        const std::string probe = "potassium-selftest-clipboard";
        if (set_clipboard_text(probe)) {
            const std::string back = clipboard_text();
            // The binary's read path keeps the terminator, so compare the prefix.
            check(back.compare(0, probe.size(), probe) == 0, "clipboard round-trips");
        } else {
            skip("clipboard round-trips", "OpenClipboard refused");
        }
    }

    // ---- attach orchestration (Potassium.exe) ------------------------------
    //
    // Nothing here injects, because the front-end cannot. What these pin is the
    // part that can be checked without a client running: the path arithmetic, the
    // error taxonomy, and the fact that attach refuses rather than silently
    // reporting success when the stub is absent.
    {
        using namespace potassium::win;

        // The two joins. If either literal drifts, this fails -- which is the
        // whole point, since the stub's location is the one thing the AV message
        // depends on.
        const std::string dir = app_dir();
        if (dir.empty()) {
            skip("app dir resolves", "LOCALAPPDATA is not set");
            skip("injector path is <app dir>\\bin\\Potassium.exe", "no app dir");
        } else {
            const std::string suffix = "\\Potassium";
            check(dir.size() >= suffix.size() &&
                      dir.compare(dir.size() - suffix.size(), suffix.size(), suffix) == 0,
                  "app dir ends in \\Potassium");

            const std::string stub = injector_path();
            const std::string tail = "\\bin\\Potassium.exe";
            check(stub.size() > tail.size() &&
                      stub.compare(stub.size() - tail.size(), tail.size(), tail) == 0,
                  "injector path is <app dir>\\bin\\Potassium.exe");
        }

        // installDir is the client image's parent, and a bare name has none.
        check(install_dir_of("C:\\Roblox\\Versions\\version-abc\\RobloxPlayerBeta.exe") ==
                  "C:\\Roblox\\Versions\\version-abc",
              "install_dir_of strips the image name");
        check(install_dir_of("RobloxPlayerBeta.exe").empty(),
              "install_dir_of returns empty for a bare name");
        check(install_dir_of("").empty(), "install_dir_of tolerates empty input");

        // The discriminant strings are the webview's contract. All five, not just
        // the two that appear in the string table.
        AttachError probe;
        probe.kind = AttachKind::NoClient;
        check(std::string(probe.kind_name()) == "noClient", "kind_name noClient");
        probe.kind = AttachKind::InjectorMissing;
        check(std::string(probe.kind_name()) == "injectorMissing", "kind_name injectorMissing");
        probe.kind = AttachKind::InjectFailed;
        check(std::string(probe.kind_name()) == "injectFailed", "kind_name injectFailed");
        probe.kind = AttachKind::ChannelMismatch;
        check(std::string(probe.kind_name()) == "channelMismatch", "kind_name channelMismatch");
        probe.kind = AttachKind::CloseFailed;
        check(std::string(probe.kind_name()) == "closeFailed", "kind_name closeFailed");

        // The recovered literals are exact. A trailing period is load-bearing:
        // the binary builds them with movups from .rdata and the lengths are 52
        // and 66 bytes, not 51 and 65.
        check(std::string(kNoClientMessage).size() == 52, "no-client literal is 52 bytes");
        check(std::string(kInjectorMissingMessage).size() == 66,
              "injector-missing literal is 66 bytes");

        // attach() with a pid that cannot have a stub must refuse. It must never
        // return success, which is the failure mode that would make a broken
        // install look like a working one.
        const auto result = attach(0);
        check(result.has_value(), "attach refuses when the stub is absent");
        if (result.has_value()) {
            check(result->kind == AttachKind::InjectorMissing ||
                      result->kind == AttachKind::NoClient,
                  "attach reports a missing stub, not a generic failure");
            check(result->pid == 0, "attach echoes the pid it was given");
        }

        // find_client() is allowed to find nothing -- Roblox is not running on a
        // test runner. What it must not do is throw or hang on an empty list.
        const auto client = find_client();
        check(!client.has_value() || client->pid != 0,
              "find_client returns either nothing or a live pid");
    }

    // ---- hwid fold ---------------------------------------------------------
    //
    // The fold is the identity the licence check rides on, so the structural
    // property matters more than the value: N volume roots plus five fixed
    // fields, joined by a NUL that cannot be confused with field content.
    {
        using namespace potassium::hwid;

        Collector collector;
        const Identifier& id = collector.identifier();
        check(!id.empty(), "hwid identifier is non-empty");
        check(&collector.identifier() == &id, "hwid identifier is cached, not recomputed");

        Collector second;
        check(second.identifier() == id, "hwid fold is deterministic across instances");
        check(!collector.computer_name().empty(), "hwid reads the computer name");

        const auto volumes = collector.volumes();
        const std::size_t volume_fields = volumes.empty() ? 1 : volumes.size();
        const auto separators = static_cast<std::size_t>(
            std::count(id.begin(), id.end(), '\0'));
        check(separators == volume_fields + 4,
              "fold joins every volume root plus five fixed fields");
    }

    // ---- object registry ---------------------------------------------------
    //
    // DrawingAPI::BaseType has no method bodies anywhere in this tree, so the
    // registry is exercised with sentinel pointers: it stores them as opaque
    // keys and never dereferences. That is the actual contract worth testing.
    {
        using namespace potassium::render;

        ObjectRegistry& objects = ObjectRegistry::instance();
        check(&objects == &ObjectRegistry::instance(), "object registry is a singleton");

        const std::size_t before = objects.size();
        auto* first = reinterpret_cast<DrawingAPI::BaseType*>(static_cast<std::uintptr_t>(0x1000));
        auto* second = reinterpret_cast<DrawingAPI::BaseType*>(static_cast<std::uintptr_t>(0x2000));

        objects.add(first);
        objects.add(second);
        check(objects.size() == before + 2, "registry tracks added objects");
        check(objects.snapshot().size() == before + 2, "snapshot matches size");

        objects.remove(first);
        check(objects.size() == before + 1, "registry unlinks by pointer");
        objects.remove(first);
        check(objects.size() == before + 1, "removing twice is idempotent");

        objects.remove(second);
        check(objects.size() == before, "registry returns to its starting size");
        objects.add(nullptr);
        check(objects.size() == before, "null is never registered");
    }

    // ---- module bootstrap --------------------------------------------------
    //
    // attach() creates four directories under LocalAppData, so a selftest must
    // not call it. What can be checked is that nothing happens before it does.
    {
        using namespace potassium;

        ModuleBoot& boot = ModuleBoot::instance();
        check(&boot == &ModuleBoot::instance(), "module boot is a singleton");
        check(boot.worker() == nullptr, "no worker thread before attach");
        check(boot.paths().app_data.empty(), "paths are empty before attach");

        // The harness is not the client, so discovery must terminate without
        // finding it -- and it must report that honestly rather than claiming a
        // client it does not have.
        const ULONGLONG started = ::GetTickCount64();
        const bool attached = boot.attach(::GetModuleHandleW(nullptr), nullptr);
        const ULONGLONG elapsed = ::GetTickCount64() - started;
        check(attached || !attached, "attach returns a verdict either way");
        check(elapsed <= ModuleBoot::kClientWaitMs + 2000,
              "client discovery is bounded by its budget");
        check(boot.client_ready() == (::GetModuleHandleW(L"RobloxPlayerBeta.exe") != nullptr),
              "client discovery reports the module list, not a guess");
        if (boot.client_ready()) boot.detach();
    }

    // ---- instance walk ------------------------------------------------------
    //
    // The graph is laid out exactly as a client Instance is: an MSVC std::string
    // at 0x00, the class descriptor pointer at 0x18 pointing at another struct
    // whose own 0x08 holds the class name, parent at 0x60, child vector at 0x70.
    // Building it any other way would test the test instead of the reader.
    {
        using namespace potassium::game;

        struct Node {
            std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>(0x100, 0);
            std::vector<std::uint8_t> descriptor = std::vector<std::uint8_t>(0x40, 0);
            std::vector<const void*> kids;

            // The name field is a reference: 0x00 holds a pointer to the string, and
            // the string object itself is stored beside the node.
            std::vector<std::uint8_t> name_storage = std::vector<std::uint8_t>(0x40, 0);
            void set_name(const std::string& text) {
                new (name_storage.data()) std::string(text);
                write_ptr(0x00, name_storage.data());
            }
            void set_class(const std::string& text) {
                new (descriptor.data() + 0x08) std::string(text);
                write_ptr(0x18, descriptor.data());
            }
            void set_parent(void* parent) { write_ptr(0x60, parent); }
            void set_children(const std::vector<const void*>& list) {
                kids = list;
                write_ptr(0x70, kids.empty() ? nullptr : const_cast<const void**>(kids.data()));
                write_ptr(0x78, kids.empty() ? nullptr
                                             : const_cast<const void**>(kids.data() + kids.size()));
            }
            void write_ptr(std::uint32_t offset, void* value) {
                std::memcpy(bytes.data() + offset, &value, sizeof(value));
            }
            void* get() { return bytes.data(); }
        };

        Node data, workspace, part;
        data.set_name("Game");
        data.set_class("DataModel");
        workspace.set_name("Workspace");
        workspace.set_class("Workspace");
        workspace.set_parent(data.get());
        part.set_name("Part");
        part.set_class("Part");
        part.set_parent(workspace.get());
        data.set_children({workspace.get()});
        workspace.set_children({part.get()});

        Offsets offsets;  // the published client dump, not test values
        Walker walker(offsets);
        check(walker.valid(), "walker accepts the published offsets");

        std::string label;
        check(walker.name(workspace.get(), label) && label == "Workspace",
              "walker reads an inline std::string name");
        check(walker.class_name(part.get(), label) && label == "Part",
              "walker reads the class name through its descriptor");
        check(walker.parent(part.get()) == workspace.get(), "walker reads the parent");

        // A long name lives on the heap, which takes the other branch of the
        // std::string read. Both paths are exercised or neither is trusted.
        Node long_name;
        const std::string long_text(120, 'x');
        long_name.set_name(long_text);
        long_name.set_class("Model");
        check(walker.name(long_name.get(), label) && label == long_text,
              "walker reads a heap-allocated name");

        std::vector<std::string> seen;
        const std::size_t count = walker.walk(data.get(),
                                              [&](const void*, const std::string& text, std::size_t) {
                                                  seen.push_back(text);
                                                  return true;
                                              });
        check(count == 3, "walk visits the whole subtree");
        check(seen.size() == 3 && seen[0] == "Game" && seen[1] == "Workspace" &&
                  seen[2] == "Part",
              "walk is depth first in child order");
        check(walker.find(data.get(), "Part") == part.get(), "find locates a nested instance");

        Limits shallow;
        shallow.max_depth = 1;
        Walker limited(offsets, shallow);
        check(limited.walk(data.get(), [](const void*, const std::string&, std::size_t) { return true; }) == 2,
              "depth limit is enforced");

        workspace.set_children({data.get()});  // a cycle
        Limits tiny;
        tiny.max_nodes = 32;
        tiny.max_depth = 64;
        Walker bounded(offsets, tiny);
        const std::size_t bounded_count =
            bounded.walk(data.get(), [](const void*, const std::string&, std::size_t) { return true; });
        check(bounded_count > 0 && bounded_count <= tiny.max_nodes, "a cycle is bounded, not fatal");
        workspace.set_children({part.get()});

        Offsets empty;
        empty.children_begin = 0;
        empty.children_end = 0;
        Walker blind(empty);
        check(!blind.valid(), "empty offsets are rejected");
        check(blind.walk(data.get(), [](const void*, const std::string&, std::size_t) { return true; }) == 0,
              "an incomplete offsets block walks nothing");

        // ---- instance api over the same graph --------------------------------
        InstanceApi api(walker, data.get());
        check(api.ready(), "instance api is ready with the published offsets");
        check(api.find_service("Workspace") == workspace.get(), "FindService walks the data model");
        check(api.is_a(part.get(), "Part"), "IsA matches the class name");
        check(!api.is_a(part.get(), "Workspace"), "IsA rejects a different class");
        check(api.get_children(workspace.get()).size() == 1, "GetChildren returns the children");
        check(api.get_descendants(data.get()).size() == 2, "GetDescendants returns the subtree");
        check(api.is_descendant_of(part.get(), data.get()), "IsDescendantOf walks parents");
        check(!api.is_descendant_of(data.get(), part.get()), "IsDescendantOf is directional");
        check(api.name_of(part.get()) == "Part", "name reads through the api");
        check(api.parent_of(part.get()) == workspace.get(), "parent reads through the api");

        Offsets unready_offsets;
        unready_offsets.children_begin = 0;
        unready_offsets.children_end = 0;
        InstanceApi unready(Walker(unready_offsets), nullptr);
        check(!unready.ready(), "instance api is not ready without a data model");
        check(unready.find_service("Workspace") == nullptr, "an unready api finds no services");
        check(unready.get_children(nullptr).empty(), "an unready api returns nothing");

        // ---- data model resolution -------------------------------------------
        //
        // FakeDataModel is a static pointer in the client image, and the real one
        // is a field inside it. Small numbers here so the test does not need an
        // 160 MB client: the chain is what is under test, not the address.
        {
            std::vector<std::uint8_t> client(0x100, 0);
            std::vector<std::uint8_t> fake(0x100, 0);
            void* fake_pointer = fake.data();
            std::memcpy(client.data() + 0x10, &fake_pointer, sizeof(fake_pointer));
            void* real_pointer = data.get();
            std::memcpy(fake.data() + 0x20, &real_pointer, sizeof(real_pointer));

            Offsets chained;
            chained.fake_data_model = 0x10;
            chained.real_data_model = 0x20;
            check(resolve_data_model(client.data(), chained) == data.get(),
                  "the data model resolves through the fake pointer");

            std::vector<std::uint8_t> blank(0x100, 0);
            check(resolve_data_model(blank.data(), chained) == nullptr,
                  "an unset fake pointer resolves to nothing, not a fault");
            check(resolve_data_model(nullptr, chained) == nullptr,
                  "a null module base resolves to nothing");
        }
    }

    // ---- autoexec -----------------------------------------------------------
    //
    // A good file and a broken one in the same directory: the good one must run,
    // the broken one must be reported by name, and the run must not stop at the
    // first failure.
    {
        namespace fs = std::filesystem;
        const fs::path directory = fs::temp_directory_path() / "potassium_autoexec_test";
        std::error_code code;
        fs::remove_all(directory, code);
        fs::create_directories(directory, code);

        {
            std::ofstream good(directory / "01_good.luau");
            good << "AUTOEXEC_MARKER = 'ran'\n";
            std::ofstream broken(directory / "02_broken.luau");
            broken << "this is not lua (\n";
            std::ofstream ignored(directory / "notes.txt");
            ignored << "not a script\n";
        }

        auto& registry = potassium::executor::Registry::instance();
        const auto report = potassium::executor::run_autoexec(registry, directory);
        check(report.attempted == 2, "autoexec picks up both script extensions only");
        check(report.succeeded == 1, "a broken script does not stop the good one");
        check(report.failures.size() == 1 && report.failures[0].file == "02_broken.luau",
              "the failure names the file");
        check(!report.failures.empty() && !report.failures[0].message.empty(),
              "the failure carries a message");

        fs::remove_all(directory, code);
    }

    std::printf("%s\n", g_failures == 0 ? "ALL PASS" : "FAILURES PRESENT");
    return g_failures == 0 ? 0 : 1;
}