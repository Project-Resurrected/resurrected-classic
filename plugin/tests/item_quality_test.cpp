// Drop quality as the hook plus D2R's format 0 roll give it, 100,000 rolls a row, against 1.06b's odds worked out exactly.
#include "item_quality.cpp"

#include <cmath>
#include <iterator>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

struct Odds {  // 1.06b: unique, rare, set (no divisor), magic, superior, normal
    int unique, rare, set, magic, magicDiv, superior, superiorDiv, normal, normalDiv;
};
constexpr Odds Normal {1000, 200, 125, 30, 16, 12, 16, 4, 8}, Uber {600, 120, 100, 3, 100, 4, 16, 1, 8};

// 1.06b's two rolls as probabilities, by quality 1 to 7. Low quality is what is left.
void Exact(const Odds& o, int level, int magicFind, double (&p)[8]) {
    const int base[] = {o.unique - level, o.rare - level, o.set - level, o.magic - level / o.magicDiv,
                        o.superior - level / o.superiorDiv, o.normal - level / o.normalDiv};
    constexpr int quality[] = {7, 6, 5, 4, 3, 2};
    double left = 1;
    for (double& x : p) {
        x = 0;
    }
    const auto step = [&](int q, int oneIn) {
        const double hit = left / (oneIn < 1 ? 1 : oneIn);
        p[q] += hit;
        left -= hit;
    };
    for (int i = 0; magicFind > 0 && i < 4; ++i) {
        step(quality[i], base[i] * 100 / magicFind);
    }
    for (int i = 0; i < 6; ++i) {
        step(quality[i], base[i]);
    }
    p[1] += left;
}

// The roll D2R 0x444200 makes for format 0: rand(ratio - level) == 0, in its order 7, 6, 5, 4, 3, 2.
int PlainRoll(const int32_t* r, int level, uint32_t* seed) {
    const int base[] = {r[0] - level, r[3] - level, r[6] - level, r[9] - level / r[10], r[12] - level / r[13], r[14] - level / r[15]};
    for (int i = 0; i < 6; ++i) {
        if (d2r::RandomBelow(seed, base[i] < 1 ? 1 : base[i]) == 0) {
            return 7 - i;
        }
    }
    return 1;
}
}  // namespace

