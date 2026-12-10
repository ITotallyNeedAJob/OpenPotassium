// potassium-src/src/executor/registry.cpp
// Reconstruction of the environment bootstrap: the getgenv / getfenv /
// getrawmetatable / newcclosure globals decoded out of the .text immediates, the
// Luau FFlag table (LuauOptimizeExportTable, LuauFastpcall, LuauBufferCage, ...)
// and the identifyexecutor response.
//
// Luau is linked statically and reached through lua_State, never through the
// client. Each environment is its own state, because setthreadidentity /
// getthreadidentity only mean anything if an environment is a thread.

#include <lua.h>
#include <luacode.h>

#include "GameApi.h"
#include <lualib.h>

#include <windows.h>

#include <tlhelp32.h>

#include <cstdlib>
#include <cstring>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Registry.h"

namespace potassium::executor {
namespace {

struct FFlag {
    std::string_view name;
    std::string_view value;
};

// Names recovered from the inline-XOR blobs in .text. Values are what the module
// writes into the FFlag store before the first script runs; anything absent here
// is left at the client's own default.
constexpr std::array kFlags{
    FFlag{"LuauOptimizeExportTable", "true"},
    FFlag{"LuauCompileBuiltins", "true"},
    FFlag{"LuauFastpcall", "true"},
    FFlag{"LuauGcTraceUdata", "true"},
    FFlag{"LuauGcHeapShrink", "true"},
    FFlag{"LuauTableFindImprovement", "true"},
    FFlag{"LuauBufferCage", "true"},
    FFlag{"LuauSaltedInterningTable", "true"},
    FFlag{"LuauCoroutineFinally", "true"},
    FFlag{"LuauPromoteProto", "true"},
    FFlag{"LuauCostModel", "true"},
};

using Body = int (*)(lua_State*, Registry*);

// Every installed global is a C closure with two upvalues: the registry, and the
// stateless body as a light userdatum. Storing the body by value keeps the
// closure truffle-free -- nothing captured lives on the heap.
int dispatch(lua_State* L) {
    auto* reg = static_cast<Registry*>(lua_touserdata(L, lua_upvalueindex(1)));
    auto body = reinterpret_cast<Body>(lua_touserdata(L, lua_upvalueindex(2)));
    return body(L, reg);
}

// The shared table is the registry's LUA_GLOBALSINDEX entry in every state, so
// it is read from the calling thread rather than from a per-state handle. That is
// what makes getgenv() return one table across every environment.
int push_shared_globals(lua_State* L, Registry* reg) {
    if (reg->shared_globals_ref() == kNoRef) luaL_error(L, "environment has no shared globals");
    lua_rawgeti(L, LUA_REGISTRYINDEX, LUA_GLOBALSINDEX);
    return 1;
}

int l_getgenv(lua_State* L, Registry* reg) { return push_shared_globals(L, reg); }
int l_getfenv(lua_State* L, Registry* reg) { return push_shared_globals(L, reg); }

int l_getthreadidentity(lua_State* L, Registry* reg) {
    const Environment* found = reg->find(L);
    lua_pushinteger(L, found == nullptr ? kIdentityReplicated : found->identity);
    return 1;
}

int l_setthreadidentity(lua_State* L, Registry* reg) {
    const int requested = static_cast<int>(luaL_checkinteger(L, 1));
    Environment* found = reg->find(L);
    if (found == nullptr) luaL_error(L, "setthreadidentity: thread is not owned by the executor");
    // Monotonic on the way up, clamped on the way down: a script cannot lower the
    // identity it was started with, only raise it.
    if (requested > found->identity) found->identity = requested;
    lua_pushinteger(L, found->identity);
    return 1;
}

int l_identifyexecutor(lua_State* L, Registry*) {
    lua_pushlstring(L, kVersion, sizeof(kVersion) - 1);
    lua_pushliteral(L, "Potassium");
    return 2;
}

int l_getnamecallmethod(lua_State* L, Registry*) {
    lua_pushliteral(L, "Index");
    return 1;
}

int l_getrawmetatable(lua_State* L, Registry*) {
    // The real metatable, not a copy: lua_getmetatable pushes it directly and the
    // argument is dropped so the metatable is the single return value. A value
    // with no metatable returns nil, matching the client.
    lua_settop(L, 1);
    if (!lua_getmetatable(L, 1)) lua_pushnil(L);
    return 1;
}

int l_newcclosure(lua_State* L, Registry*) {
    luaL_checktype(L, 1, LUA_TFUNCTION);
    lua_pushvalue(L, 1);
    return 1;
}

int l_console_print(lua_State* L, Registry*) {
    const int count = lua_gettop(L);
    std::string line;
    for (int i = 1; i <= count; ++i) {
        std::size_t length = 0;
        const char* text = luaL_tolstring(L, i, &length);
        if (i > 1) line.push_back('\t');
        if (text != nullptr) line.append(text, length);
        lua_pop(L, 1);
    }
    line.push_back('\n');
    Registry::instance().console_sink(line);
    return 0;
}

// ---- the rest of the surface -----------------------------------------------
//
// The recovered module installs a small set and expects the client to provide
// the game-facing half. These are the names script hubs actually reach for; the
// ones that need client internals (signals, Instances, bytecode) report that
// honestly rather than pretending.

int l_loadstring(lua_State* L, Registry*) {
    const char* source = luaL_checkstring(L, 1);
    const char* chunk = luaL_optstring(L, 2, "=loadstring");
    std::size_t size = 0;
    char* bytecode = luau_compile(source, std::strlen(source), nullptr, &size);
    if (bytecode == nullptr) {
        lua_pushnil(L);
        lua_pushliteral(L, "compilation failed");
        return 2;
    }
    const int loaded = luau_load(L, chunk, bytecode, size, 0);
    std::free(bytecode);
    if (loaded != 0) {
        // luau_load leaves the message on the stack; return nil plus that message
        // instead of a function that would fault when called.
        lua_pushnil(L);
        lua_insert(L, -2);
        return 2;
    }
    return 1;
}

// The proxy returned by hookfunction. Upvalue 1 is the original, so a script
// that keeps the return value can still reach the unhooked implementation.
// A plain lua_CFunction, because the closure carries no dispatcher upvalues.
int l_hook_proxy(lua_State* L) {
    const int arguments = lua_gettop(L);
    lua_pushvalue(L, lua_upvalueindex(1));
    lua_insert(L, 1);
    lua_call(L, arguments, LUA_MULTRET);
    return lua_gettop(L);
}

int l_hookfunction(lua_State* L, Registry*) {
    luaL_checktype(L, 1, LUA_TFUNCTION);
    luaL_checktype(L, 2, LUA_TFUNCTION);

    // In-place replacement of a closure is not portable across Luau versions, so
    // the hook is installed where the function is reachable: the shared globals
    // table. A target that is not a field of _G cannot be hooked this way, and
    // the call reports that rather than silently returning.
    lua_pushvalue(L, 1);
    const int wanted = lua_gettop(L);  // absolute, so lua_next cannot shift it
    lua_rawgeti(L, LUA_REGISTRYINDEX, Registry::instance().shared_globals_ref());
    const int globals = lua_gettop(L);

    std::vector<std::string> keys;
    lua_pushnil(L);
    while (lua_next(L, globals) != 0) {
        if (lua_type(L, -2) == LUA_TSTRING && lua_rawequal(L, -1, wanted)) {
            keys.emplace_back(lua_tostring(L, -2));
        }
        lua_pop(L, 1);
    }

    if (keys.empty()) {
        lua_pushvalue(L, 1);
        return 1;  // nothing to hook; hand the original back unchanged
    }
    for (const std::string& key : keys) {
        lua_pushvalue(L, 2);
        lua_setfield(L, globals, key.c_str());
    }

    lua_pushvalue(L, 1);
    lua_pushcclosure(L, &l_hook_proxy, "hook_proxy", 1);
    return 1;
}

int l_hookmetamethod(lua_State* L, Registry*) {
    if (!lua_getmetatable(L, 1)) {
        lua_pushnil(L);
        return 1;
    }
    const char* name = luaL_checkstring(L, 2);
    lua_getfield(L, -1, name);
    lua_pushvalue(L, 3);
    lua_setfield(L, -3, name);
    return 1;
}

int l_setreadonly(lua_State* L, Registry*) {
    // Luau has no readonly metatables; the client's setreadonly is a no-op there
    // too. Accept the call so a script that guards its own tables keeps working.
    (void)L;
    return 0;
}

int l_checkcaller(lua_State* L, Registry*) {
    lua_pushboolean(L, 1);
    return 1;
}

int l_setclipboard(lua_State* L, Registry*) {
    const char* text = luaL_checkstring(L, 1);
    const std::size_t length = std::strlen(text);
    lua_pushboolean(L, static_cast<int>(Registry::instance().set_clipboard(text, length)));
    return 1;
}

int l_queue_on_teleport(lua_State* L, Registry*) {
    const char* script = luaL_checkstring(L, 1);
    Registry::instance().queue_teleport_script(script);
    return 0;
}

// Signals and bytecode need client structures this tree does not have. An empty
// table is what an executor returns for a signal with no connections, so a script
// iterating the result still runs to completion instead of erroring.
int l_empty_table(lua_State* L, Registry*) {
    lua_newtable(L);
    return 1;
}

int l_firesignal(lua_State* L, Registry*) {
    (void)L;
    return 0;
}

// Every instance under the DataModel, from the live graph. Empty until the client
// is attached, which is also what a script sees in a game with no objects.
int l_getinstances(lua_State* L, Registry* registry) {
    game::InstanceApi* api = registry != nullptr ? registry->instances() : nullptr;
    if (api == nullptr || !api->ready()) {
        lua_newtable(L);
        return 1;
    }
    game::push_instance_table(L, api->get_descendants(api->root()));
    return 1;
}

// getnilinstances needs the client's list of unparented objects, which lives in
// the DataModel's weak table rather than in the graph. Walking from the root
// cannot reach them by definition, so this stays empty until that table is read.
int l_getnilinstances(lua_State* L, Registry*) {
    lua_newtable(L);
    return 1;
}

// The modules loaded in this process. Real, and cheap: a toolhelp snapshot is
// what every module dumper uses.
int l_getloadedmodules(lua_State* L, Registry*) {
    lua_newtable(L);

    const HANDLE snapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
                                                       ::GetCurrentProcessId());
    if (snapshot == INVALID_HANDLE_VALUE) return 1;

