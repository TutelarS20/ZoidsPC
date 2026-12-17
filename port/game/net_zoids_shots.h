#pragma once

// Each tick is self-contained. A lost part leaves the last complete frame
// visible until a newer one completes. Never blend across partial frames.
struct ZbShotHeader {
    u32 attempt, tick;
    u16 total, part;
};

struct ZbShotRecord {
    NetShot shot;
    ZbShotVisual visual;
};

struct ZbShotPacket {
    static constexpr unsigned capacity = (ZOIDS_NET_MAX_PAYLOAD - sizeof(ZbShotHeader)) / sizeof(ZbShotRecord);
    ZbShotHeader header;
    ZbShotRecord records[capacity];

    static unsigned parts(unsigned total) { return total ? (total + capacity - 1) / capacity : 1; }
    unsigned offset() const { return header.part * capacity; }
    unsigned count() const {
        unsigned left = header.total - offset();
        return left < capacity ? left : capacity;
    }
    // Keep fixed slot ranges for out-of-order assembly. Omit unused trail
    // coordinates from each record, independently of all earlier packets.
    static constexpr unsigned prefix = sizeof(ZbShotRecord) - sizeof(ZbShotVisual::offset);
    int encode(u8 *wire) const {
        memcpy(wire, &header, sizeof header);
        unsigned pos = sizeof header;
        for (unsigned i = 0; i < count(); ++i) {
            const auto &r = records[i];
            memcpy(wire + pos, &r, prefix);
            pos += prefix;
            for (int j = 0; j < 7; ++j) {
                if (!(r.visual.mask & (1u << j))) continue;
                memcpy(wire + pos, r.visual.offset[j], sizeof r.visual.offset[j]);
                pos += sizeof r.visual.offset[j];
            }
        }
        return pos;
    }

    bool decode(const u8 *wire, unsigned len) {
        if (!wire || len < sizeof header || len > sizeof *this) return false;
        memcpy(&header, wire, sizeof header);
        if (header.total > NET_SHOT_POOL || header.part >= parts(header.total)) return false;
        unsigned pos = sizeof header;
        for (unsigned i = 0; i < count(); ++i) {
            auto &r = records[i];
            if (pos + prefix > len) return false;
            r = {};
            memcpy(&r, wire + pos, prefix);
            pos += prefix;
            if (!r.visual.valid()) return false;
            for (int j = 0; j < 7; ++j) {
                if (!(r.visual.mask & (1u << j))) continue;
                if (pos + sizeof r.visual.offset[j] > len) return false;
                memcpy(r.visual.offset[j], wire + pos, sizeof r.visual.offset[j]);
                pos += sizeof r.visual.offset[j];
            }
        }
        return pos == len;
    }
};
static_assert(ZbShotPacket::capacity * 31 >= NET_SHOT_POOL, "assembly mask");
static_assert(sizeof(ZbShotPacket) <= ZOIDS_NET_MAX_PAYLOAD);

struct ZbShotFrame {
    u32 tick;
    NetShot shots[NET_SHOT_POOL];
    ZbShotVisual visuals[NET_SHOT_POOL];

    void send(u32 attempt, unsigned total,
              void (*send_packet)(const u8 *, int, int) = net_menu_session_send) const {
        ZbShotPacket packet;
        packet.header = {attempt, tick, (u16)total, 0};
        for (; packet.header.part < packet.parts(total); ++packet.header.part) {
            for (unsigned i = 0; i < packet.count(); ++i) {
                const unsigned j = packet.offset() + i;
                packet.records[i] = {shots[j], visuals[j]};
            }
            u8 wire[sizeof packet];
            const int length = packet.encode(wire);
            send_packet(wire, length, ZOIDS_MSG_SHOTS);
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
        for (unsigned i = 0; i < packet.count(); ++i) {
            frame.shots[packet.offset() + i] = packet.records[i].shot;
            frame.visuals[packet.offset() + i] = packet.records[i].visual;
        }
        mask |= bit;
        return true;
    }
};
