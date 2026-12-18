#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "port_debug.h"
#include "port_game.h"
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

/* The connection survives menus. Expose a combat role only while playing,
   so the host retains native input and saves during story screens. */
// Optional, header-only announcement. Older hosts ignore unknown message kinds.
enum { STORY_WIDE_TRAILS = 12 };
static int story, playing, from_menu, wide_trails;
static void control(int kind);
int net_story_wide_trails(void) { return story && paired && wide_trails; }
int net_story_from_menu(void) { return from_menu; }
void net_story_enable(void) { story = 1; }
int net_story_paired(void) { return story && paired; }
int net_story_enabled(void) { return story; }
int net_story_role(void) { return story ? role : NET_OFF; }
void net_story_set_playing(int active)
{
    playing = active;
    if (active && paired && story && role == NET_JOIN) control(STORY_WIDE_TRAILS);
    peer_deadline = 0;
}
int net_role(void) { return story && !playing ? NET_OFF : role; }
int net_coop(void) { return coop; }
void net_set_coop(int enabled) { coop = enabled != 0; }
int net_mission(void) { return mission; }
int net_mission_active(void) { return playing || (role && mission); }
void net_set_mission(int selected) { mission = selected; if (selected) coop = 1; }
void net_set_solo_debug(int enabled) { solo_debug = enabled != 0; }

int net_start(int selected, const char *ip)
{
    unsigned int content;
    if (net_menu_session_active() || role != NET_OFF) return 0;
    if (!net_content_id(&content)) return 0;
    if (story) content ^= 0x53545203u ^ ((unsigned)port_campaign << 24);
    memcpy(header+14, &content, 4);
    if (!net_udp_open(ip, &peer)) return 0;
    static int cleanup_registered;
    if (!cleanup_registered) cleanup_registered = atexit(net_udp_close) == 0;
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
            if (story) control(STORY_WIDE_TRAILS);
        } else if (paired && story && role == NET_HOST && n == HEADER &&
                   buf[5] == STORY_WIDE_TRAILS && !memcmp(header+6, buf+6, 8)) {
            wide_trails = 1;
        } else if (paired &&
                   (buf[5] == DATA || buf[5] == MISSION_DATA ||
                    (buf[5] == MISSION_SHOTS && role == NET_JOIN && net_mission_active()) ||
                    (story && playing && role == NET_JOIN &&
                     (buf[5] == NET_STORY_FX || buf[5] == NET_STORY_TRAILS)) ||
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
    if (capacity > 0 && paired && (!story || playing)) {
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

static Uint64 retry, deadline;

static void poll_handshake(void)
{
    if (role == NET_JOIN && SDL_GetTicks() >= retry) {
        control(HELLO);
        retry = SDL_GetTicks() + 150;
    }
    net_receive(NULL, 0);
}

void net_story_disconnect(void)
{
    if (!story) return;
    net_udp_close();
    wide_trails = from_menu = story = playing = coop = role = paired = rejected = 0;
    peer_deadline = retry = deadline = 0;
    memset(&peer, 0, sizeof peer);
    memset(header + 5, 0, HEADER - 5);
}

int net_story_connect(const char *ip, int campaign)
{
    if (role || net_menu_session_active()) return 0;
    from_menu = story = coop = 1;
    const int previous = port_campaign;
    port_campaign = campaign;
    const int ok = net_start(ip ? NET_JOIN : NET_HOST, ip);
    port_campaign = previous;
    if (!ok) {
        net_story_disconnect();
        return 0;
    }
    retry = 0;
    deadline = SDL_GetTicks() + 60000;
    return 1;
}

/* Menu owns the frame loop. Hosts can keep the room open until cancelled. */
int net_story_poll(void)
{
    if (!paired) poll_handshake();
    if (paired) return 1;
    if (rejected) return -1;
    return role == NET_JOIN && SDL_GetTicks() >= deadline ? -2 : 0;
}

int net_accept(void)
{
    if (!role) return 1;
    if (solo_debug && role == NET_HOST && mission) {
        port_log("LAN: --solo-debug skips peer wait for coop mission entry check only\n");
        return 1;
    }
    deadline = SDL_GetTicks() + 60000;
    retry = 0;
    while (!paired && !rejected && SDL_GetTicks() < deadline) {
        poll_handshake();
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
