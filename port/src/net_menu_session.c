#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "port_debug.h"
#include "net_internal.h"
#include "net_zoids_wire.h"
#include "net_join_stats.h"

/* ZLZB, version, kind, client nonce, host nonce, profile, reserved, content, sequence.
 * All multibyte fields are LE. Nonces bind a session, not authenticate a peer. */
enum { MENU_VERSION = ZOIDS_MENU_VERSION, MENU_HEADER = 24, MENU_CONNECT_MS = 60000,
       MENU_PING = 240, MENU_PONG = 241,
       MENU_SQUAD_WAIT_MS = 120000, MENU_IDLE_MS = 15000, MENU_CHALLENGE_MS = 2000, MENU_RETRY_MS = 150 };
typedef struct {
    NetEndpoint peer;
    uint32_t client, host, sequence;
    Uint64 deadline, challenge;
    NetDelivery from_join;
    unsigned sent, forced_drops;
    int connected, reported_drop, reported_duplicate, wide_trails;
} MenuLink;

static struct {
    MenuLink links[ZOIDS_PARTY_CAPACITY - 1];
    unsigned count, version, player, players;
    uint32_t content;
    Uint64 retry;
    MenuLink *pending;
    int role, state, debug_loss, drop_every, duplicate_every, reported_mismatch;
} menu;

int net_menu_session_active(void) { return menu.role != NET_OFF; }

unsigned net_menu_session_player(void) { return menu.player; }

unsigned net_menu_session_players(void) { return menu.players; }

int net_menu_wide_trails(void)
{
    if (menu.role != NET_HOST || menu.state != MENU_CONNECTED || !menu.count) return 0;
    for (unsigned i = 0; i < menu.count; ++i)
        if (!menu.links[i].wide_trails) return 0;
    return 1;
}

unsigned net_menu_session_connected(void)
{
    unsigned connected = 0;
    for (unsigned i = 0; i < menu.count; ++i) connected += menu.links[i].connected;
    return connected;
}

static uint32_t menu_nonce(void)
{
    static uint32_t serial;
    if (!serial) {
        Uint64 ticks = SDL_GetPerformanceCounter();
        serial = (uint32_t)(ticks ^ (ticks >> 32));
    }
    if (!++serial) ++serial;
    return serial;
}

static void menu_packet(MenuLink *link, int kind, const uint8_t *data, int len)
{
    uint8_t buf[MENU_HEADER + ZOIDS_NET_MAX_PAYLOAD] = {
        'Z', 'L', 'Z', 'B', (uint8_t)menu.version, (uint8_t)kind
    };
    zoids_put32(buf + 6, link->client);
    zoids_put32(buf + 10, kind == ZOIDS_MSG_HELLO ? 0 : link->host);
    buf[14] = ZOIDS_PROFILE_BATTLE_ONLINE;
    // Only the final confirmation assigns an identity. Waiting guests can
    // retry without reserving a permanent seat or guessing the team size.
    if (menu.version == ZOIDS_SQUAD_VERSION && menu.role == NET_HOST &&
        kind == ZOIDS_MSG_CONFIRM && menu.state == MENU_CONNECTED)
        buf[15] = (uint8_t)((menu.players << 4) | (link - menu.links + 1));
    zoids_put32(buf + 16, menu.content);
    if (len) memcpy(buf + MENU_HEADER, data, len);
    int control = kind != ZOIDS_MSG_HELLO && kind != ZOIDS_MSG_WELCOME &&
                  kind != ZOIDS_MSG_CONFIRM && kind != ZOIDS_MSG_CANCEL;
    // Number before simulated drops. A duplicate retains its original sequence.
    // Handshake packets have no delivery sequence. Old peers leave this word zero.
    if (kind == ZOIDS_MSG_CONFIRM && menu.role == NET_JOIN) zoids_put32(buf + 20, 1);
    if (control) zoids_put32(buf + 20, ++link->sequence);
    if (control && menu.debug_loss) {
        unsigned bit = kind == ZOIDS_MSG_PREPARE ? 1u :
                       kind == ZOIDS_MSG_RESULT ? 2u : kind == ZOIDS_MSG_ACK_RETURN ? 4u : 0;
        ++link->sent;
        if (bit && !(link->forced_drops & bit)) {
            link->forced_drops |= bit;
            port_log("ZOIDS LOBBY: injected first drop kind=%d\n", kind);
            return;
        }
        if (menu.drop_every > 0 && link->sent % (unsigned)menu.drop_every == 0) {
            if (!link->reported_drop) {
                link->reported_drop = 1;
                port_log("ZOIDS LOBBY: injected periodic drop\n");
            }
            return;
        }
    }
    net_udp_send(link->peer, buf, MENU_HEADER + len);
    if (control && menu.debug_loss && menu.duplicate_every > 0 &&
        link->sent % (unsigned)menu.duplicate_every == 0) {
        if (!link->reported_duplicate) {
            link->reported_duplicate = 1;
            port_log("ZOIDS LOBBY: injected duplicate\n");
        }
        net_udp_send(link->peer, buf, MENU_HEADER + len);
    }
}

