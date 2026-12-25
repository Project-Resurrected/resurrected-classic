// The four parts of a unique monster's behaviour: minion class, Extra Fast, Teleporting, Magic Resistant.
#include "caster_minions.cpp"
#include "extra_fast.cpp"
#include "magic_resistant.cpp"
#include "teleport_elite.cpp"

#include <cstring>
#include <map>

int main() {
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };

    // Runs the patch's cmp / jne / mov chain: what a leader's class becomes
    const auto minionOf = [](int32_t leader) {
        const uint8_t* const code = caster_minions::Sites[0].bytes;
        int32_t value = leader;
        for (int i = 0; i < 30; i += 15) {
            int32_t from = 0, to = 0;
            std::memcpy(&from, code + i + 3, 4);
            std::memcpy(&to, code + i + 11, 4);
            value = value == from ? to : value;
        }
        return value;
    };
    check(minionOf(229) == 3 && minionOf(365) == 6, "Radament's and Griswold's minions");
    check(minionOf(58) == 58 && minionOf(312) == 312, "a shaman and Lord De Seis lead their own kind");
    check(caster_minions::Sites[0].bytes[30] == 0xeb && caster_minions::Sites[0].bytes[31] + 32 == 0x51, "on to the count");

    using extra_fast::SpeedBonus;
    check(SpeedBonus(0) == 0 && SpeedBonus(4) == 60 && SpeedBonus(10) == 60, "capped at 60");
    check(SpeedBonus(11) == 58 && SpeedBonus(12) == 42 && SpeedBonus(15) == 8 && SpeedBonus(16) == 0, "under the cap");
    check(SpeedBonus(17) == 10, "negative counts as 10");

    using namespace teleport_elite;
    check(Sites[0].bytes[3] == 5, "melee distance");
    check(Sites[1].bytes[18] == 0xeb && Sites[1].bytes[19] + Sites[1].size == RollSize, "on to the spot search");
    uint32_t seed[2] = {1, 666};
    check(HealAmount(30, 6000, seed) == 0 && seed[0] == 1, "30% life: no heal and no roll");
    int heals = 0;
    for (int i = 0; i < 10000; ++i) {
        const int32_t amount = HealAmount(29, 6000, seed);
        check(amount == 0 || amount == 1000, "a sixth of full life");
        heals += amount != 0;
    }
    check(heals > 2800 && heals < 3200, "30 in 100");

    std::map<int32_t, int32_t> stats;
    const auto after = [&stats](int32_t modifier) {
        stats = {{31, 100}, {36, 10}, {37, 10}, {39, 50}, {41, 0}, {43, -50}, {45, 100}};
        magic_resistant::Apply(modifier, [&](int32_t stat) { return stats[stat]; }, [&](int32_t stat, int32_t v) { stats[stat] = v; });
    };
    after(8);
    check(stats[39] == 75 && stats[41] == 75 && stats[43] == 75 && stats[45] == 100, "Magic Resistant sets three to 75");
    after(9);
    check(stats[39] == 75 && stats[41] == 0 && stats[43] == -50, "Fire Enchanted");
    after(17);
    check(stats[39] == 50 && stats[41] == 75 && stats[43] == -50, "Lightning Enchanted");
    after(18);
    check(stats[39] == 50 && stats[41] == 0 && stats[43] == 75, "Cold Enchanted");
    after(23);
    check(stats[45] == 75, "poison");
    after(25);
    check(stats[37] == 30, "Mana Burn");
    after(27);
    check(stats[39] == 70 && stats[41] == 20 && stats[43] == -30, "Spectral Hit");
    after(28);
    check(stats[36] == 60 && stats[31] == 200, "Stone Skin");
    using magic_resistant::InActOne;
    static_assert(InActOne(1) && InActOne(39) && !InActOne(40) && !InActOne(108));
    return failed;
}
