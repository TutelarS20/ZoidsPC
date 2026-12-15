#include "battle_preview_labels.h"

namespace {
// English fallback for untranslated data. The supplied display name wins.
// The two titles share the first 47 identities except 15 (Judgeman).
constexpr const char *common[] = {
    "BIT","LEENA","BRAD","HARRY","VEGA","JACK","LEON","NAOMI","MARY","CHRIS",
    "KELLY","KIRKLAND","STOLLER","PIERCE","HOOMA",nullptr,"VAN & FIONA","IRVINE",
    "HERMAN","RAVEN","HILTZ","REESE","SCHUBALTZ","THOMAS","ROSSO","VIOLA","PROZEN",
    "ATHLE","REINA","BLOOD","FLAM","ZAN","TITA","ALBANE","MAX","REINER","CLAUDIA",
    "GARD","LEZARD","LEVIATHE","VIPER","IMPERIAL OPERATOR","REPUBLIC OPERATOR",
    "REPUBLIC SOLDIER A","REPUBLIC SOLDIER B","IMPERIAL SOLDIER A","IMPERIAL SOLDIER B"
};

}

const char *battle_pilot_fallback(PreviewPilot p)
{
    if (p.id < 0 || p.bank == PilotBank::Custom) return nullptr;
    if (p.bank == PilotBank::VS1) {
        if (p.id == 15) return "JUDGEMAN";
        if (p.id == 47) return "REPUBLIC SOLDIER";
        if (p.id == 52) return "IMPERIAL SOLDIER";
        if (p.id >= 47 && p.id <= 56) return "SOLDIER";
    }
    if (unsigned(p.id) < sizeof common / sizeof *common) return common[p.id];
    if (p.bank != PilotBank::VS3) return nullptr;
    switch (p.id) {
    case 47: return "VAN & FIONA";
    case 48: return "WOMAN";
    case 49: return "MAN";
    case 59: return "RAVEN";
    case 60: return "MOONBAY";
    case 61: return "JAMIE";
    case 62: return "LINEBACK";
    case 63: return "SHOMA";
    case 64: return "KOUKI";
    case 65: return "REIKA";
    case 66: return "ZERU";
    case 67: return "JUNO";
    case 72: return "ARROW";
    case 73: return "LEDA";
    case 74: return "ALMA";
    case 76: return "SCUDE";
    case 77: return "MINA";
    case 119: return "LUKE"; // Alternate record used alongside Blake.
    }
    constexpr const char *fuzors[] = {
        "RD","SWEET","HELMUT","SIGMA","AMY","MATT","BLAKE","BURTON","GUMMIE","CIAO",
        "RASTANI","MALLOY","RATTLE","BOURNE","SAMANTHA","KEITH","JEAN","ROGER",
        "VARETH","FAN","TSURUGI","MARVIS","LUKE","ALPHA RICHTER"
    };
    return p.id >= 95 && p.id <= 118 ? fuzors[p.id - 95] : nullptr;
}

namespace {
void format(char (&out)[32], PreviewPilot p)
{
    const char *src = p.name;
    unsigned n = 0;
    if (src) {
        while (n < sizeof out - 1 && src[n] >= ' ' && src[n] <= '~') {
            out[n] = src[n];
            ++n;
        }
        while (n && out[n - 1] == ' ') --n;
    }
    if (!n) {
        src = battle_pilot_fallback(p);
        if (!src) { out[0] = 0; return; }
        while (n < sizeof out - 1 && src[n]) {
            out[n] = src[n];
            ++n;
        }
    }
    // Van and Raven's age suffixes are roster metadata.
    if (p.bank == PilotBank::VS3 && (p.id == 16 || p.id == 19 || p.id == 47 || p.id == 59) &&
        n > 2 && out[n - 2] == ' ' && (out[n - 1] == '1' || out[n - 1] == '2')) n -= 2;
    out[n] = 0;
}
}

BattlePreviewLabels battle_preview_labels(PreviewPilot first, PreviewPilot second)
{
    BattlePreviewLabels labels{};
    format(labels.first, first);
    format(labels.second, second);
    if (!labels.first[0] || (second.id >= 0 && !labels.second[0])) return labels;
    char *out = labels.combined;
    for (const char *s = labels.first; *s;) *out++ = *s++;
    if (labels.second[0]) {
        *out++ = ' '; *out++ = '/'; *out++ = ' ';
        for (const char *s = labels.second; *s;) *out++ = *s++;
    }
    return labels;
}
