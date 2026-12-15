#include "../src/net_zoids_progress.h"
#include "../src/net_zoids_rewards.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

void port_log(const char *fmt, ...) { (void)fmt; }

static void test_bp(void)
{
    s32 rows[ZOIDS_BP_ROWS];
    const s32 expected[] = {240, 1200, 700, 80, 0};
    zoids_bp_rows(rows, 1499, 1200, 700, 80, 0);
    assert(!memcmp(rows, expected, sizeof rows));
    zoids_bp_rows(rows, 60000, 1200, 0, 0, 0);
    assert(rows[0] == 9999 && rows[2] == 0);
    zoids_bp_rows(rows, -1, 1200, 0, 0, 0);
    assert(rows[0] == 0);
}

static void test_progress(void)
{
    ZoidsProgress sent = {3, 1, 2, 24, ZOIDS_PROGRESS_SAVE_FAILED, {0}}, received;
    uint8_t bytes[ZOIDS_PROGRESS_BYTES];
    sent.flags[0] = 1;
    sent.flags[14] = (int8_t)0x80;
    zoids_progress_encode(bytes, &sent);
    assert(zoids_progress_decode(&received, bytes));
    assert(received.wins == 3 && received.losses == 1 && received.draws == 2 && received.seconds == 24);
    assert(received.status == sent.status && !memcmp(received.flags, sent.flags, sizeof sent.flags));
    bytes[16] = 0x80;
    assert(!zoids_progress_decode(&received, bytes));
}

static void test_result(void)
{
    ZoidsBattleResult sent = {
        .outcome = ZOIDS_RESULT_VICTORY, .reason = ZOIDS_RESULT_ELIMINATION,
        .elapsed_ticks = 151, .remaining_ticks = 449, .time_bp = 70,
        .host_hp_bp = 500, .join_hp_bp = 0, .total_bp = 570, .rank = 2, .campaign_rank = 1
    }, received;
    uint8_t bytes[ZOIDS_WIRE_RESULT_DATA];
    zoids_result_encode(bytes, &sent);
    assert(zoids_result_decode(&received, bytes));
    assert(received.rank == 2 && received.campaign_rank == 1 && received.total_bp == 570);
    bytes[ZOIDS_WIRE_RESULT_BP_END] = 6;
    assert(!zoids_result_decode(&received, bytes));
    sent = (ZoidsBattleResult){.outcome = ZOIDS_RESULT_DEFEAT, .reason = ZOIDS_RESULT_ELIMINATION};
    assert(zoids_result_valid(&sent));
    sent.campaign_rank = 1;
    assert(!zoids_result_valid(&sent));
    sent = (ZoidsBattleResult){.outcome = ZOIDS_RESULT_DRAW, .reason = ZOIDS_RESULT_TIMEOUT};
    assert(zoids_result_valid(&sent));
    sent.total_bp = sent.host_hp_bp = 1;
    assert(!zoids_result_valid(&sent));
}

int main(void)
{
    test_bp();
    test_progress();
    test_result();
    puts("battle progress: BP rows, result and campaign projection OK");
    return 0;
}
