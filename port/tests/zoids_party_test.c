/* No disc or save required. Exercise the real menu transport on localhost,
 * independently of the two-player v16 game config and the renderer. */
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/net_internal.h"
#include "../src/net_join_stats.h"
#include "../src/net_zoids_ready.h"
#include "../src/net_zoids_roster_ack.h"

/* No CLI session, debug console or join log in the transport fixture. */
int net_role(void) { return NET_OFF; }
int port_dbg_int(const char *name) { return 0; }
void port_log(const char *fmt, ...) {}
void net_join_event(const char *event, unsigned revision, unsigned attempt) {}
uint32_t net_join_poll(uint64_t now) { return 0; }
void net_join_receive(uint32_t seq) {}
void net_join_pong(uint32_t id, uint32_t highest, uint32_t received) {}

static void party_test(unsigned count)
{
    ZoidsParty host;
    assert(zoids_party_init(&host, 0, count));
    assert(host.links == count - 1);
    ZoidsOwnership owners;
    zoids_ownership_reset(&owners);
    ZoidsReady ready = {.sequence = {1}, .offer = 1};
    ZoidsRosterAck loaded = {.local = 42};
    unsigned mask = 0;
    for (unsigned id = count - 1; id; --id) {
        ZoidsParty guest;
        assert(zoids_party_init(&guest, id, count));
        assert(guest.links == 1 && guest.remote[0] == ZOIDS_HOST);
        unsigned slot = 3 * id + 1;
        assert(zoids_ownership_bind(&owners, id, slot));
        assert(owners.player[slot] == (int)id && owners.slot[id] == (int)slot);
        assert(!zoids_ownership_bind(&owners, 0, slot));
        assert(!zoids_ownership_bind(&owners, id, 0));
        assert(!zoids_ready_confirmed(&ready, &host));
        assert(zoids_ready_receive(&ready, 0, id, id*2+1, 0));
        assert(zoids_ready_echo(&ready, 0, id) == id*2+1);
        assert(zoids_ready_receive(&ready, 0, id, id*2+1, 1));
        assert(!zoids_roster_all_loaded(&loaded, &host));
        loaded.remote[id] = 42;
        assert(zoids_party_ack(&host, &mask, id) == (id == 1));
        assert(!zoids_party_ack(&host, &mask, id));
    }
    assert(owners.player[3] == -1);
    assert(zoids_roster_all_loaded(&loaded, &host));
    assert(zoids_roster_ack_matches(&loaded, &host));
    loaded.remote[1]++;
    assert(!zoids_roster_ack_matches(&loaded, &host));
    assert(zoids_ready_confirmed(&ready, &host));
    assert(zoids_ready_receive(&ready, 0, 1, 4, 0));
    assert(!zoids_ready_receive(&ready, 0, 1, 3, 1));
    assert(!zoids_ready_confirmed(&ready, &host));
    assert(!zoids_ready_receive(&ready, 0, 0, 1, 1));
    assert(!zoids_party_ack(&host, &mask, count));
}

enum { CONTENT = 12345, GUESTS = ZOIDS_PARTY_CAPACITY - 1 };

static int guest(uint8_t tag, unsigned players)
{
    assert(net_menu_session_start(NET_JOIN, "127.0.0.1", CONTENT, GUESTS + 1) == MENU_PENDING);
    const Uint64 deadline = SDL_GetTicks() + 8000;
    Uint64 retry = 0;
    unsigned replies = 0;
    while (SDL_GetTicks() < deadline) {
        if (net_menu_session_poll() == MENU_CONNECTED && SDL_GetTicks() >= retry) {
            assert(net_menu_session_players() == players);
            net_menu_session_send(&tag, 1, ZOIDS_MSG_INPUT);
            retry = SDL_GetTicks() + 30;
        }
        uint8_t body[8];
        int kind;
        unsigned link;
        int n = net_menu_session_receive(body, sizeof body, &kind, &link);
        if (n >= 0) {
            assert(!link && net_menu_session_commit_rx(link));
            if (kind == ZOIDS_MSG_HEARTBEAT && n == 0) return replies ? 0 : 1;
            assert(kind == ZOIDS_MSG_FRAME && n == 2 && body[0] == tag);
            assert(body[1] == net_menu_session_player());
            ++replies;
            net_menu_session_send(&tag, 1, ZOIDS_MSG_INPUT);
        }
        SDL_Delay(1);
    }
    return 1;
}

static void loopback(const char *exe, unsigned guests)
{
    SDL_Process *children[GUESTS];
    assert(net_menu_session_start(NET_HOST, NULL, CONTENT, GUESTS + 1) == MENU_PENDING);
    for (unsigned i = 0; i < guests; ++i) {
        char tag[] = {(char)('A' + i), (char)('1' + guests), 0};
        const char *args[] = {exe, tag, NULL};
        children[i] = SDL_CreateProcess(args, false);
        assert(children[i]);
    }
    uint8_t tags[GUESTS] = {0};
    unsigned seen = 0, repeated = 0;
    const Uint64 deadline = SDL_GetTicks() + 8000;
    while (SDL_GetTicks() < deadline && repeated != (1u << guests) - 1) {
        assert(net_menu_session_poll() > MENU_OFF);
        if (guests < GUESTS && net_menu_session_status() == MENU_PENDING &&
            net_menu_session_connected() == guests) assert(net_menu_session_launch());
        uint8_t tag;
        unsigned link;
        int kind;
        int n = net_menu_session_receive(&tag, 1, &kind, &link);
        if (n < 0) { SDL_Delay(1); continue; }
        assert(n == 1 && kind == ZOIDS_MSG_INPUT && link < guests);
        assert(!net_menu_session_commit_rx((link + 1) % GUESTS));
        assert(net_menu_session_commit_rx(link) && !net_menu_session_commit_rx(link));
        assert(tag >= 'A' && tag < 'A' + guests);
        if (!tags[link]) {
            assert(!(seen & (1u << (tag - 'A'))));
            seen |= 1u << (tag - 'A');
            tags[link] = tag;
        } else {
            assert(tags[link] == tag);
            repeated |= 1u << link;
        }
        const uint8_t reply[] = {tag, (uint8_t)(link + 1)};
        net_menu_session_send_to(link, reply, sizeof reply, ZOIDS_MSG_FRAME);
    }
    assert(net_menu_session_status() == MENU_CONNECTED && repeated == (1u << guests) - 1);
    assert(net_menu_session_players() == guests + 1);
    assert(net_menu_wide_trails());
    assert(!net_menu_session_launch());
    net_menu_session_send(NULL, 0, ZOIDS_MSG_HEARTBEAT);
    for (unsigned i = 0; i < guests; ++i) {
        int code;
        assert(SDL_WaitProcess(children[i], true, &code) && !code);
        SDL_DestroyProcess(children[i]);
    }
}

int main(int argc, char **argv)
{
    if (argc == 2) {
        int rc = guest((uint8_t)argv[1][0], argv[1][1] - '0');
        net_menu_session_stop();
        return rc;
    }
    for (unsigned i = 2; i <= ZOIDS_PARTY_CAPACITY; ++i) party_test(i);
    assert(net_menu_session_start(NET_HOST, NULL, CONTENT, GUESTS + 2) == MENU_ERROR);
    for (unsigned guests = 1; guests <= GUESTS; ++guests) {
        loopback(argv[0], guests);
        net_menu_session_stop();
    }
    puts("PASS: party 2-4, roster, ready/load/acks, UDP host + 1-3 independent guests");
    return 0;
}
