#ifndef PORT_NET_INTERNAL_H
#define PORT_NET_INTERNAL_H

/* IPv4 address and port in network byte order; no socket types outside net_udp. */
typedef struct { unsigned int addr; unsigned short port; } NetEndpoint;
enum { NET_UDP_EMPTY = -1, NET_UDP_DISCARDED = -2, NET_UDP_ERROR = -3 };
int net_udp_open(const char *join_ip, NetEndpoint *server);
void net_udp_close(void);
int net_udp_receive(NetEndpoint *from, unsigned char *data, int cap);
int net_udp_receive_status(NetEndpoint *from, unsigned char *data, int cap);
void net_udp_send(NetEndpoint to, const unsigned char *data, int len);

enum {
    NET_OFF, NET_HOST, NET_JOIN,
    NET_MISSION_CONTROL = 7,
    NET_MISSION_REPLY = 8,
    NET_MISSION_HUD = 9,
    /* Wire payload is strictly smaller than the transport's 1152-byte cap. */
    NET_MISSION_HUD_MAX = 1151
};
/* Prefix shared by the future single-role HUD sample; type 9 is not admitted. */
typedef struct {
    unsigned int attempt;
    unsigned int tick;
    unsigned char role;
    unsigned char reserved[3];
} NetMissionHudHeader;
int net_role(void);
int net_coop(void);
void net_set_coop(int enabled);
int net_mission(void);
void net_set_mission(int mission);
void net_set_solo_debug(int enabled);
int net_start(int role, const char *ip);
int net_content_id(unsigned int *id);
int net_accept(void);
int net_receive(unsigned char *payload, int capacity);
void net_send(const unsigned char *payload, int length);
int net_receive_message(unsigned char *payload, int capacity, int *kind);
void net_send_message(const unsigned char *payload, int length, int kind);
/* Non-blocking menu-session API; independent of the CLI net_role() lifecycle. */
enum { MENU_OFF, MENU_PENDING, MENU_CONNECTED, MENU_ERROR = -1, MENU_TIMEOUT = -2 };
/* Connections are zero-based local handles, never player or Zoid indices. */
int net_menu_session_start(int role, const char *ip, unsigned int content, unsigned players);
int net_menu_session_active(void);
unsigned net_menu_session_player(void);
unsigned net_menu_session_players(void);
int net_menu_session_launch(void);
unsigned net_menu_session_connected(void);
int net_menu_session_poll(void);
int net_menu_session_status(void);
/* Read exactly one datagram (-1 empty, -2 skipped, >=0 payload length).
 * Only commit the last delivered datagram after all phase/semantic checks
 * and the atomic state update. Rejected packets cannot refresh liveness. */
int net_menu_session_receive(unsigned char *payload, int capacity, int *kind, unsigned *link);
int net_menu_session_commit_rx(unsigned link);
void net_menu_session_send_to(unsigned link, const unsigned char *payload, int length, int kind);
void net_menu_session_send(const unsigned char *payload, int length, int kind);
void net_menu_session_debug_loss(int enabled);
void net_menu_session_stop(void);
/* ZOIDS BATTLE profile samples, admitted only after the lobby handshake. */
enum { NET_ZOIDS_INPUT = 50, NET_ZOIDS_FRAME = 51, NET_ZOIDS_SHOTS = 52 };
int zoids_battle_common_fingerprint(unsigned int *id);
int zoids_battle_arena_fingerprint(const char *record_path,
                                   unsigned int physical_stage_id, unsigned int *id);
int net_mission_flow_enabled(void);
int mission_take_retry(void);
void net_mission_commit_rx(void);
void net_mission_reload_grace(void);
void net_mission_timed_out(void);

#endif
