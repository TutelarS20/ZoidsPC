#pragma once

enum class BattleAction { Exit, Hold, Present, Local, Host };

struct BattleSession {
    bool arena, mission;
    int player;
    unsigned attempt;

    bool standard() const { return !arena && !mission; }
    BattleAction poll(bool loading) const;
};
