// probe: does assigning the registry slot to the _G table work
#include <cstdio>
#include <lua.h>
#include <lualib.h>

static int probe(lua_State* L) {
    lua_pushstring(L, "hi");
    return 1;
}

int main() {
    lua_State* L = luaL_newstate();
    luaL_openlibs(L);

    lua_getglobal(L, "_G");
    lua_pushcclosurek(L, &probe, "probe", 0, nullptr);
    lua_setfield(L, -2, "probe");

    lua_rawseti(L, LUA_REGISTRYINDEX, LUA_GLOBALSINDEX);

    lua_getglobal(L, "probe");
    std::printf("probe=%d\n", lua_type(L, -1));
    lua_getglobal(L, "print");
    std::printf("print=%d\n", lua_type(L, -1));
    return 0;
}
