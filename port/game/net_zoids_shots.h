#pragma once

// Each tick is self-contained. A lost part leaves the last complete frame
// visible until a newer one completes. Never blend across partial frames.
struct ZbShotHeader {
    u32 attempt, tick;
    u16 total, part;
};

struct ZbShotPacket {
    static constexpr unsigned capacity = (ZOIDS_NET_MAX_PAYLOAD - sizeof(ZbShotHeader)) / sizeof(NetShot);
    ZbShotHeader header;
    NetShot shots[capacity];

    static unsigned parts(unsigned total) { return total ? (total + capacity - 1) / capacity : 1; }
    unsigned offset() const { return header.part * capacity; }
    unsigned count() const {
        unsigned left = header.total - offset();
        return left < capacity ? left : capacity;
    }
    int size() const { return sizeof header + count() * sizeof(NetShot); }
};
static_assert(sizeof(ZbShotPacket) <= ZOIDS_NET_MAX_PAYLOAD);

struct ZbShotFrame {
    u32 tick;
    NetShot shots[NET_SHOT_POOL];

    void send(u32 attempt, unsigned total) const {
        ZbShotPacket packet;
        packet.header = {attempt, tick, (u16)total, 0};
        for (; packet.header.part < packet.parts(total); ++packet.header.part) {
            memcpy(packet.shots, shots + packet.offset(), packet.count() * sizeof(NetShot));
            net_menu_session_send((const u8 *)&packet, packet.size(), ZOIDS_MSG_SHOTS);
        }
    }
};

struct ZbShotAssembly {
    ZbShotFrame frame;
    unsigned mask, total;

    bool complete() const { return mask == (1u << ZbShotPacket::parts(total)) - 1; }

    bool accept(const ZbShotPacket &packet) {
        const auto &h = packet.header;
        const unsigned bit = 1u << h.part;
        if (!mask || frame.tick != h.tick) {
            frame.tick = h.tick;
            mask = 0;
            total = h.total;
            if (total < NET_SHOT_POOL) frame.shots[total] = {};
        }
        if (total != h.total || (mask & bit)) return false;
        memcpy(frame.shots + packet.offset(), packet.shots, packet.count() * sizeof(NetShot));
        mask |= bit;
        return true;
    }
};
