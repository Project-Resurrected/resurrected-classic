// itemquality: the quality of a drop, and the exceptional upgrade.
//
// 1.06b picks the item, may swap it for its exceptional version (D2Game 0x6fcc9f70: 10% in Nightmare, 20% in Hell, twice
// that from an elite), then rolls the quality twice:
//   1. for a monster's drop and a killer with magic find: unique, rare, set, magic at one in base * 100 / magic find
//      (0x6fccaa60), so magic find adds in full;
//   2. if that misses, the plain roll when the item is made: one in base (0x6fccb7d0).
// base is ratio - level for unique, rare and set, and ratio - level / divisor below them. Only the killer's own magic find
// counts. An elite's item is magic, or rare one time in eight in Act 4, never unique or set (0x6fcd5d20).
// D2R 0x4421b0 has one roll with diminished magic find. The hook makes roll 1 and answers 0, "not decided": 0x444200 then
// makes roll 2. That is 1.06b's own code for items of format 0, which the patches open for Classic (see item_rolls.cpp).
#include "byte_patch.h"

#include "d2r.h"

namespace item_quality {

constexpr int Magic = 4, Set = 5, Rare = 6, Unique = 7;

constexpr byte_patch::Patch Patches[] = {
    // cmp ax,1 -> 100: the itemratio rows of version 0
    {0x444294, "ratio rows", 4, {0x66, 0x83, 0xf8, 0x01}, {0x66, 0x83, 0xf8, 0x64}},
    // cmp ax,bp (1) -> cmp al,100: the level without the item's own level taken off, and the undivided roll
    {0x444333, "roll level", 3, {0x66, 0x3b, 0xc5}, {0x3c, 0x64, 0x90}},
    {0x444369, "plain roll", 3, {0x66, 0x3b, 0xc5}, {0x3c, 0x64, 0x90}},
};

// Roll 1. ratio: D2R's compiled itemratio row (unique +0, rare +3, set +6, magic +9 and its divisor +10, as int32).
inline int MagicFindRoll(const int32_t* ratio, int level, int magicFind, uint32_t* seed) noexcept {
    if (magicFind <= 0) {
        return 0;
    }
    const int magicDivisor = ratio[10] != 0 ? ratio[10] : 1;
    const struct { int quality, base; } steps[] = {{Unique, ratio[0] - level}, {Rare, ratio[3] - level},
                                                   {Set, ratio[6] - level}, {Magic, ratio[9] - level / magicDivisor}};
    for (const auto& step : steps) {
        const int oneIn = step.base * 100 / magicFind;
        if (d2r::RandomBelow(seed, oneIn < 1 ? 1 : oneIn) == 0) {
            return step.quality;
        }
    }
    return 0;
}

inline int EliteQuality(bool act4, uint32_t* seed) noexcept {
    return act4 && (d2r::Roll(seed) & 7) == 0 ? Rare : Magic;
}

constexpr int UpgradePercent(int difficulty, bool elite) noexcept {
    return difficulty * (elite ? 20 : 10);
}

}  // namespace item_quality

