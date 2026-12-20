#include "config_file.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>
#include "port.h"
#include "net_zoids.h"
#include "net_join_stats.h"

enum { INTERVAL_MS = 1000, PROBES = 8 };
static struct {
    int active;
    SDL_IOStream *file;
    Uint64 start, next, last_rx, last_pong, sent[PROBES];
    uint32_t probe, echoed, rtt, peak;
    NetDelivery down, up;
} stats;

static SDL_SpinLock overlay_lock;
static char overlay[128];

void net_join_overlay(char *line, size_t size)
{
    SDL_LockSpinlock(&overlay_lock);
    SDL_strlcpy(line, overlay, size);
    SDL_UnlockSpinlock(&overlay_lock);
}

static void publish(const char *line)
{
    SDL_LockSpinlock(&overlay_lock);
    SDL_strlcpy(overlay, line, sizeof overlay);
    SDL_UnlockSpinlock(&overlay_lock);
}

static void write_line(const char *text)
{
    if (!stats.file) return;
    char line[448];
    size_t len = SDL_snprintf(line, sizeof line, "+%llu ms  %s\r\n",
                              (unsigned long long)(SDL_GetTicks() - stats.start), text);
    if (len >= sizeof line || SDL_WriteIO(stats.file, line, len) != len || !SDL_FlushIO(stats.file)) {
        port_log("JOIN: cannot write zoids_join.txt: %s\n", SDL_GetError());
        SDL_CloseIO(stats.file);
        stats.file = NULL;
    }
}

void net_join_begin(int version)
{
    net_join_end(ZOIDS_END_NORMAL);
    stats.active = 1;
    stats.start = stats.last_rx = SDL_GetTicks();
    char *path = NULL;
    const char *base = port_config_base_dir();
    if (base && SDL_asprintf(&path, "%szoids_join.txt", base) >= 0) {
        stats.file = SDL_IOFromFile(path, "ab");
        SDL_free(path);
    }
    if (!stats.file) port_log("JOIN: cannot open zoids_join.txt: %s\n", SDL_GetError());
    SDL_Time utc;
    SDL_DateTime date = {0};
    if (SDL_GetCurrentTime(&utc)) SDL_TimeToDateTime(utc, &date, true);
    char line[192];
    snprintf(line, sizeof line, "=== JOIN %04d-%02d-%02d %02d:%02d:%02d local | ZLZB v%d ===",
             date.year, date.month, date.day, date.hour, date.minute, date.second, version);
    write_line(line);
    write_line("Ping = RTT. Perdida acumulada estimada (faltantes/esperados). RX = desde HOST, TX = hacia HOST.");
    publish("JOIN   Connecting...");
}

void net_join_event(const char *event, unsigned revision, unsigned attempt)
{
    if (!stats.active) return;
    char line[128];
    snprintf(line, sizeof line, "%s  revision=%u intento=%u", event, revision, attempt);
    write_line(line);
}

static void loss(char *out, size_t size, const NetDelivery *d)
{
    if (!d->highest) SDL_strlcpy(out, "--", size);
    else snprintf(out, size, "%.2f%%", 100.0 * (d->highest - d->received) / d->highest);
}

static void sample(Uint64 now)
{
    char rx[16], tx[16], ping[24] = "--", line[320];
    const NetDelivery *down = &stats.down, *up = &stats.up;
    loss(rx, sizeof rx, down);
    const int fresh = stats.echoed && now - stats.last_pong < 3 * INTERVAL_MS;
    if (fresh) snprintf(ping, sizeof ping, "%u ms", stats.rtt);
    loss(tx, sizeof tx, up);
    snprintf(line, sizeof line, "JOIN   Ping %s    Loss RX %s   TX %s", ping, rx, fresh ? tx : "--");
    publish(line);
    snprintf(line, sizeof line,
             "Ping=%s pico=%u ms | RX=%s (%u/%u) TX=%s (%u/%u) | duplicadosRX=%u reordenadosRX=%u sinRX=%llu ms sondeo=%u eco=%u",
             ping, stats.peak, rx, down->highest - down->received, down->highest,
             tx, up->highest - up->received, up->highest, down->duplicates, down->reordered,
             (unsigned long long)(now - stats.last_rx), stats.probe, stats.echoed);
    write_line(line);
}

uint32_t net_join_poll(uint64_t now)
{
    if (!stats.active || now < stats.next) return 0;
    if (stats.probe) sample(now);
    stats.next = now + INTERVAL_MS;
    ++stats.probe;
    stats.sent[stats.probe % PROBES] = now;
    return stats.probe;
}

void net_join_receive(uint32_t seq)
{
    net_delivery_record(&stats.down, seq);
    stats.last_rx = SDL_GetTicks();
}

int net_join_rtt(void)
{
    return stats.echoed && SDL_GetTicks() - stats.last_pong < 3 * INTERVAL_MS ? (int)stats.rtt : -1;
}

void net_join_pong(uint32_t id, uint32_t highest, uint32_t received)
{
    if (id <= stats.echoed || id > stats.probe || stats.probe - id >= PROBES ||
        received > highest || highest < stats.up.highest) return;
    stats.echoed = id;
    stats.last_pong = SDL_GetTicks();
    stats.rtt = (uint32_t)(stats.last_pong - stats.sent[id % PROBES]);
    if (stats.rtt > stats.peak) stats.peak = stats.rtt;
    stats.up.highest = highest;
    stats.up.received = received;
}

void net_join_end(int reason)
{
    if (!stats.active) return;
    static const char *const reasons[] = {
        [ZOIDS_END_NORMAL] = "Fin de sesion", [ZOIDS_END_CANCELLED] = "Cancelado por JOIN",
        [ZOIDS_END_PEER_CANCELLED] = "Cancelado por HOST", [ZOIDS_END_TIMEOUT] = "Tiempo de espera agotado",
        [ZOIDS_END_TRANSPORT] = "Error de transporte o datos", [ZOIDS_END_CHANGED] = "Configuracion incompatible",
        [ZOIDS_END_LIMIT] = "Limite de sesion"
    };
    sample(SDL_GetTicks());
    write_line((unsigned)reason < SDL_arraysize(reasons) ? reasons[reason] : "Desconexion");
    if (stats.file) SDL_CloseIO(stats.file);
    memset(&stats, 0, sizeof stats);
    publish("");
}
