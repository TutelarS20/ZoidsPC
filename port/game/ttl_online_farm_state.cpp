#include "../src/port_online_farm_state.h"
#include "../src/net_zoids_fly_rule.h"
#include "../src/net_squad_garage.h"

extern "C" void port_online_farm_publish(PortOnlineFarmState *state)
{
    *state = PortOnlineFarmState{};
    state->local_ready = zoids_lobby_local_ready();
    state->player = zoids_lobby_player();
    state->player_count = zoids_lobby_player_count();
    squad_members(state->members);
    if (state->player >= 0 && state->player < state->player_count)
        state->members[state->player].ready = state->local_ready;
    state->fly_status = zoids_lobby_fly_status();
}
