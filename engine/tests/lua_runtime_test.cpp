extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}

int main() {
    lua_State *state = luaL_newstate();
    if (!state) return 1;
    luaL_openlibs(state);
    if (luaL_loadstring(state, "return 6 * 7") != LUA_OK || lua_pcall(state, 0, 1, 0) != LUA_OK) {
        lua_close(state);
        return 2;
    }
    const bool result = lua_isinteger(state, -1) && lua_tointeger(state, -1) == 42;
    lua_close(state);
    return result ? 0 : 3;
}
