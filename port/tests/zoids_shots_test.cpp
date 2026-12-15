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
static unsigned sent;

void net_menu_session_send(const unsigned char *data, int length, int kind)
{
    assert(kind == ZOIDS_MSG_SHOTS && length <= ZOIDS_NET_MAX_PAYLOAD);
    assert(sent < sizeof packets / sizeof *packets);
    auto &packet = packets[sent++];
    memcpy(&packet, data, length);
    assert(packet.size() == length && packet.header.attempt == 1);
}

int main()
{
    ZbShotFrame source = {};
    ZbShotAssembly receiver = {};
    for (unsigned i = 0; i < NET_SHOT_POOL; ++i)
        source.shots[i].id = 256 + i;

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
        if (count < NET_SHOT_POOL) assert(!receiver.frame.shots[count].id);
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