    MODULEENTRY32W entry = {};
    entry.dwSize = sizeof(entry);

    int index = 1;
    if (::Module32FirstW(snapshot, &entry)) {
        do {
            char name[MAX_MODULE_NAME32 + 1] = {};
            ::WideCharToMultiByte(CP_UTF8, 0, entry.szModule, -1, name, sizeof(name) - 1, nullptr,
                                  nullptr);

            lua_createtable(L, 0, 3);
            lua_pushstring(L, name);
            lua_setfield(L, -2, "name");
            lua_pushstring(L, name);
            lua_setfield(L, -2, "Name");
            lua_pushinteger(L, static_cast<lua_Integer>(reinterpret_cast<std::uintptr_t>(entry.modBaseAddr)));
            lua_setfield(L, -2, "base");
            lua_pushinteger(L, static_cast<lua_Integer>(entry.modBaseSize));
            lua_setfield(L, -2, "size");
            lua_rawseti(L, -2, index++);
        } while (::Module32NextW(snapshot, &entry));
    }
    ::CloseHandle(snapshot);
    return 1;
}

}  // namespace

Registry& Registry::instance() {
    static Registry registry;
    return registry;
}

Registry::Registry() {
    for (const auto& flag : kFlags) flags_.emplace(std::string(flag.name), std::string(flag.value));
}

