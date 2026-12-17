#include <assert.h>
#include <string.h>
#include "../src/net_zoids.h"
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
#include "../game/net_battle_internal.h"
#include "../src/net_internal.h"
#include "../game/net_zoids_shots.h"

static ZbShotPacket packets[NET_SHOT_POOL / ZbShotPacket::capacity + 1];
static unsigned sent, bytes;

void net_menu_session_send(const unsigned char *data, int length, int kind)
{
    assert(kind == ZOIDS_MSG_SHOTS && length <= ZOIDS_NET_MAX_PAYLOAD);
    assert(sent < sizeof packets / sizeof *packets);
    bytes += length + 24; // application envelope, excluding IP and UDP
    auto &packet = packets[sent++];
    assert(!packet.decode(data, length - 1));
    assert(packet.decode(data, length) && packet.header.attempt == 1);
    u8 extra[sizeof packet + 1] = {};
    memcpy(extra, data, length);
    assert(!packet.decode(extra, length + 1));
}

int main()
{
    ZbShotFrame source = {};
    ZbShotAssembly receiver = {};
    for (unsigned i = 0; i < NET_SHOT_POOL; ++i) {
        source.shots[i].id = 256 + i;
        auto &v = source.visuals[i];
        v.mask = i % 3 == 0 ? 127 : i % 3 == 1 ? 0x41 : 0;
        if (v.mask) v.offset[6][2] = -100 - (int)i;
        source.visuals[i].hit = i;
    }
    ZbShotVisual bad = {};
    assert(bad.valid());
    bad.clip = 2;
    assert(!bad.valid());
    bad.clip = 0;
    bad.mask = 128;
    assert(!bad.valid());
    bad.mask = 2;
    assert(!bad.valid());

    // Reuse the same receiver from a full pool down to the empty frame.
    for (int count = NET_SHOT_POOL; count >= 0; --count) {
        ++source.tick;
        sent = 0;
        source.send(1, count);
        assert(sent == ZbShotPacket::parts(count));
        for (unsigned i = sent; i-- > 0;) {
            assert(receiver.accept(packets[i]));
            assert(!receiver.accept(packets[i]));
            assert(receiver.complete() == (i == 0));
        }
        assert(!memcmp(source.shots, receiver.frame.shots, count * sizeof(NetShot)));
        assert(!memcmp(source.visuals, receiver.frame.visuals, count * sizeof(ZbShotVisual)));
        if (count < NET_SHOT_POOL) assert(!receiver.frame.shots[count].id);
    }
    // Cost at both extremes and with the two trail lengths in B005.
    for (int mode = 0; mode < 3; ++mode) {
        for (unsigned i = 0; i < NET_SHOT_POOL; ++i) {
            auto &v = source.visuals[i];
            v = {};
            v.mask = mode == 0 ? 0 : mode == 1 ? (i % 2 ? 3 : 31) : 127;
        }
        ++source.tick;
        sent = bytes = 0;
        source.send(1, NET_SHOT_POOL);
        assert(bytes == (mode == 0 ? 8140u : mode == 1 ? 12340u : 16540u));
        for (unsigned i = 0; i < sent; ++i) assert(receiver.accept(packets[i]));
        assert(receiver.complete());
        assert(!memcmp(source.visuals, receiver.frame.visuals, sizeof source.visuals));
    }

    // Lose a part. The next tick must not publish data from the lost frame.
    ++source.tick;
    sent = 0;
    source.send(1, NET_SHOT_POOL);
    assert(receiver.accept(packets[0]) && !receiver.complete());
    ++source.tick;
    sent = 0;
    source.send(1, 0);
    assert(receiver.accept(packets[0]) && receiver.complete());
    assert(!receiver.frame.shots[0].id);
}
