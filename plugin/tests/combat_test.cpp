// The 1.06b combat formulas and the block branch patch.
#include "attack_rating.cpp"
#include "block_lock.cpp"
#include "cold_mastery.cpp"
#include "conviction.cpp"
#include "melee_hit.cpp"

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
    Check(cold_mastery::Apply(-120, 85) == -120, "also below D2R's old floor of -100 (part monresist)");
    Check(cold_mastery::Apply(75, 0) == 75, "no Cold Mastery");

    // Conviction alone, level 1 (26%) and 20 (57%), then with Lower Resist's flat 70. Each pulse reads the resistance
    // without the aura, so the order of the two only matters until the next pulse.
    const auto withAura = [](int32_t resist, int32_t percent) { return resist + conviction::Change(resist, percent); };
    Check(withAura(50, 26) == 37 && withAura(50, 57) == 22, "50 -> 37, 22");
    Check(withAura(100, 57) == 43 && withAura(0, 57) == 0, "100 is not spared, 0 stays");
    for (int32_t resist = 0; resist <= 200; ++resist) {
        Check(withAura(resist, 65) >= 0, "never below 0 alone");
    }
    Check(withAura(50 - 70, 57) == -9, "Lower Resist first: -20 -> -9");
    Check(withAura(50, 57) - 70 == -48, "Conviction first, until its next pulse: 22 -> -48");
    Check(withAura(100 - 70, 57) == 13, "Lower Resist first: 30 -> 13");

    Check(melee_hit::Raises(0, 0x01) && melee_hit::Raises(0, 0x05), "a melee hit that landed");
    Check(!melee_hit::Raises(1, 0x01) && !melee_hit::Raises(0, 0x10) && !melee_hit::Raises(0, 0x21), "missile, block, no events");
    Check(melee_hit::LifeLeft(1001 * 256) == 1001 * 128, "half of the life is left");
    Check(melee_hit::WoundFrames(1) == 102 && melee_hit::WoundFrames(30) == 160, "100 + 2 x level frames");

    Check(elite::BossClass(156) && elite::BossClass(243) && elite::BossClass(288) && elite::BossClass(402), "bosses");
    Check(!elite::BossClass(250) && !elite::BossClass(289) && !elite::BossClass(0), "the Summoner is not in 1.06b's list");

    Check(!block_lock::HardEnough(0, 60 * 256), "a blocked melee hit carries no damage");
    Check(!block_lock::HardEnough(5 * 256, 60 * 256) && block_lock::HardEnough(5 * 256 + 1, 60 * 256), "over a twelfth of 60");
    Check(block_lock::ModeAllows(7, 3, 0) && block_lock::ModeAllows(10, 1, 36), "may cut an attack or a cast short");
    Check(!block_lock::ModeAllows(0xc, 3, 0) && !block_lock::ModeAllows(0x12, 4, 151), "not a kick or a sequence");
    Check(block_lock::ModeAllows(0x12, 1, 41), "but Inferno");
    Check(!block_lock::ModeAllows(0xd, 0, 0) && block_lock::ModeAllows(0xd, 4, 0), "not an Amazon's skill 1");
    const byte_patch::Patch patch = block_lock::BuildPatch(&g_failed);
    const auto target = [&patch](size_t at) {
        int32_t displacement = 0;
        std::memcpy(&displacement, patch.bytes + at, sizeof(displacement));
        return patch.rva + at + 4 + displacement;
    };
    const void* called = nullptr;
    std::memcpy(&called, patch.bytes + 8, sizeof(called));
    Check(called == &g_failed && target(22) == block_lock::LeaveRva && target(27) == block_lock::StartRva, "the call and both exits");
    return g_failed;
}