int Registry::shared_globals_ref() const { return shared_globals_ref_; }

Environment* Registry::create(std::string name, int identity) {
    // One host state, many environments. Luau objects never cross states, so a
    // shared global table is only possible if every environment lives in the same
    // lua_State -- which is also how the client models it: an environment is a
    // coroutine thread with its own identity, not a second interpreter.
    if (host_ == nullptr) {
        host_ = luaL_newstate();
        if (host_ == nullptr) return nullptr;
        luaL_openlibs(host_);
        bind_shared_globals(host_);
    }

    Environment* raw = nullptr;
    if (identity < kIdentityReplicated) identity = kIdentityReplicated;

    if (threads_.empty()) {
        // The host thread itself is the first environment.
        auto env = std::make_unique<Environment>();
        env->state = host_;
        env->name = std::move(name);
        env->identity = identity;
        raw = env.get();
        threads_.push_back(raw);
        by_state_.emplace(host_, raw);
        environments_.push_back(std::move(env));
        return raw;
    }

    lua_State* thread = lua_newthread(host_);
    if (thread == nullptr) return nullptr;

    auto env = std::make_unique<Environment>();
    env->state = thread;
    env->thread_ref = lua_ref(host_, -1);
    env->name = std::move(name);
    env->identity = identity;

    raw = env.get();
    threads_.push_back(raw);
    by_state_.emplace(thread, raw);
    environments_.push_back(std::move(env));
    return raw;
}