void net_menu_session_stop(void)
{
    if (menu.role) net_udp_close();
    memset(&menu, 0, sizeof menu);
}

int net_menu_session_start(int selected, const char *ip, unsigned int content, unsigned players)
{
    if (menu.role || net_role() != NET_OFF) return MENU_ERROR;
    net_menu_session_stop();
    MenuLink *link = &menu.links[0];
    if ((players != ZOIDS_NET_MAX_HUMANS && players != ZOIDS_PARTY_CAPACITY) ||
        (selected != NET_HOST && selected != NET_JOIN) ||
        (selected == NET_JOIN && (!ip || !*ip)) ||
        !net_udp_open(selected == NET_JOIN ? ip : NULL, &link->peer))
        return menu.state = MENU_ERROR;
    menu.role = selected;
    menu.content = content;
    menu.players = players;
    if (selected == NET_JOIN) link->client = menu_nonce();
    menu.version = players == ZOIDS_PARTY_CAPACITY ? ZOIDS_SQUAD_VERSION : MENU_VERSION;
    menu.player = selected == NET_HOST ? ZOIDS_HOST : ZOIDS_JOIN;
    menu.count = selected == NET_HOST ? players - 1 : 1;
    Uint64 deadline = SDL_GetTicks() + (menu.version == ZOIDS_SQUAD_VERSION ? MENU_SQUAD_WAIT_MS : MENU_CONNECT_MS);
    for (unsigned i = 0; i < menu.count; ++i) menu.links[i].deadline = deadline;
    return menu.state = MENU_PENDING;
}

void net_menu_session_debug_loss(int enabled)
{
    menu.debug_loss = enabled;
    menu.drop_every = port_dbg_int("lan_drop_every");
    menu.duplicate_every = port_dbg_int("lan_duplicate_every");
}

int net_menu_session_poll(void)
{
    if (!menu.role) return menu.state;
    Uint64 now = SDL_GetTicks();
    for (unsigned i = 0; i < menu.count; ++i) {
        if (now < menu.links[i].deadline) continue;
        if (menu.role == NET_JOIN && menu.state == MENU_PENDING)
            net_join_event("Sin respuesta compatible. Revisar IP, UDP, version y datos", 0, 0);
        if (menu.version == ZOIDS_SQUAD_VERSION && menu.role == NET_HOST)
            net_menu_session_send(NULL, 0, ZOIDS_MSG_CANCEL);
        net_menu_session_stop();
        return menu.state = MENU_TIMEOUT;
    }
    MenuLink *link = &menu.links[0]; /* Only the client initiates probes. */
    if (menu.state == MENU_PENDING && menu.role == NET_JOIN && now >= menu.retry) {
        menu_packet(link, ZOIDS_MSG_HELLO, NULL, 0);
        if (link->host) menu_packet(link, ZOIDS_MSG_CONFIRM, NULL, 0);
        menu.retry = now + MENU_RETRY_MS;
    }
    if (menu.state == MENU_CONNECTED && menu.role == NET_JOIN) {
        uint32_t id = net_join_poll(now);
        if (id) {
            uint8_t probe[4];
            zoids_put32(probe, id);
            menu_packet(link, MENU_PING, probe, sizeof probe);
        }
    }
    return menu.state;
}

