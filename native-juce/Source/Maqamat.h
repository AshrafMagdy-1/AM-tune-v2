#pragma once
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace arabtune {

enum CellState : uint8_t { CELL_OFF = 0, CELL_SCALE = 1, CELL_BYPASS = 2 };

struct MaqamPreset {
    const char* id;
    const char* ar;
    const char* en;
    int rootIndex;
    bool halfFlat;
    std::vector<int> intervals;
};

inline const std::vector<MaqamPreset>& getBuiltinMaqamat() {
    static const std::vector<MaqamPreset> presets = {
        { "sikah",        "سيكاه",       "Sikah",            4,  true,  {0, 3, 7, 11, 14, 17, 21} },
        { "rast",         "راست",        "Rast",             0,  false, {0, 4, 7, 10, 14, 18, 21} },
        { "bayati",       "بياتي",       "Bayati",           2,  false, {0, 3, 6, 10, 14, 16, 20} },
        { "saba",         "صبا",         "Saba",             2,  false, {0, 3, 6, 8, 14, 16, 20, 22} },
        { "huzam",        "هُزام",       "Huzam",            4,  true,  {0, 3, 7, 9, 15, 17, 21} },
        { "hijaz",        "حجاز",        "Hijaz",            2,  false, {0, 2, 8, 10, 14, 17, 20} },
        { "nahawand",     "نهاوند",      "Nahawand",         0,  false, {0, 4, 6, 10, 14, 16, 22} },
        { "kurd",         "كرد",         "Kurd",             2,  false, {0, 2, 6, 10, 14, 16, 20} },
        { "ajam",         "عجم",         "Ajam",             10, false, {0, 4, 8, 10, 14, 18, 22} },
        { "iraq",         "عراق",        "Iraq",             11, true,  {0, 3, 7, 10, 13, 17, 21} },
        { "ajamUshairan", "عجم عشيران",  "Ajam Ushairan",    10, false, {0, 4, 8, 10, 14, 18, 22} },
        { "hijazKar",     "حجاز كار",    "Hijaz Kar",        0,  false, {0, 2, 8, 10, 14, 16, 22} },
        { "nawaAthar",    "نوا أثر",     "Nawa Athar",       0,  false, {0, 4, 6, 12, 14, 16, 22} },
        { "atharKurd",    "أثر كرد",     "Athar Kurd",       0,  false, {0, 2, 6, 12, 14, 16, 22} },
        { "bastanikar",   "بسته نكار",   "Bastanikar",       11, true,  {0, 3, 7, 10, 13, 15, 21, 23} },
        { "jiharkah",     "جهاركاه",     "Jiharkah",         5,  false, {0, 4, 8, 10, 14, 18, 21} },
        { "shuri",        "شوري",        "Bayati Shuri",     2,  false, {0, 3, 6, 10, 12, 18, 20} },
        { "muhayyar",     "محير",        "Muhayyar",         2,  false, {0, 3, 6, 10, 14, 17, 20} },
        { "chromatic12",  "كروماتيك 12", "Chromatic 12-TET", 0,  false, {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22} },
        { "chromatic24",  "كروماتيك 24", "Chromatic 24-TET", 0,  false, {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23} }
    };
    return presets;
}

struct SnapResult {
    double deltaCents = 0.0;
    int nearestCell = -1;
    bool isBypassed = true;
};

inline double freqToCents(double freqHz, double tuningHz = 440.0) {
    if (freqHz <= 0.0 || tuningHz <= 0.0) return 0.0;
    return 6900.0 + 1200.0 * std::log2(freqHz / tuningHz);
}

inline SnapResult findNearestScaleTarget(
    double inputCents,
    int rootIndex,
    bool halfFlat,
    const std::array<uint8_t, 24>& cellStates,
    const std::array<int8_t, 24>& centOffsets)
{
    const double effRoot = rootIndex * 100.0 - (halfFlat ? 50.0 : 0.0);
    double modCents = std::fmod(inputCents - effRoot, 1200.0);
    if (modCents < 0.0) modCents += 1200.0;

    int bestIdx = -1;
    double bestAbs = std::numeric_limits<double>::infinity();
    double bestDelta = 0.0;

    for (int i = 0; i < 24; ++i) {
        if (cellStates[i] == CELL_OFF) continue;
        const double cellCents = 50.0 * i + centOffsets[i];
        double d = std::fmod(cellCents - modCents + 600.0, 1200.0);
        if (d < 0.0) d += 1200.0;
        d -= 600.0;
        if (std::abs(d) < bestAbs) {
            bestAbs = std::abs(d);
            bestIdx = i;
            bestDelta = d;
        }
    }

    if (bestIdx < 0 || cellStates[bestIdx] == CELL_BYPASS) {
        return { 0.0, bestIdx, true };
    }
    return { bestDelta, bestIdx, false };
}

} // namespace arabtune
