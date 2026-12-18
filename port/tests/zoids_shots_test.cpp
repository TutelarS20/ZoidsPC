#include <assert.h>
#include <string.h>
#include "../src/net_zoids.h"
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
#include "../game/net_battle_internal.h"
#include "../src/net_internal.h"
#include "../game/net_zoids_shots.h"

static ZbShotPacket packets[NET_SHOT_POOL / ZbShotPacket::wide_capacity + 1];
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
        if (v.mask) v.point[6][2] = -100 - (int)i;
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

    // Same shot as the campaign regression: the last joint is 516.549 units behind.
    const float origin[3] = {-205.042572f, 131.418411f, -381.15979f};
    ZbShotVisual long_tail = {};
    long_tail.mask = 15;
    long_tail.point[3][2] = 135.389511f;
    auto legacy = long_tail;
    legacy.capture(origin, false);
    assert(!legacy.wide && legacy.point[3][2] == 32767);
    long_tail.capture(origin, true);
    assert(long_tail.wide && long_tail.position(3, 2, origin[2]) == 135.389511f);
    assert(legacy.position(3, 2, origin[2]) == origin[2] + 32767.f / 64.f);
    ZbShotVisual normal = {};
    normal.mask = 1;
    normal.point[0][0] = -512.f;
    normal.point[0][1] = 32767.f / 64.f;
    const float zero[3] = {};
    normal.capture(zero, true);
    assert(!normal.wide && normal.point[0][0] == -32768 && normal.point[0][1] == 32767);
    for (auto &v : source.visuals) v = normal;
    source.visuals[0] = long_tail;
    sent = bytes = 0;
    ++source.tick;
    source.send(1, ZbShotPacket::capacity);
    assert(sent == 1 && !packets[0].wide_batch);
    assert(receiver.accept(packets[0]) && receiver.complete());
    assert(receiver.frame.visuals[0].position(3, 2, origin[2]) == 135.389511f);
    assert(!receiver.frame.visuals[1].wide);

    // Every shot has seven distant joints, including negative coordinates.
    for (auto &v : source.visuals) {
        v = {};
        v.mask = 127;
        v.point[6][0] = -17334.0879f;
        v.capture(zero, true);
    }
    sent = bytes = 0;
    ++source.tick;
    source.send(1, NET_SHOT_POOL);
    assert(sent == ZbShotPacket::parts(NET_SHOT_POOL, true));
    for (unsigned i = sent; i-- > 0;) {
        assert(packets[i].wide_batch && receiver.accept(packets[i]));
        assert(!receiver.accept(packets[i]));
        assert(receiver.complete() == (i == 0));
    }
    assert(!memcmp(source.visuals, receiver.frame.visuals, sizeof source.visuals));
    u8 wire[ZOIDS_NET_MAX_PAYLOAD];
    int size = packets[0].encode(wire);
    float invalid = __builtin_nanf("");
    memcpy(wire + sizeof(ZbShotHeader) + ZbShotPacket::prefix, &invalid, sizeof invalid);
    ZbShotPacket malformed;
    assert(!malformed.decode(wire, size));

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
