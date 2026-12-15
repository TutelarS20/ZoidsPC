#include "../game/battle_preview_labels.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <cstdio>

// Optional stdin fixture: one pair of pilot IDs per encounter, -1 for solo.
static void check_roster(const char *path)
{
    std::ifstream data(path, std::ios::binary);
    assert(data);
    auto pilot = [&](int id, char (&buf)[32]) {
        if (id >= 0) {
            data.seekg(id * 0x68);
            assert(data.read(buf, sizeof buf));
        }
        return PreviewPilot{PilotBank::VS3, id, buf};
    };
    int a, b, encounters = 0;
    while (std::scanf("%d %d", &a, &b) == 2) {
        char first[32]{}, second[32]{};
        const auto labels = battle_preview_labels(pilot(a, first), pilot(b, second));
        assert(labels.combined[0] && (b < 0 || labels.second[0]));
        assert(battle_preview_labels({PilotBank::VS3, a}, {PilotBank::VS3, b}).combined[0]);
        ++encounters;
    }
    assert(encounters);
    std::printf("Verified %d preview captions with and without localized data.\n", encounters);
}

int main(int argc, char **argv)
{
    if (argc == 2) check_roster(argv[1]);
    constexpr PreviewPilot solo{PilotBank::VS3, -1};
    auto labels = battle_preview_labels({PilotBank::VS3, 5, "JACK    "}, {PilotBank::VS3, 11});
    assert(!std::strcmp(labels.combined, "JACK / KIRKLAND"));
    labels = battle_preview_labels({PilotBank::VS3, 20}, solo);
    assert(!std::strcmp(labels.combined, "HILTZ") && !labels.second[0]);
    labels = battle_preview_labels({PilotBank::VS1, 47}, {PilotBank::VS3, 47, "VAN & FIONA 1 "});
    assert(!std::strcmp(labels.combined, "REPUBLIC SOLDIER / VAN & FIONA"));
    labels = battle_preview_labels({PilotBank::VS1, 15}, {PilotBank::VS1, 52});
    assert(!std::strcmp(labels.combined, "JUDGEMAN / IMPERIAL SOLDIER"));
    labels = battle_preview_labels({PilotBank::VS3, 101}, {PilotBank::VS3, 119, "\x81\xa1"});
    assert(!std::strcmp(labels.combined, "BLAKE / LUKE"));
    labels = battle_preview_labels({PilotBank::Custom, 301, "PILOT 2"}, solo);
    assert(!std::strcmp(labels.combined, "PILOT 2"));
    labels = battle_preview_labels({PilotBank::Custom, 5}, solo);
    assert(!labels.combined[0]);
    labels = battle_preview_labels({PilotBank::Custom, 302, "   "}, solo);
    assert(!labels.combined[0]);
    for (int id = 0; id <= 56; ++id)
        assert(battle_preview_labels({PilotBank::VS1, id}, solo).combined[0]);
}
