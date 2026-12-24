// The 1.06b combat formulas and the open wounds patch encoding.
#include "attack_rating.cpp"
#include "cold_mastery.cpp"
#include "crushing_blow.cpp"
#include "open_wounds.cpp"

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}
}  // namespace

int main() {
    // Level 1 characters without gear: dexterity 25, 25, 25, 20, 20
    Check(attack_rating::Rating(0, 25, 0) == 72, "Amazon 72");
    Check(attack_rating::Rating(0, 25, 1) == 57, "Sorceress 72 x 80%");
    Check(attack_rating::Rating(0, 25, 2) == 64, "Necromancer 72 x 90%");
    Check(attack_rating::Rating(0, 20, 3) == 57, "Paladin 52 x 110%");
    Check(attack_rating::Rating(0, 20, 4) == 62, "Barbarian 52 x 120%");
    Check(attack_rating::Rating(500, 100, 4) == 1046, "gear takes the class factor too");

    Check(cold_mastery::Apply(50, 23) == 39, "level 1: 50 -> 39");
    Check(cold_mastery::Apply(50, 85) == 8, "level 20: 50 -> 8");
    Check(cold_mastery::Apply(100, 23) == 77, "100 is not immune to it");
    Check(cold_mastery::Apply(0, 85) == 0 && cold_mastery::Apply(-30, 85) == -30, "0 and below stay");
    Check(cold_mastery::Apply(75, 0) == 75, "no Cold Mastery");

    Check(crushing_blow::Applies(0, 1, false), "a player's melee hit on a monster");
    Check(!crushing_blow::Applies(0, 1, true), "not a missile");
    Check(!crushing_blow::Applies(0, 0, false) && !crushing_blow::Applies(1, 1, false), "not players, not by monsters");
    Check(crushing_blow::LifeLeft(1001 * 256) == 1001 * 128, "half of the life is left");

    Check(elite::BossClass(156) && elite::BossClass(243) && elite::BossClass(288) && elite::BossClass(402), "bosses");
    Check(!elite::BossClass(250) && !elite::BossClass(289) && !elite::BossClass(0), "the Summoner is not in 1.06b's list");

    Check(open_wounds::Frames(1) == 102 && open_wounds::Frames(30) == 160, "100 + 2 x level frames");
    uint8_t code[open_wounds::PatchSize];
    open_wounds::BuildPatch(code);
    const auto target = [&code](size_t at) {
        int32_t displacement = 0;
        std::memcpy(&displacement, code + at, sizeof(displacement));
        return open_wounds::CurveRva + at + 4 + displacement;
    };
    Check(target(13) == open_wounds::SlotRva, "the call reads the slot");
    Check(target(23) == open_wounds::LeaveRva, "no wound leaves");
    Check(target(40) == open_wounds::BlockRva, "the timed stat's fields");
    Check(target(59) == open_wounds::ResumeRva, "the jump back");
    int32_t amount = 0;
    std::memcpy(&amount, code + 54, sizeof(amount));
    Check(code[53] == 0xbb && amount == -20, "20 regeneration less");
    return g_failed;
}
