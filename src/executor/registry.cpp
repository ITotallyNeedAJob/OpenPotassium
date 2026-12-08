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
#include <lualib.h>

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
    set("print", &l_console_print);
    set("warn", &l_console_print);

    lua_settop(L, top);
}

}  // namespace potassium::executor