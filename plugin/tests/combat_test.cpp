// The 1.06b combat formulas and the block branch patch.
#include "attack_rating.cpp"
#include "block_lock.cpp"
#include "cold_mastery.cpp"
#include "conviction.cpp"
#include "dual_wield.cpp"
#include "melee_hit.cpp"

#include <initializer_list>
#include <vector>

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

// Runs the machine code of the dual wield patches on a swing with a rate of 50: the choice by skill at 0x35129c, then the end of
// D2R's block at 0x3513cb. `choice` is the code to run for the first, so that D2R's own can be compared.
auto SwingRate(const uint8_t* choice, uint8_t weapsel, int32_t unitType, bool firstWeapon, bool otherWeapon) -> int32_t {
    std::vector<uint8_t> code;
    const auto add = [&code](std::initializer_list<uint8_t> bytes) { code.insert(code.end(), bytes); };
    add({0x53, 0x55, 0x56, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57});         // push rbx, rbp, rsi, r13, r14, r15
    add({0x48, 0x83, 0xec, 0x28, 0x48, 0x89, 0xe5});                     // sub rsp,0x28 / mov rbp,rsp
    add({0x48, 0x89, 0xcb, 0x48, 0x89, 0xd6, 0x45, 0x89, 0xc5});         // rbx skill, rsi unit, r13b first weapon
    add({0x44, 0x88, 0x4d, 0x18, 0x45, 0x31, 0xf6});                     // [rbp+0x18] other weapon, r14d 0
    add({0x41, 0xbf, 50, 0, 0, 0});                                      // mov r15d,50
    const auto& [skip, end] = dual_wield::Patches;
    code.insert(code.end(), choice, choice + skip.size);
    const size_t afterChoice = code.size();
    add({0xeb, static_cast<uint8_t>(0x1f + (0x35140d - 0x3513cb) - 2)});  // 0x3512a5 jumps past the block
    code.resize(afterChoice + 0x1f, 0xcc);
    code.insert(code.end(), end.bytes, end.bytes + end.size);
    code.resize(afterChoice + 0x1f + (0x35140d - 0x3513cb), 0xcc);
    add({0x44, 0x89, 0xf8, 0x48, 0x83, 0xc4, 0x28});                     // mov eax,r15d / add rsp,0x28
    add({0x41, 0x5f, 0x41, 0x5e, 0x41, 0x5d, 0x5e, 0x5d, 0x5b, 0xc3});  // pop all / ret

    void* memory = VirtualAlloc(nullptr, code.size(), MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (memory == nullptr) {
        return -1;
    }
    std::memcpy(memory, code.data(), code.size());
    uint8_t skill[0x210] = {};
    skill[0x208] = weapsel;
    using Fn = int32_t (*)(const uint8_t*, const int32_t*, int32_t, int32_t);
    const int32_t rate = reinterpret_cast<Fn>(memory)(skill, &unitType, firstWeapon, otherWeapon);
    VirtualFree(memory, 0, MEM_RELEASE);
    return rate;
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

    const byte_patch::Patch& choice = dual_wield::Patches[0];
    for (uint8_t weapsel = 0; weapsel <= 4; ++weapsel) {  // 0 Attack, Bash, Berserk; 2 Whirlwind; 3 Double Swing
        Check(SwingRate(choice.bytes, weapsel, 0, true, true) == 60, "two weapons: + 10 with every skill");
        Check(SwingRate(choice.bytes, weapsel, 0, true, false) == 50, "one weapon, a shield or a two-hander: no change");
        Check(SwingRate(choice.bytes, weapsel, 0, false, true) == 50 && SwingRate(choice.bytes, weapsel, 0, false, false) == 50,
              "no first weapon: no change");
        Check(SwingRate(choice.bytes, weapsel, 1, true, true) == 50, "a monster: no change");
    }
    Check(SwingRate(choice.expected, 0, 0, true, true) == 50 && SwingRate(choice.expected, 3, 0, true, true) == 60,
          "D2R's own choice leaves Attack out");

    Check(!melee_hit::Crushes(143) && melee_hit::Crushes(0) && melee_hit::Crushes(132), "Leap Attack cannot crush");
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
