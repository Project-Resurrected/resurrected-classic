// The 1.06b rules of enchanted.cpp and hit_recovery.cpp.
#include "enchanted.cpp"
#include "hit_recovery.cpp"

#include <map>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

using Stats = std::map<int32_t, int32_t>;
auto Enchanted(const uint8_t (&modifiers)[9], Stats stats, uint32_t rolled = 0) -> Stats {
    enchanted::Enchant(modifiers, [&](int32_t stat) { return stats[stat]; }, [&](int32_t stat, int32_t value) { stats[stat] = value; },
                       [&](uint32_t below) { return below == 5 ? rolled : 99; });
    return stats;
}
}  // namespace

int main() {
    const Stats plain = {{19, 100}, {21, 10}, {22, 20}};
    Stats fire = Enchanted({9}, plain);
    Check(fire[48] == 10 && fire[49] == 20 && fire[19] == 200, "fire: its own damage once, twice the attack rating");
    Check(fire[21] == 10 && fire[22] == 20, "the physical damage stays");
    Stats cold = Enchanted({9, 18}, plain);
    Check(cold[49] == 20 && cold[54] == 10 && cold[55] == 20 && cold[56] == 40 && cold[19] == 400, "two elements: rating x4, chill 40 frames");
    Check(Enchanted({5, 17}, plain)[51] == 40 && Enchanted({17, 5}, plain)[51] == 20, "strong counts only when it comes first");
    Check(Enchanted({25}, plain)[63] == 80, "mana burn: four times");
    Check(Enchanted({17}, {{19, 100}, {50, 3}, {51, 4}, {21, 1}, {22, 2}})[51] == 6, "added to lightning it already has");
    Stats both = Enchanted({9, 27}, plain, 0);
    Check(both[48] == 20 && both[49] == 40 && both[19] == 400, "spectral adds to the fire that is there");
    Stats poison = Enchanted({27}, {{19, 100}, {21, 40}, {22, 80}, {59, 10}}, 4);
    Check(poison[57] == 2 && poison[58] == 5 && poison[59] == 50 && poison[19] == 200, "spectral poison: a sixteenth, 40 frames more");
    Check(Enchanted({27}, plain, 2)[53] == 20 && Enchanted({27}, plain, 3)[56] == 40, "spectral magic and cold");
    Check(Enchanted({9}, {{19, 100}})[19] == 100, "a mode without damage changes nothing");
    Check(Enchanted({6, 7, 8}, plain) == plain, "other modifiers");

    using namespace hit_recovery;
    Check(!HardEnough(1000, 12000) && HardEnough(1001, 12000), "above a twelfth, not at it");
    Check(!ModeAllows(0xc, 4, 0) && !ModeAllows(0xd, 0, 0) && ModeAllows(0xd, 4, 0), "kick; an Amazon's first skill mode");
    Check(!ModeAllows(0x12, 4, 0) && ModeAllows(0x12, 1, 41) && ModeAllows(7, 0, 0), "sequences but Inferno; attacks");
    return g_failed == 0 ? 0 : 1;
}
