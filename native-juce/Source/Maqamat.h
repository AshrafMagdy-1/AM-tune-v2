#pragma once
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace arabtune {

enum CellState : uint8_t { CELL_OFF = 0, CELL_SCALE = 1, CELL_BYPASS = 2 };

struct MaqamPreset {
    const char* id;
    const char* family;
    const char* ar;
    const char* en;
    int rootIndex;
    bool halfFlat;
    std::vector<int> intervals;
};

inline const std::vector<MaqamPreset>& getBuiltinMaqamat() {
    static const std::vector<MaqamPreset> presets = {
        // Sikah family
        { "sikah",        "Sikah",      "سيكاه",         "Sikah (Main)",       4,  true,  {0, 3, 7, 11, 14, 17, 21} },
        { "huzam",        "Sikah",      "هُزام",         "Huzam",              4,  true,  {0, 3, 7, 9, 15, 17, 21} },
        { "iraq",         "Sikah",      "عراق",          "Iraq",               11, true,  {0, 3, 7, 10, 13, 17, 21} },
        { "bastanikar",   "Sikah",      "بسته نكار",     "Bastanikar",         11, true,  {0, 3, 7, 10, 13, 15, 21, 23} },
        { "rahatArwah",   "Sikah",      "راحة الأرواح",  "Rahat al-Arwah",     11, true,  {0, 3, 7, 9, 15, 17, 21} },
        { "mustaar",      "Sikah",      "مستعار",        "Musta'ar",           4,  true,  {0, 5, 7, 11, 14, 17, 21} },

        // Rast family
        { "rast",         "Rast",       "راست",          "Rast (Main)",        0,  false, {0, 4, 7, 10, 14, 18, 21} },
        { "suznak",       "Rast",       "سوزناك",        "Suznak",             0,  false, {0, 4, 7, 10, 14, 16, 22} },
        { "nairuz",       "Rast",       "نيروز",         "Nairuz",             0,  false, {0, 4, 7, 10, 14, 17, 20} },
        { "kirdan",       "Rast",       "كردان",         "Kirdan",             0,  false, {0, 4, 7, 10, 14, 18, 22} },
        { "mahur",        "Rast",       "ماهور",         "Mahur",              0,  false, {0, 4, 7, 10, 14, 18, 22} },
        { "yakah",        "Rast",       "يكاه",          "Yakah",              7,  false, {0, 4, 7, 10, 14, 17, 21} },

        // Bayati family
        { "bayati",       "Bayati",     "بياتي",         "Bayati (Main)",      2,  false, {0, 3, 6, 10, 14, 16, 20} },
        { "shuri",        "Bayati",     "بياتي شوري",    "Bayati Shuri",       2,  false, {0, 3, 6, 10, 12, 18, 20} },
        { "hussaini",     "Bayati",     "حسيني",         "Hussaini",           2,  false, {0, 3, 6, 10, 14, 17, 20} },
        { "muhayyar",     "Bayati",     "محير",          "Muhayyar",           2,  false, {0, 3, 6, 10, 14, 17, 20} },
        { "ushshaq",      "Bayati",     "عشاق",          "Ushshaq",            2,  false, {0, 3, 6, 10, 14, 16, 20} },

        // Saba family
        { "saba",         "Saba",       "صبا",           "Saba (Main)",        2,  false, {0, 3, 6, 8, 14, 16, 20, 22} },
        { "sabaZamzam",   "Saba",       "صبا زمزم",      "Saba Zamzam",        2,  false, {0, 2, 6, 8, 14, 16, 20, 22} },

        // Hijaz family
        { "hijaz",        "Hijaz",      "حجاز",          "Hijaz (Main)",       2,  false, {0, 2, 8, 10, 14, 17, 20} },
        { "hijazKar",     "Hijaz",      "حجاز كار",      "Hijaz Kar",          0,  false, {0, 2, 8, 10, 14, 16, 22} },
        { "shaddAraban",  "Hijaz",      "شد عربان",      "Shadd Araban",       7,  false, {0, 2, 8, 10, 14, 16, 22} },
        { "suzidil",      "Hijaz",      "سوزدل",         "Suzidil",            9,  false, {0, 2, 8, 10, 14, 16, 22} },
        { "zanjiran",     "Hijaz",      "زنجيران",       "Zanjiran",           0,  false, {0, 2, 8, 10, 14, 18, 20} },

        // Nahawand family
        { "nahawand",     "Nahawand",   "نهاوند",        "Nahawand (Main)",    0,  false, {0, 4, 6, 10, 14, 16, 22} },
        { "farahfaza",    "Nahawand",   "فرحفزا",        "Farahfaza",          7,  false, {0, 4, 6, 10, 14, 16, 20} },
        { "sunbula",      "Nahawand",   "سنبلة",         "Sunbula",            0,  false, {0, 4, 6, 10, 12, 16, 22} },
        { "ushshaqMasri", "Nahawand",   "عشاق مصري",     "Ushshaq Masri",      2,  false, {0, 4, 6, 10, 14, 17, 20} },

        // Kurd family
        { "kurd",         "Kurd",       "كرد",           "Kurd (Main)",        2,  false, {0, 2, 6, 10, 14, 16, 20} },
        { "atharKurd",    "Kurd",       "أثر كرد",       "Athar Kurd",         0,  false, {0, 2, 6, 12, 14, 16, 22} },
        { "lami",         "Kurd",       "لامي",          "Lami",               2,  false, {0, 2, 6, 10, 12, 16, 20} },
        { "hijazKarKurd", "Kurd",       "حجاز كار كرد",  "Hijaz Kar Kurd",     0,  false, {0, 2, 6, 10, 14, 16, 20} },

        // Ajam family
        { "ajam",         "Ajam",       "عجم",           "Ajam (Main)",        10, false, {0, 4, 8, 10, 14, 18, 22} },
        { "ajamUshairan", "Ajam",       "عجم عشيران",    "Ajam Ushairan",      10, false, {0, 4, 8, 10, 14, 18, 22} },
        { "jiharkah",     "Ajam",       "جهاركاه",       "Jiharkah",           5,  false, {0, 4, 8, 10, 14, 18, 21} },
        { "shawqAfza",    "Ajam",       "شوق أفزا",      "Shawq Afza",         0,  false, {0, 4, 8, 10, 14, 16, 22} },

        // Nawa Athar family
        { "nawaAthar",    "Nawa Athar", "نوا أثر",       "Nawa Athar (Main)",  0,  false, {0, 4, 6, 12, 14, 16, 22} },
        { "nikriz",       "Nawa Athar", "نكريز",         "Nikriz",             0,  false, {0, 4, 6, 12, 14, 18, 20} },
        { "hisar",        "Nawa Athar", "حصار",          "Hisar",              2,  false, {0, 4, 6, 12, 14, 16, 22} },

        // Chromatic
        { "chromatic12",  "Chromatic",  "كروماتيك 12",   "Chromatic 12-TET",   0,  false, {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22} },
        { "chromatic24",  "Chromatic",  "كروماتيك 24",   "Chromatic 24-TET",   0,  false, {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23} }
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
