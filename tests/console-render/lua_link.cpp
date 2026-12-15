#include <climits>

extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}

int main() {
    lua_State *state = luaL_newstate();
    if (!state) return 1;
    luaL_openlibs(state);
    const int result = luaL_loadstring(state, "return 1 + 1");
    lua_close(state);
    return result == LUA_OK ? 0 : 2;
}