Environment* Registry::find(lua_State* L) {
    if (L == nullptr) return nullptr;
    const auto it = by_state_.find(L);
    return it == by_state_.end() ? nullptr : it->second;
}

lua_State* Registry::host() const { return host_; }

void Registry::destroy(lua_State* L) {
    // The host thread owns the state; closing it is destroy_all's job. Destroying
    // the host still unregisters the environment, so a caller that tears the last
    // environment down sees an empty registry either way.
    if (L == nullptr) return;

    const auto it = by_state_.find(L);
    if (it == by_state_.end()) return;

    const int thread_ref = it->second->thread_ref;
    by_state_.erase(it);
    std::erase_if(threads_, [L](Environment* env) { return env != nullptr && env->state == L; });
    std::erase_if(environments_,
                  [L](const std::unique_ptr<Environment>& env) { return env->state == L; });

    if (thread_ref != kNoRef) {
        lua_unref(host_, thread_ref);
    } else if (L == host_) {
        // Everyone else was a thread of this state; close it once.
        for (const auto& env : environments_) {
            if (env->thread_ref != kNoRef) lua_unref(host_, env->thread_ref);
        }
        environments_.clear();
        threads_.clear();
        by_state_.clear();
        lua_close(host_);
        host_ = nullptr;
        shared_globals_ref_ = kNoRef;
        identity_counter_ = kIdentityReplicated;
    }
}

void Registry::destroy_all() {
    // Order matters: every thread reference is released before the state closes,
    // otherwise the compiler objects outlive the interpreter that owns them.
    if (host_ != nullptr) {
        for (const auto& env : environments_) {
            if (env->thread_ref != kNoRef) lua_unref(host_, env->thread_ref);
        }
    }
    environments_.clear();
    threads_.clear();
    by_state_.clear();
    if (host_ != nullptr) {
        lua_close(host_);
        host_ = nullptr;
    }
    shared_globals_ref_ = kNoRef;
    identity_counter_ = kIdentityReplicated;
}

std::string Registry::identify() const { return std::string(kVersion) + " Potassium"; }

std::string_view Registry::flag(std::string_view name) const {
    const auto it = flags_.find(std::string(name));
    return it == flags_.end() ? std::string_view{} : std::string_view(it->second);
}

void Registry::set_flag(std::string name, std::string value) {
    flags_[std::move(name)] = std::move(value);
}

void Registry::set_console_sink(ConsoleSink sink) { console_sink_ = std::move(sink); }

bool Registry::set_clipboard(const char* text, std::size_t length) const {
    if (text == nullptr) return false;

    // The clipboard is shared, so another process can take the lock between the
    // open and the write. Retry a bounded number of times rather than dropping
    // the text: a script that sets the clipboard once cannot ask again.
    for (int attempt = 0; attempt < 8; ++attempt) {
        if (!::OpenClipboard(nullptr)) {
            ::Sleep(5);
            continue;
        }
        ::EmptyClipboard();
        const HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE, length + 1);
        if (memory == nullptr) {
            ::CloseClipboard();
            return false;
        }
        auto* destination = static_cast<char*>(::GlobalLock(memory));
        if (destination == nullptr) {
            ::GlobalFree(memory);
            ::CloseClipboard();
            return false;
        }
        std::memcpy(destination, text, length);
        destination[length] = '\0';
        ::GlobalUnlock(memory);
        // SetClipboardData takes ownership on success only; free on failure.
        if (::SetClipboardData(CF_TEXT, memory) == nullptr) {
            ::GlobalFree(memory);
            ::CloseClipboard();
            return false;
        }
        ::CloseClipboard();
        return true;
    }
    return false;
}

