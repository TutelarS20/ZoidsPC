#ifndef PORT_ONLINE_FARM_STATE_H
#define PORT_ONLINE_FARM_STATE_H

enum { SQUAD_NAME_BYTES = 25 };
typedef struct PortSquadMember {
    char name[SQUAD_NAME_BYTES], model[32];
    unsigned long long portrait;
    int ping, hp, max_hp, ready, pilot_id;
} PortSquadMember;

struct PortOnlineFarmState {
    int player_count;
    PortSquadMember members[4];
    struct { char name[32], art[24]; } pilots[4];
    int local_ready;
    int player;
    unsigned char fly_status;
    char message[64];
};

#ifdef __cplusplus
extern "C" {
#endif
int port_squad_name_valid(const char *name);
void port_online_farm_publish(struct PortOnlineFarmState *state);
#ifdef __cplusplus
}
#endif

#endif
