#include "../src/port_online_result.h"
#include "../src/net_zoids_rewards.h"

extern "C" int SeOn(int);
namespace {
constexpr unsigned BannerFrames = ZOIDS_RESULT_BANNER_FRAMES;
constexpr unsigned RankDelay = 60;
constexpr unsigned PointsPerFrame = 5;
}

// Only animate the replicated award. Never run the save or rank calculation on Join.
extern "C" void zoids_tally_step(PortOnlineResult *view, unsigned frame, int skip)
{
    auto &r = view->battle;
    const unsigned rows[] = {r.time_bp, r.host_hp_bp, r.join_hp_bp, r.bonus_bp[0], r.bonus_bp[1]};
    if (r.outcome != ZOIDS_RESULT_VICTORY) return;
    unsigned largest = 0;
    for (unsigned row : rows) if (row > largest) largest = row;
    const unsigned finish = BannerFrames + ZOIDS_BP_REVEAL +
                            (largest + PointsPerFrame - 1) / PointsPerFrame + RankDelay;
    if (frame < BannerFrames) return;
    view->tally_frame = frame - BannerFrames + 1;
    const bool counting = view->tally_frame > ZOIDS_BP_REVEAL;
    if (!view->show_rank && (frame >= finish || (counting && skip))) {
        view->show_rank = 1;
        if (r.rank) SeOn(0x57);
    }
    view->can_skip = counting && !view->show_rank;
    const unsigned limit = view->show_rank ? largest : view->tally_frame > ZOIDS_BP_REVEAL
        ? (view->tally_frame - ZOIDS_BP_REVEAL) * PointsPerFrame : 0;
    for (int i = 0; i < ZOIDS_BP_ROWS; ++i) {
        view->shown[i] = rows[i] < limit ? rows[i] : limit;
        view->shown[ZOIDS_BP_ROWS] += view->shown[i];
    }
}