/* Reserve at most one link per endpoint. A duplicate HELLO repeats its
 * challenge. An expired unanswered challenge may be reclaimed. */
static MenuLink *menu_route(NetEndpoint from, int hello)
{
    MenuLink *available = NULL;
    Uint64 now = SDL_GetTicks();
    for (unsigned i = 0; i < menu.count; ++i) {
        MenuLink *link = &menu.links[i];
        if (menu.role == NET_HOST && !link->connected && now >= link->challenge) {
            if (!available) available = link;
            continue;
        }
        if (link->peer.addr == from.addr && link->peer.port == from.port) return link;
    }
    if (!hello || !available) return NULL;
    available->peer = from;
    available->client = available->host = 0;
    return available;
}

// Keep the Squad wire version even when the offline hangar has only two Zoids.
void net_menu_session_limit(unsigned players)
{
    if (menu.role == NET_HOST && menu.state == MENU_PENDING && players >= 2 &&
        players <= menu.count) menu.count = players - 1;
}

int net_menu_session_launch(void)
{
    if (menu.role != NET_HOST || menu.state != MENU_PENDING ||
        menu.version != ZOIDS_SQUAD_VERSION) return 0;
    unsigned guests = 0;
    for (unsigned i = 0; i < menu.count; ++i)
        if (menu.links[i].connected) menu.links[guests++] = menu.links[i];
    if (!guests) return 0;
    menu.pending = NULL;
    menu.count = guests;
    menu.players = guests + 1;
    menu.state = MENU_CONNECTED;
    for (unsigned i = 0; i < guests; ++i)
        menu_packet(&menu.links[i], ZOIDS_MSG_CONFIRM, NULL, 0);
    return 1;
}

static void menu_handshake(MenuLink *link, int kind, uint32_t client, uint32_t host, unsigned assignment, uint32_t features)
{
    Uint64 now = SDL_GetTicks();
    if (kind == ZOIDS_MSG_HELLO && menu.role == NET_HOST && client && !host) {
        if (!link->client) {
            link->client = client;
            link->host = menu_nonce();
            link->challenge = now + MENU_CHALLENGE_MS;
        }
        if (client == link->client) menu_packet(link, ZOIDS_MSG_WELCOME, NULL, 0);
        return;
    }
    if (!client || client != link->client || !host) return;
    if (kind == ZOIDS_MSG_WELCOME && menu.role == NET_JOIN && !link->connected) {
        link->host = host;
        menu_packet(link, ZOIDS_MSG_CONFIRM, NULL, 0);
    } else if (kind == ZOIDS_MSG_CONFIRM && host == link->host &&
               (link->connected || menu.role == NET_JOIN || now < link->challenge)) {
        if (!link->connected) {
            link->wide_trails = (features & 1) != 0;
            link->connected = 1;
            link->deadline = now + (menu.version == ZOIDS_SQUAD_VERSION ? MENU_SQUAD_WAIT_MS : MENU_IDLE_MS);
        }
        if (menu.version != ZOIDS_SQUAD_VERSION) {
            menu.state = MENU_CONNECTED;
        } else if (menu.role == NET_JOIN) {
            if (assignment && menu.state == MENU_PENDING) {
                menu.players = assignment >> 4;
                menu.player = assignment & 15;
                menu.state = MENU_CONNECTED;
            }
        } else if (net_menu_session_connected() == menu.count && net_menu_session_launch()) {
            return;
        }
        if (menu.role == NET_HOST) menu_packet(link, ZOIDS_MSG_CONFIRM, NULL, 0);
    }
}

/* The envelope checks direction and size before the consumer sees a payload.
 * Variable size layouts (Proposal/Config) are checked exactly by their codec. */