namespace {

using d2r::At;
using d2r::Engine;
using d2r::Game;
using d2r::Unit;

constexpr uint64_t DropQuality = 0x4421b0;  // (game, dropper, killer, level, item, uint16 mods[magic, rare, set, unique])
constexpr uint8_t DropQualityEntry[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x4c, 0x89, 0x44, 0x24, 0x18, 0x48, 0x89, 0x54, 0x24, 0x10};
constexpr uint64_t DropItem = 0x444680;  // (game, dropper, item, quality, set or unique row + 1, flags) -> the item
constexpr uint8_t DropItemEntry[] = {0x4c, 0x8b, 0xdc, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56, 0x48, 0x8d, 0x6c, 0x24, 0xa0};
constexpr uint64_t ItemRatio = 0x313f20;        // (dataFlag, item, difficulty, version) -> itemratio row
constexpr uint64_t ItemByCode = 0x314070;       // (dataFlag, code, int32* item) -> items record or null
constexpr uint64_t UnitStatTotal = 0x2f5c60;    // (unit, stat, layer)
constexpr uint64_t MonsterHasType = 0x38e870;   // (monster, mask) -> bool
constexpr uint16_t SuperUniqueOrUnique = 0x2 | 0x8;
constexpr uint32_t MonBoss = 0x40;              // bit of d2r::rva::MonFlags
constexpr int MagicFindStat = 80, FirstLevelOfAct4 = 103, Classic = 1, AlwaysMagic = 1024;

using DropQualityFn = int64_t (*)(Game*, Unit*, Unit*, int32_t, int32_t, const uint16_t*) noexcept;
using DropItemFn = Unit* (*)(Game*, Unit*, int32_t, int32_t, int32_t, uint32_t) noexcept;
DropQualityFn g_dropQuality = nullptr;
DropItemFn g_dropItem = nullptr;

// The swap decided with the quality, for the drop call that follows it.
thread_local struct { Unit* dropper; int32_t item, upgraded; } t_upgrade {};

bool IsElite(uint32_t dataFlag, Unit* monster) noexcept {
    const auto* record = Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(d2r::rva::MonStatsRecord)(
        dataFlag, At<int32_t>(monster, 4));
    return (record != nullptr && (At<uint32_t>(record, d2r::rva::MonFlags) & MonBoss) != 0) ||
           Engine<bool (*)(Unit*, uint16_t) noexcept>(MonsterHasType)(monster, SuperUniqueOrUnique);
}

bool InAct4(Unit* unit) noexcept {
    void* room = Engine<void* (*)(Unit*) noexcept>(d2r::rva::UnitRoom)(unit);
    return room != nullptr && Engine<int32_t (*)(void*) noexcept>(d2r::rva::RoomLevelId)(room) >= FirstLevelOfAct4;
}

// The exceptional version of a normal item, or the item itself.
int32_t Exceptional(uint32_t dataFlag, int32_t item) noexcept {
    const auto* record = Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(d2r::rva::ItemRecord)(dataFlag, item);
    if (record == nullptr) {
        return item;
    }
    const uint32_t code = At<uint32_t>(record, 0x80), normal = At<uint32_t>(record, 0x84), uber = At<uint32_t>(record, 0x88);
    int32_t row = item;
    if (code != normal || uber == 0 || uber == 0x20202020 || uber == code ||
        Engine<const uint8_t* (*)(uint32_t, uint32_t, int32_t*) noexcept>(ItemByCode)(dataFlag, uber, &row) == nullptr) {
        return item;
    }
    return row;
}

int64_t DropQualityHook(Game* game, Unit* dropper, Unit* killer, int32_t level, int32_t item, const uint16_t* mods) noexcept {
    t_upgrade = {};
    const uint32_t dataFlag = d2r::DataFlag(game);
    if (dataFlag != Classic || dropper == nullptr) {
        return g_dropQuality(game, dropper, killer, level, item, mods);
    }
    uint32_t* seed = d2r::api.unitSeed(dropper);
    const bool monster = At<int32_t>(dropper, d2r::rva::UnitType) == 1;
    // A treasure class with Magic 1024 is an elite's: a champion has one for its elite drop and one for its plain drop.
    const bool magicOnly = mods != nullptr && mods[0] >= AlwaysMagic;
    const bool elite = monster && (magicOnly || IsElite(dataFlag, dropper));
    const int difficulty = At<uint8_t>(game, d2r::rva::GameDifficulty);

    const int32_t better = Exceptional(dataFlag, item);
    if (better != item &&
        d2r::RandomBelow(seed, 100) < static_cast<uint32_t>(item_quality::UpgradePercent(difficulty, elite))) {
        t_upgrade = {dropper, item, better};
        item = better;
    }
    if (elite || magicOnly) {
        return item_quality::EliteQuality(elite && InAct4(dropper), seed);
    }
    const auto* ratio = Engine<const int32_t* (*)(uint32_t, int32_t, uint32_t, uint16_t) noexcept>(ItemRatio)(
        dataFlag, item, difficulty, 0);
    if (!monster || killer == nullptr || At<int32_t>(killer, d2r::rva::UnitType) > 1 || ratio == nullptr) {
        return 0;
    }
    const int magicFind = Engine<int32_t (*)(Unit*, int32_t, int32_t) noexcept>(UnitStatTotal)(killer, MagicFindStat, 0);
    return item_quality::MagicFindRoll(ratio, level, magicFind, seed);
}

Unit* DropItemHook(Game* game, Unit* dropper, int32_t item, int32_t quality, int32_t fixedRow, uint32_t flags) noexcept {
    const auto upgrade = t_upgrade;
    t_upgrade = {};
    if (upgrade.dropper != nullptr && upgrade.dropper == dropper && upgrade.item == item) {
        item = upgrade.upgraded;
    }
    return g_dropItem(game, dropper, item, quality, fixedRow, flags);
}

}  // namespace

void InstallItemQuality(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (!context->CheckExpectedBytes(DropQuality, DropQualityEntry, sizeof(DropQualityEntry)) ||
        !context->CheckExpectedBytes(DropItem, DropItemEntry, sizeof(DropItemEntry))) {
        std::snprintf(report, size, "failed: 0x%llx or 0x%llx is not the expected code; nothing patched",
                      static_cast<unsigned long long>(DropQuality), static_cast<unsigned long long>(DropItem));
        return;
    }
    if (!byte_patch::Apply(*context, item_quality::Patches, report, size)) {
        return;
    }
    if (!context->InstallInlineHook(DropItem, DropItemEntry, sizeof(DropItemEntry), DropItemHook, &g_dropItem) ||
        !context->InstallInlineHook(DropQuality, DropQualityEntry, sizeof(DropQualityEntry), DropQualityHook, &g_dropQuality)) {
        std::snprintf(report, size, "failed: a hook could not be installed; drops keep D2R's quality roll");
        return;
    }
    std::snprintf(report, size, "on: 1.06b drop quality, magic find in full, exceptional upgrades");
}
