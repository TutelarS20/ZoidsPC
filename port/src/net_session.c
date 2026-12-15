#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "port_debug.h"
#include "net_internal.h"

/* ZLAN, protocol, kind, client nonce, server nonce, content key. */
enum { VERSION = 9, HELLO = 1, WELCOME, DATA, REJECT, MISSION_DATA, MISSION_SHOTS, HEADER = 18, MAX_DATA = 1152 };
#define MISSION_TIMEOUT (-1)
static NetEndpoint peer;
static int role, paired, rejected;
static int coop;
static int mission;
static int solo_debug;
static Uint64 peer_deadline;
static int mission_timeout_reported;
static int mission_flow_deadline_started;
static unsigned int sent;
static int drop_every, duplicate_every;
static unsigned char header[HEADER] = {'Z','L','A','N',VERSION};

int net_role(void) { return role; }
int net_coop(void) { return coop; }
void net_set_coop(int enabled) { coop = enabled != 0; }
int net_mission(void) { return mission; }
void net_set_mission(int selected) { mission = selected; if (selected) coop = 1; }
void net_set_solo_debug(int enabled) { solo_debug = enabled != 0; }

int net_start(int selected, const char *ip)
{
    unsigned int content;
    if (net_menu_session_active() || role != NET_OFF) return 0;
    if (!net_content_id(&content)) return 0;
    memcpy(header+14, &content, 4);
    if (!net_udp_open(ip, &peer)) return 0;
    atexit(net_udp_close);
    role = selected;
    drop_every = port_dbg_int("lan_drop_every");
    duplicate_every = port_dbg_int("lan_duplicate_every");
    Uint64 nonce = SDL_GetPerformanceCounter();
    Uint32 id = (Uint32)(nonce ^ (nonce >> 32));
    memcpy(header + (role == NET_HOST ? 10 : 6), &id, 4);
    return 1;
}

static void control(int kind)
{
    header[5] = (unsigned char)kind;
    net_udp_send(peer, header, HEADER);
}

int net_receive_message(unsigned char *payload, int capacity, int *kind)
{
    unsigned char buf[HEADER + MAX_DATA];
    NetEndpoint from;
    for (int i = 0; i < 32; ++i) {
        int n = net_udp_receive(&from, buf, sizeof buf);
        if (n < 0) break;
        if (n < HEADER || memcmp(buf, header, 4)) continue;
        if ((paired || role == NET_JOIN) && (peer.addr != from.addr || peer.port != from.port)) continue;
        if (role == NET_JOIN && !paired && n == HEADER && buf[5] == REJECT &&
            !memcmp(buf+6, header+6, 4)) {
            rejected = 1;
            break;
        }
        if (buf[4] != VERSION || memcmp(buf+14, header+14, 4)) {
            if (role == NET_HOST && !paired && n == HEADER && buf[5] == HELLO) {
                buf[5] = REJECT;
                net_udp_send(from, buf, HEADER);
            }
            continue;
        }
        if (role == NET_HOST && buf[5] == HELLO && n == HEADER) {
            if (paired && memcmp(buf+6, header+6, 4)) continue;
            peer = from;
            memcpy(header+6, buf+6, 4);
            control(WELCOME);
            paired = 1;
        } else if (!paired && role == NET_JOIN && buf[5] == WELCOME && n == HEADER &&
                   !memcmp(header+6, buf+6, 4)) {
            memcpy(header+10, buf+10, 4);
            paired = 1;
        } else if (paired &&
                   (buf[5] == DATA || buf[5] == MISSION_DATA ||
                    (buf[5] == MISSION_SHOTS && role == NET_JOIN && mission) ||
                    (buf[5] == NET_MISSION_CONTROL && role == NET_JOIN && mission == 21) ||
                    (buf[5] == NET_MISSION_REPLY && role == NET_HOST && mission == 21)) &&
                   !memcmp(header+6, buf+6, 8) &&
                   n <= HEADER + MAX_DATA &&
                   n > HEADER && n-HEADER <= capacity) {
            const int length = n - HEADER;
            if ((buf[5] == NET_MISSION_CONTROL && length != 28) ||
                (buf[5] == NET_MISSION_REPLY && length != 12))
                continue;
            memcpy(payload, buf+HEADER, n-HEADER);
            if (kind) *kind = buf[5];
            if (!(mission == 21 && net_mission_flow_enabled()) &&
                buf[5] != NET_MISSION_CONTROL && buf[5] != NET_MISSION_REPLY)
                peer_deadline = SDL_GetTicks() + 15000;
            return n-HEADER;
        }
    }
    if (capacity > 0 && paired) {
        Uint64 now = SDL_GetTicks();
        if (mission == 21 && net_mission_flow_enabled() &&
            !mission_flow_deadline_started) {
            /* First poll is after mission loading; don't inherit an old deadline. */
            peer_deadline = now + 60000;
            mission_flow_deadline_started = 1;
            mission_timeout_reported = 0;
        } else if (!peer_deadline) {
            peer_deadline = now + 60000;
        }
        if (now >= peer_deadline) {
            if (mission == 21 && net_mission_flow_enabled()) {
                if (!mission_timeout_reported) {
                    mission_timeout_reported = 1;
                    net_mission_timed_out();
                }
                return MISSION_TIMEOUT;
            }
            port_log("LAN: peer timed out\n");
            port_log_flush();
            exit(1);
        }
    }
    return 0;
}

/* Called only after a mission consumer has validated the complete message. */
void net_mission_commit_rx(void)
{
    if (paired && mission == 21 && net_mission_flow_enabled()) {
        peer_deadline = SDL_GetTicks() + 15000;
        mission_timeout_reported = 0;
    }
}

/* Local reload boundary, not an acknowledgement of a received packet. */
void net_mission_reload_grace(void)
{
    if (paired && mission == 21 && net_mission_flow_enabled())
        peer_deadline = SDL_GetTicks() + 60000;
}

int net_receive(unsigned char *payload, int capacity)
{
    int kind = 0;
    int n = net_receive_message(payload, capacity, &kind);
    return kind == DATA ? n : 0;
}

int net_accept(void)
{
    if (!role) return 1;
    if (solo_debug && role == NET_HOST && mission) {
        port_log("LAN: --solo-debug skips peer wait for coop mission entry check only\n");
        return 1;
    }
    Uint64 deadline = SDL_GetTicks() + 60000, retry = 0;
    while (!paired && !rejected && SDL_GetTicks() < deadline) {
        if (role == NET_JOIN && SDL_GetTicks() >= retry) {
            control(HELLO);
            retry = SDL_GetTicks() + 150;
        }
        net_receive(NULL, 0);
        SDL_Delay(5);
    }
    port_log("LAN: %s protocol %d: %s\n", role == NET_HOST ? "host" : "join", VERSION,
             paired ? "connected" : rejected ? "protocol or duel data mismatch" : "no compatible peer");
    return paired;
}

void net_send_message(const unsigned char *payload, int length, int kind)
{
    unsigned char buf[HEADER + MAX_DATA];
    if (!paired || length <= 0 || length > MAX_DATA) return;
    memcpy(buf, header, HEADER);
    buf[5] = (unsigned char)kind;
    memcpy(buf+HEADER, payload, length);
    ++sent;
    if (drop_every > 0 && sent % drop_every == 0) return;
    net_udp_send(peer, buf, HEADER+length);
    if (duplicate_every > 0 && sent % duplicate_every == 0)
        net_udp_send(peer, buf, HEADER+length);
}

void net_send(const unsigned char *payload, int length)
{
    net_send_message(payload, length, DATA);
}