static int menu_payload(int sender, int kind, int len)
{
    switch (kind) {
    case ZOIDS_MSG_PROPOSAL:
        return len >= ZOIDS_WIRE_LOBBY_PROPOSAL &&
               len <= ZOIDS_WIRE_LOBBY_PROPOSAL + 4 * ZOIDS_NET_MAX_MOUNTS &&
               (len - ZOIDS_WIRE_LOBBY_PROPOSAL) % 4 == 0;
    case ZOIDS_MSG_CONFIG: {
        int base = ZOIDS_WIRE_CONFIG_PREFIX + ZOIDS_WIRE_CONFIG_HEADER + 3 * ZOIDS_WIRE_ENTRY;
        return sender == NET_HOST && len >= base &&
               len <= (menu.version == ZOIDS_SQUAD_VERSION ? ZOIDS_NET_MAX_PAYLOAD :
                       base + ZOIDS_NET_MAX_CPU * ZOIDS_WIRE_ENTRY + 12 * ZOIDS_NET_MAX_MOUNTS);
    }
    case ZOIDS_MSG_SQUAD_ORDER:
        return menu.version == ZOIDS_SQUAD_VERSION && sender == NET_JOIN && len == SQUAD_ORDER_BYTES;
    case ZOIDS_MSG_SQUAD_STOCK:
        return menu.version == ZOIDS_SQUAD_VERSION && sender == NET_HOST && len == SQUAD_STOCK_BYTES;
    case ZOIDS_MSG_SQUAD_PROFILE: return menu.version == ZOIDS_SQUAD_VERSION && len == SQUAD_PROFILE_BYTES;
    case ZOIDS_MSG_SQUAD_STATUS: return menu.version == ZOIDS_SQUAD_VERSION && len == SQUAD_STATUS_BYTES;
    case ZOIDS_MSG_PAUSE: return len == ZOIDS_WIRE_PAUSE;
    case ZOIDS_MSG_READY: return len == ZOIDS_WIRE_READY;
    case ZOIDS_MSG_PREPARE:
        return sender == NET_HOST && len == ZOIDS_WIRE_ATTEMPT;
    case ZOIDS_MSG_START:
        return sender == NET_HOST && len == ZOIDS_WIRE_LOADED;
    case ZOIDS_MSG_LOADED:
        return sender == NET_JOIN && len == ZOIDS_WIRE_LOADED;
    case ZOIDS_MSG_ACK_START:
        return sender == NET_JOIN && len == ZOIDS_WIRE_ATTEMPT;
    case ZOIDS_MSG_RETURN_LOBBY: return sender == NET_HOST && len == ZOIDS_WIRE_RETURN;
    case ZOIDS_MSG_ACK_RETURN: return sender == NET_JOIN && len == ZOIDS_WIRE_RETURN;
    case ZOIDS_MSG_HEARTBEAT: return len == 0 || len == ZOIDS_WIRE_ATTEMPT;
    case ZOIDS_MSG_RESULT: return sender == NET_HOST && len == ZOIDS_WIRE_RESULT;
    case ZOIDS_MSG_ACK_RESULT: return sender == NET_JOIN && len == ZOIDS_WIRE_RESULT;
    case ZOIDS_MSG_CANCEL: return len == 0;
    case ZOIDS_MSG_INPUT: return sender == NET_JOIN && len > 0 && len <= 128;
    case ZOIDS_MSG_TRAILS:
    case ZOIDS_MSG_FRAME:
    case ZOIDS_MSG_VFX:
    case ZOIDS_MSG_SHOTS: return sender == NET_HOST && len > 0 && len <= 1152;
    default: return 0; /* B/D sample kinds need their own schemas/direction checks. */
    }
}

int net_menu_session_status(void) { return menu.state; }

