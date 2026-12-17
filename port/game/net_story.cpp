/* Mission Mode keeps the native menu/save loop on the host. Only combat
   enters the network simulation. Both peers use the same attempt number. */
extern "C" {
#include "../../src/game/main_unit_internal.h"
#include "../src/net_internal.h"
#include "../src/net_zoids_wire.h"
#include "../src/port_game.h"
#include "net_battle_internal.h"
#include "net_story_farm.h"

void port_vs3_loading_frame(void (*capture)(void));
int story_encode_roster(u8 *out, int capacity, unsigned attempt, const ZoidsNetLoadout &guest);
int story_decode_roster(const u8 *in, int length, unsigned attempt);
void story_restore_roster(void);
static unsigned attempt;
// Offer: tag, campaign, map, little-endian attempt, encoded roster.
// Result and acknowledgement: tag, outcome, little-endian attempt.
enum { OFFER_HEADER = 7, RESULT_SIZE = 6 };
static u8 offer[ZOIDS_NET_MAX_PAYLOAD];
static int offer_size;
enum { OFFER = 0x71, END = 0x72, ACK = 0x73, LEAVE = 0x77 };

static void result_packet(u8 tag, u8 result)
{
    u8 packet[RESULT_SIZE] = {tag, result};
    zoids_put32(packet + 2, attempt);
    net_send(packet, sizeof packet);
}

int net_story_result(const u8 *data, int length)
{
    if (length != RESULT_SIZE || data[0] != END || zoids_get32(data + 2) != attempt ||
        data[1] > 3) return 0;
    winF = data[1];
    result_packet(ACK, data[1]);
    return 1;
}

void net_story_offer(void) { net_send(offer, offer_size); }

static void start_attempt(void)
{
    net_story_set_playing(1);
    net_new_round();
    net_story_reset(attempt);
}

static void leave_story(void)
{
    net_story_disconnect();
    story_farm_reset();
    net_story_reset_rounds();
    attempt = offer_size = 0;
}

void net_story_close_room(void)
{
    if (net_story_role() == NET_HOST)
        for (int i = 0; i < 3; ++i) result_packet(LEAVE, 0);
    leave_story();
    OSReport("FARM ROOM: Mission closed\n");
}

int net_story_peer_left(const u8 *data, int n)
{
    return net_story_role() == NET_JOIN && n == RESULT_SIZE &&
           data[0] == LEAVE && zoids_get32(data + 2) == attempt;
}

void net_story_begin(void)
{
    if (net_story_from_menu() && net_story_role() == NET_HOST && GameMode.game_type == 9) {
        // The native campaign returned to the title instead of launching another map.
        net_story_close_room();
        return;
    }
    if (net_story_role() != NET_HOST || GameMode.game_type != 4 ||
        (unsigned)GameMode.map >= 100) return;
    ZoidsNetLoadout guest = {};
    port_boot_progress(PORT_BOOT_STORY, -1, 0);
    for (;;) {
        story_farm_publish(true);
        u8 data[ZOIDS_NET_MAX_PAYLOAD];
        const int n = net_receive(data, sizeof data);
        if (story_farm_accept(data, n, &guest)) break;
        port_vs3_loading_frame(nullptr);
        VIWaitForRetrace();
    }
    port_boot_progress(PORT_BOOT_NONE, 0, 0);
    offer[0] = OFFER;
    offer[1] = PORT_IS_BL_CAMPAIGN;
    offer[2] = (u8)GameMode.map;
    zoids_put32(offer + 3, ++attempt);
    const int size = story_encode_roster(offer + OFFER_HEADER, sizeof offer - OFFER_HEADER, attempt, guest);
    if (!size) port_fatal("Mission Mode: invalid host roster");
    offer_size = size + OFFER_HEADER;
    start_attempt();
    net_story_offer();
    OSReport("STORY: host campaign=%d map=%d attempt=%u\n", offer[1], GameMode.map, attempt);
}

void net_story_wait(void)
{
    OSReport("STORY: waiting for host to enter Mission Mode\n");
    const int old_loading = dspLoadF;
    dspLoadF = 1;
    port_boot_progress(PORT_BOOT_STORY, attempt ? winF : 0, 0);
    bool ready = false;
    for (;;) {
        u8 data[ZOIDS_NET_MAX_PAYLOAD];
        int n = net_receive(data, sizeof data);
        if (net_story_peer_left(data, n)) {
            port_boot_progress(PORT_BOOT_NONE, 0, 0);
            dspLoadF = old_loading;
            leave_story();
            GameMode.game_type = 9;
            GameMode.win = 0;
            return;
        }
        if (n == RESULT_SIZE && attempt) net_story_result(data, n);
        if (!ready && story_farm_receive(data, n)) {
            port_boot_progress(PORT_BOOT_NONE, 0, 0);
            // Enter through the native mission load path. It builds the same
            // Farm resources, restrictions and launch confirmation as the host.
            GameMode.game_type = 4;
            GameMode.f2C = story_guest_country();
            GameMode.win = 1;
            ttlMain();
            if (!net_story_role()) {
                dspLoadF = old_loading;
                GameMode.game_type = 9;
                GameMode.win = 0;
                return;
            }
            ready = true;
            port_boot_progress(PORT_BOOT_STORY, -1, 0);
        }
        if (ready) story_farm_ready();
        if (ready && n > OFFER_HEADER && data[0] == OFFER && data[1] <= 1 && data[2] < 100 &&
            zoids_get32(data + 3) == attempt + 1) {
            port_boot_progress(PORT_BOOT_NONE, 0, 0);
            dspLoadF = old_loading;
            if (data[1] && !port_bl_available)
                port_fatal("Mission Mode: Battle Legends data required");
            port_campaign = data[1] ? PORT_CAMPAIGN_BL : PORT_CAMPAIGN_DEFAULT;
            GameMode.game_type = 4;
            GameMode.map = data[2];
            GameMode.f08 = GameMode.win = 0;
            if (!rdMapInfo(1, GameMode.map))
                port_fatal("Mission Mode: missing M%03d", GameMode.map);
            if (!story_decode_roster(data + OFFER_HEADER, n - OFFER_HEADER, attempt + 1))
                port_fatal("Mission Mode: invalid mission roster");
            ++attempt;
            start_attempt();
            OSReport("STORY: join campaign=%d map=%d attempt=%u\n", data[1], GameMode.map, attempt);
            return;
        }
        port_vs3_loading_frame(nullptr);
        VIWaitForRetrace();
    }
}

void net_story_finish(void)
{
    if (!net_story_role() || !net_role()) return;
    OSReport("STORY: result=%d attempt=%u\n", winF, attempt);
    if (net_role() == NET_HOST) {
        for (int frame = 0; frame < 180; ++frame) {
            result_packet(END, (u8)winF);
            u8 data[ZOIDS_NET_MAX_PAYLOAD];
            int n = net_receive(data, sizeof data);
            if (n == RESULT_SIZE && data[0] == ACK && data[1] == winF &&
                zoids_get32(data + 2) == attempt) break;
            VIWaitForRetrace();
        }
        story_restore_roster();
    }
    story_farm_close();
    net_story_set_playing(0);
    net_story_reset(0);
}
}
