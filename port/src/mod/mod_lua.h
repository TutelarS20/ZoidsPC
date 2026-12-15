#ifndef PORT_MOD_LUA_H
#define PORT_MOD_LUA_H

#ifdef __cplusplus
extern "C" {
#endif

void port_lua_battle_start(void);
void port_lua_frame(float dt);
void port_lua_battle_end(int result);
void port_lua_shutdown(void);
int port_lua_active(void);

#ifdef __cplusplus
}
#endif

#endif
