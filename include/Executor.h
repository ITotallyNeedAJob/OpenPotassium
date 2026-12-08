#pragma once
// Executor surface. Recovered from the inline-XOR string table (1,492 literals,
// see data/strings_immediate_xor.txt) plus the Luau AST layer linked into the
// module (Luau::Compiler visitors, Luau::CompilerOptions FFlag names).
//
// The globals the module installs, in the order the registration walk emits them
// (the table is built top-down and the entries are laid out consecutively in
// .text from offset 0x5DE0, the console family first):
//
//   consolecreate consoledestroy consoleinput consolesettitle consoleprint
//   clearlines clear
//   __index __newindex   (metatable slots, not globals)
//   get_namecall_method setnamecallmethod
//   getthreadidentity setthreadidentity  (and the set/get pair)
//   identifyexecutor   -> "v2.7.1" (blob at .text+0x69884 / +0x698B6)
//   request print warn
//   getfenv newcclosure
//
// The Luau option strings (LuauOptimizeExportTable, LuauCompileBuiltins,
// LuauFastpcall, LuauGcTraceUdata, ...) are passed to Luau::Compiler as
// CompileOptions fields, not installed as globals.

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Luau {
struct lua_State;
}  // namespace Luau

namespace potassium::executor {

// Names installed into the global table, in registration order.
extern const std::vector<std::string_view> kGlobalNames;

// "v2.7.1" — reconstructed from the inline XOR blob at .text+0x69884.
inline constexpr std::string_view kVersion = "v2.7.1";

// One registered native. The original stores these in a vector of four-word
// closures (fn, name, upvalue count, id) built during the registration walk.
struct Global final {
    std::string_view name;
    void*            fn = nullptr;
    int              upvalues = 0;
    int              id = 0;
};

class Registry {
public:
    static Registry& instance();

    void install(Luau::lua_State* L);
    void uninstall(Luau::lua_State* L);

    [[nodiscard]] const std::vector<Global>& globals() const noexcept { return globals_; }

private:
    void build();
    bool installed_ = false;
    std::vector<Global> globals_;
};

// Lua-callable entry points. Each receives the state as its only argument; the
// return count is the number of values pushed.
int lua_consolecreate(Luau::lua_State* L);
int lua_consoledestroy(Luau::lua_State* L);
int lua_consoleinput(Luau::lua_State* L);
int lua_consolesettitle(Luau::lua_State* L);
int lua_consoleprint(Luau::lua_State* L);
int lua_clear(Luau::lua_State* L);
int lua_get_namecall_method(Luau::lua_State* L);
int lua_setnamecallmethod(Luau::lua_State* L);
int lua_getthreadidentity(Luau::lua_State* L);
int lua_setthreadidentity(Luau::lua_State* L);
int lua_identifyexecutor(Luau::lua_State* L);
int lua_request(Luau::lua_State* L);
int lua_getfenv(Luau::lua_State* L);
int lua_newcclosure(Luau::lua_State* L);

}  // namespace potassium::executor