int net_menu_session_receive(unsigned char *payload, int capacity, int *kind, unsigned *sender)
{
    uint8_t buf[MENU_HEADER + ZOIDS_NET_MAX_PAYLOAD];
    NetEndpoint from;
    menu.pending = NULL;
    if (!menu.role) return NET_UDP_EMPTY;
    int n = net_udp_receive_status(&from, buf, sizeof buf);
    if (n == NET_UDP_ERROR) {
        net_menu_session_stop();
        menu.state = MENU_ERROR;
        return NET_UDP_EMPTY;
    }
    if (n == NET_UDP_EMPTY) return n;
    MenuLink *link = &menu.links[0];
    if (n >= 20 && menu.role == NET_JOIN && menu.state == MENU_PENDING &&
        !menu.reported_mismatch && menu_route(from, 0) && !memcmp(buf, "ZLZB", 4) &&
        zoids_get32(buf + 6) == link->client &&
        (buf[4] != menu.version || zoids_get32(buf + 16) != menu.content)) {
        menu.reported_mismatch = 1;
        net_join_event(buf[4] != menu.version ? "Version de red incompatible" :
                       "Datos del juego incompatibles", 0, 0);
    }
    if (n < MENU_HEADER || memcmp(buf, "ZLZB", 4) || buf[4] != menu.version ||
        buf[14] != ZOIDS_PROFILE_BATTLE_ONLINE ||
        zoids_get32(buf + 16) != menu.content)
        return NET_UDP_DISCARDED;
    uint32_t client = zoids_get32(buf + 6), host = zoids_get32(buf + 10);
    if (buf[15]) {
        unsigned players = buf[15] >> 4, seat = buf[15] & 15;
        if (menu.version != ZOIDS_SQUAD_VERSION || menu.role != NET_JOIN ||
            buf[5] != ZOIDS_MSG_CONFIRM || !seat || seat >= players ||
            players > ZOIDS_PARTY_CAPACITY) return NET_UDP_DISCARDED;
    }
    link = menu_route(from, n == MENU_HEADER && buf[5] == ZOIDS_MSG_HELLO && client && !host);
    if (!link) return NET_UDP_DISCARDED;
    if (buf[5] == ZOIDS_MSG_HELLO || buf[5] == ZOIDS_MSG_WELCOME || buf[5] == ZOIDS_MSG_CONFIRM) {
        if (n == MENU_HEADER) menu_handshake(link, buf[5], client, host, buf[15], zoids_get32(buf + 20));
        return NET_UDP_DISCARDED;
    }
    int len = n - MENU_HEADER;
    if (!link->connected || !sender ||
        client != link->client || host != link->host)
        return NET_UDP_DISCARDED;
    const uint32_t seq = zoids_get32(buf + 20);
    const uint8_t *body = buf + MENU_HEADER;
    // Transport diagnostics never reach gameplay or reset its idle deadline.
    if (buf[5] == MENU_PING && menu.role == NET_HOST && len == 4) {
        uint8_t reply[12];
        net_delivery_record(&link->from_join, seq);
        zoids_put32(reply, zoids_get32(body));
        zoids_put32(reply + 4, link->from_join.highest);
        zoids_put32(reply + 8, link->from_join.received);
        menu_packet(link, MENU_PONG, reply, sizeof reply);
        return NET_UDP_DISCARDED;
    }
    if (buf[5] == MENU_PONG && menu.role == NET_JOIN && len == 12) {
        net_join_receive(seq);
        net_join_pong(zoids_get32(body), zoids_get32(body + 4), zoids_get32(body + 8));
        return NET_UDP_DISCARDED;
    }
    if (!menu_payload(menu.role == NET_HOST ? NET_JOIN : NET_HOST, buf[5], len) ||
        len > capacity || (len && !payload) || !kind) return NET_UDP_DISCARDED;
    if (menu.role == NET_JOIN) net_join_receive(seq);
    else net_delivery_record(&link->from_join, seq);
    if (len) memcpy(payload, buf + MENU_HEADER, len);
    *kind = buf[5];
    *sender = (unsigned)(link - menu.links);
    menu.pending = link;
    return len;
}

int net_menu_session_commit_rx(unsigned id)
{
    if (id >= menu.count || menu.pending != &menu.links[id]) return 0;
    menu.pending->deadline = SDL_GetTicks() + MENU_IDLE_MS;
    menu.pending = NULL;
    return 1;
}

void net_menu_session_send_to(unsigned id, const unsigned char *payload, int length, int kind)
{
    if (id < menu.count && menu.links[id].connected &&
        length >= 0 && length <= ZOIDS_NET_MAX_PAYLOAD &&
        (!length || payload) && menu_payload(menu.role, kind, length))
        menu_packet(&menu.links[id], kind, payload, length);
}

void net_menu_session_send(const unsigned char *payload, int length, int kind)
{
    for (unsigned i = 0; i < menu.count; ++i)
        net_menu_session_send_to(i, payload, length, kind);
}
