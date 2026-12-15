#pragma once

// A terrain ID does not identify a pilot bank. Future mixed encounters may
// use pilots from different titles on either side of the same card.
enum class PilotBank { VS3, VS1, Custom };
struct PreviewPilot {
    PilotBank bank;
    int id;
    const char *name = nullptr;
};

struct BattlePreviewLabels {
    char first[32], second[32], combined[68];
};
const char *battle_pilot_fallback(PreviewPilot pilot);
BattlePreviewLabels battle_preview_labels(PreviewPilot first, PreviewPilot second);