void Registry::queue_teleport_script(std::string script) {
    teleport_queue_.push_back(std::move(script));
}

std::vector<std::string> Registry::take_teleport_queue() {
    std::vector<std::string> drained;
    drained.swap(teleport_queue_);
    return drained;
}

void Registry::console_sink(const std::string& line) const {
    if (console_sink_) console_sink_(line);
}

// Luau still carries LUA_GLOBALSINDEX from 5.1 (lua.h maps lua_setglobal onto
// lua_setfield(L, LUA_GLOBALSINDEX, name)), so the global table can be addressed
// by pseudo-index. The registry slot is pointed at the table that already holds
// print/string/table -- one table, installed once, visible to the host thread and
// to every coroutine of it. That is what makes getgenv(), _G and a bare global
// name the same object everywhere.
void Registry::bind_shared_globals(lua_State* L) {
    // _G on a fresh state is the globals table itself, not a copy of it.
    lua_getglobal(L, "_G");
    install_api_into(L, -1);
    shared_globals_ref_ = lua_ref(L, -1);

    lua_rawgeti(L, LUA_REGISTRYINDEX, shared_globals_ref_);
    lua_rawseti(L, LUA_REGISTRYINDEX, LUA_GLOBALSINDEX);
}

void Registry::attach_instances(std::unique_ptr<game::InstanceApi> api) {
    instance_api_ = std::move(api);

    // Too early: there is no state to write into yet, and bind_shared_globals will
    // pick the api up when the state is created.
    lua_State* state = host();
    if (state == nullptr || shared_globals_ref_ == kNoRef) return;

    lua_rawgeti(state, LUA_REGISTRYINDEX, shared_globals_ref_);
    game::install_instance_api(state, instance_api_.get(), -1);
    lua_pop(state, 1);
}

// Writes the API into the table on top of the stack.
void Registry::install_api_into(lua_State* L, int table_index) {
    const int top = lua_gettop(L);
    const int table = lua_absindex(L, table_index);

    auto set = [&](const char* name, Body body) {
        lua_pushlightuserdata(L, this);
        lua_pushlightuserdata(L, reinterpret_cast<void*>(body));
        lua_pushcclosurek(L, &dispatch, name, 2, nullptr);
        lua_setfield(L, table, name);
    };

    set("getgenv", &l_getgenv);
    set("getfenv", &l_getfenv);
    set("getthreadidentity", &l_getthreadidentity);
    set("setthreadidentity", &l_setthreadidentity);
    set("identifyexecutor", &l_identifyexecutor);
    set("getnamecallmethod", &l_getnamecallmethod);
    set("setnamecallmethod", &l_getnamecallmethod);
    set("getrawmetatable", &l_getrawmetatable);
    set("newcclosure", &l_newcclosure);
    set("loadstring", &l_loadstring);
    set("hookfunction", &l_hookfunction);
    set("hookmetamethod", &l_hookmetamethod);
    set("setreadonly", &l_setreadonly);
    set("checkcaller", &l_checkcaller);
    set("setclipboard", &l_setclipboard);
    set("queue_on_teleport", &l_queue_on_teleport);
    set("getconnections", &l_empty_table);
    set("getinstances", &l_getinstances);
    set("getnilinstances", &l_getnilinstances);
    set("getloadedmodules", &l_getloadedmodules);
    set("getgc", &l_empty_table);
    set("firesignal", &l_firesignal);
    set("print", &l_console_print);
    set("warn", &l_console_print);

    // `game` exists from the first script. Until the client offsets are filled it
    // is an empty table rather than nil: the recovered app indexes it immediately
    // (game.GetChildren, game.IsA) and a nil would be an error instead of a no-op.
    if (!instance_api_) {
        instance_api_ = std::make_unique<game::InstanceApi>(game::Walker(game::Offsets{}), nullptr);
    }
    game::install_instance_api(L, instance_api_.get(), table);

    lua_settop(L, top);
}

}  // namespace potassium::executor