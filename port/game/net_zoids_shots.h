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
    // Keep the legacy 38-byte prefix and six bytes per joint for ordinary shots.
    // Part bit 15 selects the smaller batch size, mask bit 7 selects float coordinates.
    static constexpr unsigned prefix = sizeof(NetShot) + 6;
    static constexpr unsigned room = ZOIDS_NET_MAX_PAYLOAD - sizeof(ZbShotHeader);
    static constexpr unsigned capacity = room / (prefix + 7 * 6);
    static constexpr unsigned wide_capacity = room / (prefix + 7 * 12);
    ZbShotHeader header;
    bool wide_batch;
    ZbShotRecord records[capacity];

    static unsigned parts(unsigned total, bool wide = false) {
        unsigned n = wide ? wide_capacity : capacity;
        return total ? (total + n - 1) / n : 1;
    }
    unsigned offset() const { return header.part * (wide_batch ? wide_capacity : capacity); }
    unsigned count() const {
        unsigned left = header.total - offset();
        unsigned n = wide_batch ? wide_capacity : capacity;
        return left < n ? left : n;
    }
    // A long trail need not force extra datagrams if there is still room in its part.
    static bool needs_small_batches(const ZbShotVisual *visuals, unsigned total) {
        for (unsigned base = 0; base < total; base += capacity) {
            unsigned bytes = 0;
            for (unsigned i = base; i < total && i < base + capacity; ++i) {
                const auto &v = visuals[i];
                bytes += prefix + __builtin_popcount(v.mask) * (v.wide ? 12u : 6u);
            }
            if (bytes > room) return true;
        }
        return false;
    }
    int encode(u8 *wire) const {
        ZbShotHeader h = header;
        if (wide_batch) h.part |= 0x8000;
        memcpy(wire, &h, sizeof h);
        unsigned pos = sizeof h;
        for (unsigned i = 0; i < count(); ++i) {
            const auto &r = records[i];
            const auto &v = r.visual;
            if (pos + prefix + __builtin_popcount(v.mask) * (v.wide ? 12u : 6u) > ZOIDS_NET_MAX_PAYLOAD)
                return 0;
            memcpy(wire + pos, &r, prefix);
            if (v.wide) wire[pos + prefix - 1] |= 0x80;
            pos += prefix;
            for (int j = 0; j < 7; ++j) {
                if (!(v.mask & (1u << j))) continue;
                if (v.wide) {
                    memcpy(wire + pos, v.point[j], 12);
                    pos += 12;
                } else {
                    short steps[3];
                    for (int k = 0; k < 3; ++k) steps[k] = (short)v.point[j][k];
                    memcpy(wire + pos, steps, 6);
                    pos += 6;
                }
            }
        }
        return pos;
    }

    bool decode(const u8 *wire, unsigned len) {
        if (!wire || len < sizeof header || len > ZOIDS_NET_MAX_PAYLOAD) return false;
        memcpy(&header, wire, sizeof header);
        wide_batch = (header.part & 0x8000) != 0;
        header.part &= 0x7fff;
        if (header.total > NET_SHOT_POOL || header.part >= parts(header.total, wide_batch)) return false;
        unsigned pos = sizeof header;
        for (unsigned i = 0; i < count(); ++i) {
            auto &r = records[i];
            if (pos + prefix > len) return false;
            r = {};
            memcpy(&r, wire + pos, prefix);
            pos += prefix;
            auto &v = r.visual;
            v.wide = v.mask >> 7;
            v.mask &= 0x7f;
            if (!v.valid()) return false;
            for (int j = 0; j < 7; ++j) {
                if (!(v.mask & (1u << j))) continue;
                if (v.wide) {
                    if (pos + 12 > len) return false;
                    memcpy(v.point[j], wire + pos, 12);
                    pos += 12;
                    for (float x : v.point[j]) if (!__builtin_isfinite(x)) return false;
                } else {
                    if (pos + 6 > len) return false;
                    short steps[3];
                    memcpy(steps, wire + pos, 6);
                    pos += 6;
                    for (int k = 0; k < 3; ++k) v.point[j][k] = steps[k];
                }
            }
        }
        return pos == len;
    }
};
static_assert(ZbShotPacket::wide_capacity * 31 >= NET_SHOT_POOL, "assembly mask");
static_assert(__builtin_offsetof(ZbShotRecord, visual.mask) + 1 == ZbShotPacket::prefix);

struct ZbShotFrame {
    u32 tick;
    NetShot shots[NET_SHOT_POOL];
    ZbShotVisual visuals[NET_SHOT_POOL];

    void send(u32 attempt, unsigned total,
              void (*send_packet)(const u8 *, int, int) = net_menu_session_send) const {
        ZbShotPacket packet;
        packet.wide_batch = packet.needs_small_batches(visuals, total);
        packet.header = {attempt, tick, (u16)total, 0};
        for (; packet.header.part < packet.parts(total, packet.wide_batch); ++packet.header.part) {
            for (unsigned i = 0; i < packet.count(); ++i) {
                const unsigned j = packet.offset() + i;
                packet.records[i] = {shots[j], visuals[j]};
            }
            u8 wire[ZOIDS_NET_MAX_PAYLOAD];
            const int length = packet.encode(wire);
            if (length) send_packet(wire, length, ZOIDS_MSG_SHOTS);
        }
    }
};

struct ZbShotAssembly {
    ZbShotFrame frame;
    unsigned mask, total;
    bool wide_batch;

    bool complete() const { return mask == (1u << ZbShotPacket::parts(total, wide_batch)) - 1; }

    bool accept(const ZbShotPacket &packet) {
        const auto &h = packet.header;
        const unsigned bit = 1u << h.part;
        if (!mask || frame.tick != h.tick) {
            frame.tick = h.tick;
            mask = 0;
            total = h.total;
            wide_batch = packet.wide_batch;
            if (total < NET_SHOT_POOL) frame.shots[total] = {};
        }
        if (total != h.total || wide_batch != packet.wide_batch || (mask & bit)) return false;
        for (unsigned i = 0; i < packet.count(); ++i) {
            frame.shots[packet.offset() + i] = packet.records[i].shot;
            frame.visuals[packet.offset() + i] = packet.records[i].visual;
        }
        mask |= bit;
        return true;
    }
};