int main() {
    using namespace item_quality;
    constexpr int Rolls = 100000;
    uint32_t seed[2] = {12345, 666};
    std::printf("level  mf  kind       unique        rare         set         magic     (%% simulated / 1.06b exact)\n");
    for (const bool uber : {false, true}) {
        const Odds& o = uber ? Uber : Normal;
        const int32_t row[16] = {o.unique, 6, 0, o.rare, 6, 0, o.set, 6, 0, o.magic, o.magicDiv, 0,
                                 o.superior, o.superiorDiv, o.normal, o.normalDiv};
        for (const int level : {1, 30, 60, 85}) {
            for (const int magicFind : {0, 100, 300}) {
                int count[8] = {};
                for (int i = 0; i < Rolls; ++i) {
                    const int first = MagicFindRoll(row, level, magicFind, seed);
                    ++count[first != 0 ? first : PlainRoll(row, level, seed)];
                }
                double p[8];
                Exact(o, level, magicFind, p);
                std::printf("%5d %3d  %-7s", level, magicFind, uber ? "except." : "normal");
                for (const int q : {7, 6, 5, 4}) {
                    std::printf("  %5.2f/%5.2f", 100.0 * count[q] / Rolls, 100 * p[q]);
                }
                std::printf("\n");
                for (int q = 1; q <= 7; ++q) {  // 5 standard deviations
                    Check(std::fabs(count[q] - Rolls * p[q]) <= 5 * std::sqrt(Rolls * p[q] * (1 - p[q])) + 1, "odds differ from 1.06b");
                }
            }
        }
    }

    int rare = 0;
    for (int i = 0; i < Rolls; ++i) {
        Check(EliteQuality(false, seed) == Magic, "an elite before Act 4 drops magic only");
        const int quality = EliteQuality(true, seed);
        Check(quality == Magic || quality == Rare, "an elite never rolls unique or set");
        rare += quality == Rare;
    }
    Check(std::abs(rare - Rolls / 8) < 600, "one elite item in eight is rare in Act 4");
    Check(UpgradePercent(0, true) == 0 && UpgradePercent(1, false) == 10 && UpgradePercent(2, false) == 20 &&
              UpgradePercent(1, true) == 20 && UpgradePercent(2, true) == 40, "exceptional odds 0/10/20, elites twice that");

    // Level limit: a Skeleton of level 27 and a Long Sword upgraded to a Rune Sword.
    enum { RuneSword, ShortSword, Gladius, AtLimit, HighAxe, Axe, Quest, NotSpawned, Lonely };
    constexpr ItemRow Items[] = {{30, 44, true}, {30, 1, true}, {30, 27, true}, {30, 29, true}, {28, 44, true},
                                 {28, 3, true},  {30, 1, false}, {30, 2, false}, {99, 60, true}};
    const auto rows = [&Items](int i, ItemRow& row) {
        const bool found = i >= 0 && i < static_cast<int>(std::size(Items));
        if (found) {
            row = Items[i];
        }
        return found;
    };
    int swords = 0;
    for (int i = 0; i < Rolls; ++i) {
        const int item = HeldToLevel(rows, RuneSword, 27, seed);
        Check(item == ShortSword || item == Gladius, "an item above the limit becomes one of its type up to the monster's level");
        swords += item == ShortSword;
    }
    Check(std::abs(swords - Rolls / 2) < 800, "all of them equally likely");
    Check(HeldToLevel(rows, AtLimit, 27, seed) == AtLimit && HeldToLevel(rows, AtLimit, 26, seed) == ShortSword,
          "2 levels above the monster stays, 3 does not");
    Check(HeldToLevel(rows, HighAxe, 27, seed) == Axe, "another type has its own list");
    Check(HeldToLevel(rows, Lonely, 27, seed) == Nothing, "without a lower item of the type nothing drops");

    // A Nightmare Sand Leaper, level 39, and an upgraded Great Sword: 1.06b chooses from its 14 normal swords.
    struct Base { const char (&code)[4]; const char (&normal)[4]; int level; };
    constexpr Base Swords[] = {
        {"ssd", "ssd", 1},  {"scm", "scm", 5},  {"sbr", "sbr", 8},  {"flc", "flc", 11}, {"crs", "crs", 11}, {"bsd", "bsd", 15}, {"lsd", "lsd", 20},
        {"wsd", "wsd", 27}, {"2hs", "2hs", 10}, {"clm", "clm", 17}, {"gis", "gis", 21}, {"bsw", "bsw", 24}, {"flb", "flb", 27}, {"gsd", "gsd", 33},
        {"9ss", "ssd", 30}, {"9sb", "sbr", 35}, {"9fc", "flc", 37}, {"9cr", "crs", 37}, {"92h", "2hs", 37}, {"9gd", "gsd", 54}};
    constexpr int NormalSwords = 14, GreatSword = static_cast<int>(std::size(Swords)) - 1;
    const auto swordRows = [&Swords](int i, ItemRow& row) {
        const bool found = i >= 0 && i < static_cast<int>(std::size(Swords));
        if (found) {
            row = {30, Swords[i].level, Offered(Code(Swords[i].code), Code(Swords[i].normal), true, false, 0)};
        }
        return found;
    };
    int swordCount[std::size(Swords)] = {};
    for (int i = 0; i < Rolls; ++i) {
        ++swordCount[HeldToLevel(swordRows, GreatSword, 39, seed)];
    }
    for (int i = 0; i < static_cast<int>(std::size(Swords)); ++i) {
        Check(i < NormalSwords ? std::abs(swordCount[i] - Rolls / NormalSwords) < 420 : swordCount[i] == 0,
              "each of the 14 normal swords equally often, never an exceptional one");
    }
    Check(!Offered(Code("bhm"), Code("bhm"), true, false, 0) && !Offered(Code("bsh"), Code("bsh"), true, false, 0) &&
              !Offered(Code("spk"), Code("spk"), true, false, 0), "bone helm, bone shield and spiked shield are never chosen");
    Check(Type(44) == Type(33) && Type(30) == 30, "javelins and spears are one type");

    // Diablo's class: the elite's item (it can bring another), a potion, the extra item. Twice, from the same address.
    BossExtra extra;
    const int diablo = 0, other = 0;
    for (int kill = 0; kill < 2; ++kill) {
        Check(!extra(&diablo, BossExtra::Diablo, true) && !extra(&diablo, BossExtra::Diablo, true), "the elite's item is not the extra one");
        Check(!extra(&diablo, BossExtra::Diablo, false), "nor is the potion");
        Check(!extra(&other, 5, true) && extra(&diablo, BossExtra::Diablo, true), "the item after the potion is");
    }
    Check(!extra(&other, BossExtra::BloodRaven, true) && !extra(&other, BossExtra::BloodRaven, false) &&
              extra(&other, BossExtra::BloodRaven, true), "Blood Raven's class has the same order");
    Check(!extra(&other, 5, false) && !extra(&other, 5, true), "other monsters have none");
    return g_failed;
}
