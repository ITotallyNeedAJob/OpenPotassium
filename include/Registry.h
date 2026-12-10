#pragma once
// Registry of live Luau environments and the flags the module forces before the
// first script runs.

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "GameApi.h"

struct lua_State;

namespace potassium::executor {

inline constexpr char kVersion[] = "v2.7.1";

// Luau has no LUA_NOREF; lua_ref returns this for a failed reference.
inline constexpr int kNoRef = -2;
inline constexpr int  kIdentityReplicated = 2;
inline constexpr int  kIdentityCoreScript = 7;
inline constexpr int  kIdentityPluginShell = 8;

struct Environment {
    lua_State*  state = nullptr;      // host thread, or a coroutine thread of it
    int         thread_ref = kNoRef;  // registry reference that keeps a coroutine alive
    std::string name;
    int         identity = kIdentityReplicated;
};

class Registry {
public:
    using ConsoleSink = std::function<void(const std::string&)>;

    static Registry& instance();

    Environment* create(std::string name, int identity = kIdentityReplicated);
    Environment* find(lua_State* L);
    [[nodiscard]] lua_State* host() const;
    void         destroy(lua_State* L);
    void         destroy_all();

    [[nodiscard]] int shared_globals_ref() const;

    [[nodiscard]] std::string identify() const;

    void                       set_console_sink(ConsoleSink sink);
    void                       console_sink(const std::string& line) const;

    // Host services the scripting surface forwards to. Keeping them here rather
    // than in the Lua bodies means the clipboard and the teleport queue can be
    // exercised without a client attached.
    bool set_clipboard(const char* text, std::size_t length) const;

    // Installs the instance layer once the client's DataModel has been resolved.
    // Safe to call before a state exists: the api is stored and used when the
    // globals are next installed.
    void attach_instances(std::unique_ptr<game::InstanceApi> api);
    [[nodiscard]] game::InstanceApi* instances() const noexcept { return instance_api_.get(); }

    void queue_teleport_script(std::string script);
    [[nodiscard]] const std::vector<std::string>& teleport_queue() const noexcept {
        return teleport_queue_;
    }
    // Drains the queue. A teleport that never happens leaves the scripts here, so
    // a failed teleport does not silently consume them.
    std::vector<std::string> take_teleport_queue();

    // FFlag store. Reads return an empty view for a name the module never set.
    [[nodiscard]] std::string_view flag(std::string_view name) const;
    void                           set_flag(std::string name, std::string value);

private:
    Registry();
    void bind_shared_globals(lua_State* L);
    void install_api_into(lua_State* L, int table_index);

    std::vector<std::unique_ptr<Environment>>          environments_;
    std::vector<Environment*>                          threads_;  // host first, then coroutines
    std::unordered_map<lua_State*, Environment*>       by_state_;
    lua_State*                                         host_ = nullptr;
    std::unordered_map<std::string, std::string>       flags_;
    ConsoleSink                                        console_sink_;
    std::vector<std::string>                           teleport_queue_;
    // Installed unready and replaced once the client offsets are known; a script
    // always sees a `game` table, ready or not.
    std::unique_ptr<game::InstanceApi>                 instance_api_;
    int                                                shared_globals_ref_ = kNoRef;
    int                                                identity_counter_ = kIdentityReplicated;
};

}  // namespace potassium::executor
