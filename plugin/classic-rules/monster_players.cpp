// monplayers: each living player after the first adds 100% to a new monster's life and two thirds to its experience.
//
// 1.06b D2Game 0x6fcd3280: life = life * n, experience = experience + (n - 1) * experience / 3 * 2. n is every living
// player in the game (0x6fce9920), and the init asks nothing about the monster, so summoned allies get the life too.
// A mercenary does not: 0x6fcd3d4e sets its life afterwards. Valkyries, golems and skeletons keep it: their skills add to
// the life they have (0x6fd39ab3, 0x6fd41ba4, 0x6fd424d3), as in D2R (0x55ef80). A revived monster keeps it too: Revive
// starts from the corpse's own maximum life (0x6fd421a9).
// D2R 0x542f40 reads whole percents for 1 to 8 players from two tables (50 for each player in both), and counts one player
// for a monster whose monstats Align is not 0. Its Revive 0x55e7e0 rolls a new life for one player.
#include "byte_patch.h"

namespace monster_players {

constexpr int LifePercent(int players) noexcept { return 100 * (players - 1); }
constexpr int ExpPercent(int players) noexcept { return (200 * (players - 1) + 1) / 3; }  // to the nearest percent
constexpr int StockPercent(int players) noexcept { return 50 * (players - 1); }

// The table slots of `count` player counts from `first` on, one int32 each, at most four in a patch.
constexpr auto Slots(uint64_t table, const char* what, int first, int count, int (*percent)(int)) -> byte_patch::Patch {
    byte_patch::Patch patch {table + 4 * static_cast<uint64_t>(first), what, 4 * static_cast<uint32_t>(count), {}, {}};
    for (int i = 0; i < count; ++i) {
        for (int b = 0; b < 4; ++b) {
            patch.expected[4 * i + b] = static_cast<uint8_t>(StockPercent(first + i) >> (8 * b));
            patch.bytes[4 * i + b] = static_cast<uint8_t>(percent(first + i) >> (8 * b));
        }
    }
    return patch;
}

constexpr byte_patch::Patch Patches[] = {
    Slots(0x1d3d4a8, "life, 2 to 5 players", 2, 4, LifePercent),
    Slots(0x1d3d4a8, "life, 6 to 8 players", 6, 3, LifePercent),
    Slots(0x1d3d4d0, "experience, 2 to 5 players", 2, 4, ExpPercent),
    Slots(0x1d3d4d0, "experience, 6 to 8 players", 6, 3, ExpPercent),
    // cmp byte [rax+87h],0 (Align) / mov [rsp+60h],rsi / jne to "one player" -> nop nop
    {0x543018, "allies", 14, {0x80, 0xb8, 0x87, 0x00, 0x00, 0x00, 0x00, 0x48, 0x89, 0x74, 0x24, 0x60, 0x75, 0x72},
     {0x80, 0xb8, 0x87, 0x00, 0x00, 0x00, 0x00, 0x48, 0x89, 0x74, 0x24, 0x60, 0x90, 0x90}},
    // Revive: the start of the new life roll -> xor r8d,r8d / lea edx,[r8+7] / call 0x2f48c0 (base stat, the monster is in
    // rcx) / mov ebx,eax / jmp 0x55e9f8, which sets the current life from ebx. The maximum stays as it was.
    {0x55e9c6, "revive", 16,
     {0x2b, 0x5c, 0x24, 0x50, 0xe8, 0x11, 0xb8, 0xde, 0xff, 0x48, 0x8b, 0xc8, 0x8d, 0x53, 0x01, 0xe8},
     {0x45, 0x33, 0xc0, 0x41, 0x8d, 0x50, 0x07, 0xe8, 0xee, 0x5e, 0xd9, 0xff, 0x8b, 0xd8, 0xeb, 0x22}},
};

}  // namespace monster_players

void InstallMonsterPlayers(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (byte_patch::Apply(*context, monster_players::Patches, report, size)) {
        std::snprintf(report, size, "on: +100%% life and +67%% experience for each extra living player");
    }
}
