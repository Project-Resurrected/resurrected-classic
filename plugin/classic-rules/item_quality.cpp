// itemquality: the quality of a drop, the exceptional upgrade, and Find Item.
//
// 1.06b picks the item, may swap it for its exceptional version (D2Game 0x6fcc9f70: 10% in Nightmare, 20% in Hell, twice
// that from an elite). A plain monster's item more than 2 levels above it becomes a random one of its type that is not above
// the monster (0x6fcd5860). Then it rolls the quality twice:
//   1. for a monster's drop and a killer with magic find: unique, rare, set, magic at one in base * 100 / magic find
//      (0x6fccaa60), so magic find adds in full;
//   2. if that misses, the plain roll when the item is made: one in base (0x6fccb7d0).
// base is ratio - level for unique, rare and set, and ratio - level / divisor below them. Only the killer's own magic find
// counts. An elite's item is magic, or rare one time in eight in Act 4, never unique or set (0x6fcd5d20). The extra item of an
// act boss is always magic (0x6fcd5fe0, table 0x6fd5ee50). Blood Raven's is magic only while her quest is open for the killer,
// else superior after roll 1. A ring cannot be superior: 1.06b picks another item, here it is magic.
// Find Item (0x6fd3a7e0, 0x6fcd7e70) takes one item of the monster's plain class, elite or not, with a quality of 1 to 4 that
// the skill rolled: no magic find, no gold find, no roll for whether something drops.
// D2R 0x4421b0 has one roll with diminished magic find. The hook makes roll 1 and answers 0, "not decided": 0x444200 then
// makes roll 2. That is 1.06b's own code for items of format 0, which the patches open for Classic (see item_rolls.cpp).
#include "byte_patch.h"

#include "d2r.h"

namespace item_quality {

constexpr int Superior = 3, Magic = 4, Set = 5, Rare = 6, Unique = 7;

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

constexpr int Nothing = -1;
struct ItemRow {
    int type, level;
    bool offered;
};

constexpr uint32_t Code(const char (&code)[4]) noexcept {
    return static_cast<uint32_t>(code[0] | code[1] << 8 | code[2] << 16 | ' ' << 24);
}

// What 1.06b marks spawnable, for weapons and armor. D2R also marks the exceptional versions and these three armors.
constexpr bool Offered(uint32_t code, uint32_t normal, bool spawnable, bool quest, int version) noexcept {
    return spawnable && !quest && version == 0 && code == normal && code != Code("bhm") && code != Code("bsh") && code != Code("spk");
}

// 1.06b has javelins and spears in one type (33); D2R's 44 is the javelins.
constexpr int Type(int type) noexcept {
    return type == 44 ? 33 : type;
}

// The item a monster of this level leaves in place of `item`, or Nothing. rows(i, ItemRow&) is false past the last row.
template <class Rows>
int HeldToLevel(const Rows& rows, int item, int level, uint32_t* seed) noexcept {
    ItemRow wanted {}, row {};
    if (!rows(item, wanted) || wanted.level <= level + 2) {
        return item;
    }
    const auto fits = [&] { return row.offered && row.type == wanted.type && row.level <= level; };
    int count = 0;
    for (int i = 0; rows(i, row); ++i) {
        count += fits();
    }
    int left = count != 0 ? static_cast<int>(d2r::RandomBelow(seed, count)) : 0;
    for (int i = 0; rows(i, row); ++i) {
        if (fits() && left-- == 0) {
            return i;
        }
    }
    return Nothing;
}

// Whether an item is the extra one of Blood Raven, Diablo or Izual, the bosses whose extra item has other odds than their first.
// Their class (merge/treasure.py) drops the elite's item, a potion and the extra item in this order, and only the potion is not
// from an elite's class.
struct BossExtra {
    static constexpr int Diablo = 243, Izual = 256, BloodRaven = 267;  // monstats rows
    const void* potionFrom = nullptr;

    bool operator()(const void* dropper, int monster, bool eliteClass) noexcept {
        if (monster != Diablo && monster != Izual && monster != BloodRaven) {
            return false;
        }
        const bool extra = eliteClass && potionFrom == dropper;
        potionFrom = eliteClass ? nullptr : dropper;
        return extra;
    }
};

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
constexpr uint64_t FindItem = 0x446e80;  // (game, corpse, player, quality); D2R drops the quality and rolls as for a kill
constexpr uint8_t FindItemEntry[] = {0x48, 0x83, 0xec, 0x58, 0x4c, 0x89, 0x44, 0x24, 0x30, 0x4c, 0x8d, 0x4c, 0x24, 0x20};
// (game, dropper, killer, treasure class, quality or 0, level, 1 to skip NoDrop, items out, count out, most items)
constexpr uint64_t DropTreasure = 0x441300;
constexpr uint8_t DropTreasureEntry[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57};
constexpr uint64_t UnitLevel = 0x43e8a0;        // (unit, 0) -> a monster's level
constexpr uint64_t ItemRatio = 0x313f20;        // (dataFlag, item, difficulty, version) -> itemratio row
constexpr uint64_t ItemByCode = 0x314070;       // (dataFlag, code, int32* item) -> items record or null
constexpr uint64_t UnitStatTotal = 0x2f5c60;    // (unit, stat, layer)
constexpr uint64_t MonsterHasType = 0x38e870;   // (monster, mask) -> bool
constexpr uint64_t QuestInGame = 0x517410;      // (game, quest) -> not done when the game was made (1.06b 0x6fcfe7c0)
constexpr uint8_t QuestInGameEntry[] = {0x48, 0x89, 0x5c, 0x24, 0x10, 0x57, 0x48, 0x83, 0xec, 0x20, 0x8b, 0xda, 0x48, 0x8b, 0xf9};
constexpr uint64_t MonsterOwner = 0x4a53c0;     // (unit) -> a monster's owner or null (1.06b 0x6fd26580)
constexpr uint8_t MonsterOwnerEntry[] = {0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0xd9, 0xe8, 0x02, 0x66, 0xea, 0xff};
constexpr uint16_t SuperUniqueOrUnique = 0x2 | 0x8;
constexpr uint32_t MonBoss = 0x40;              // bit of d2r::rva::MonFlags
constexpr int MonTreasureClass = 0xc0;          // uint16, then 0x10 for each difficulty (field table 0x39db30)
constexpr int ItemType = 0x12e, ItemVersion = 0xfe, ItemLevel = 0x10d, ItemQuest = 0x13a, ItemSpawnable = 0x143, RingType = 10;
constexpr int MagicFindStat = 80, FirstLevelOfAct4 = 103, Classic = 1, AlwaysMagic = 1024;
constexpr int BurialGrounds = 2;  // Blood Raven's quest, its number in the game and in the quest record

using DropQualityFn = int64_t (*)(Game*, Unit*, Unit*, int32_t, int32_t, const uint16_t*) noexcept;
using DropItemFn = Unit* (*)(Game*, Unit*, int32_t, int32_t, int32_t, uint32_t) noexcept;
using FindItemFn = void (*)(Game*, Unit*, Unit*, int32_t) noexcept;
using DropTreasureFn = void (*)(Game*, Unit*, Unit*, uint16_t, int32_t, int32_t, int32_t, Unit**, int32_t*, int32_t) noexcept;
DropQualityFn g_dropQuality = nullptr;
DropItemFn g_dropItem = nullptr;
FindItemFn g_findItem = nullptr;

// The item decided with the quality, for the drop call that follows it.
thread_local struct { Unit* dropper; int32_t item, dropped; } t_decided {};
thread_local item_quality::BossExtra t_bossExtra;
thread_local bool t_findItem = false;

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

bool RavenQuestOpen(Game* game, Unit* killer) noexcept {
    if (killer != nullptr && At<int32_t>(killer, d2r::rva::UnitType) == 1) {
        killer = Engine<Unit* (*)(Unit*) noexcept>(MonsterOwner)(killer);
    }
    if (killer == nullptr || At<int32_t>(killer, d2r::rva::UnitType) != 0 ||
        Engine<int32_t (*)(Game*, int32_t) noexcept>(QuestInGame)(game, BurialGrounds) == 0) {
        return false;
    }
    void* player = Engine<void* (*)(Unit*) noexcept>(d2r::rva::UnitPlayerData)(killer);
    void* quests = At<void*>(player, d2r::rva::PlayerQuests + 8 * At<uint8_t>(game, d2r::rva::GameDifficulty));
    const auto flag = Engine<int32_t (*)(void*, int32_t, int32_t) noexcept>(d2r::rva::QuestFlag);
    return quests != nullptr && flag(quests, BurialGrounds, 0) == 0 && flag(quests, BurialGrounds, 1) == 0;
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

// The upgrade roll and, for a plain monster, the level limit. A normal item keeps to the limit through its treasure class
// already (merge/treasure.py), so only an upgraded one is checked.
int32_t Upgraded(Game* game, Unit* dropper, int32_t item, bool monster, bool elite) noexcept {
    const uint32_t dataFlag = d2r::DataFlag(game);
    uint32_t* seed = d2r::api.unitSeed(dropper);
    const int32_t better = Exceptional(dataFlag, item);
    if (better == item || d2r::RandomBelow(seed, 100) >= static_cast<uint32_t>(
                              item_quality::UpgradePercent(At<uint8_t>(game, d2r::rva::GameDifficulty), elite))) {
        return item;
    }
    if (!monster || elite) {
        return better;
    }
    const auto rows = [dataFlag](int32_t i, item_quality::ItemRow& row) {
        const auto* record = Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(d2r::rva::ItemRecord)(dataFlag, i);
        if (record != nullptr) {
            row = {item_quality::Type(At<int16_t>(record, ItemType)), At<uint8_t>(record, ItemLevel),
                   item_quality::Offered(At<uint32_t>(record, 0x80), At<uint32_t>(record, 0x84), At<uint8_t>(record, ItemSpawnable) != 0,
                                         At<uint8_t>(record, ItemQuest) != 0, At<uint16_t>(record, ItemVersion))};
        }
        return record != nullptr;
    };
    return item_quality::HeldToLevel(rows, better, Engine<int32_t (*)(Unit*, int32_t) noexcept>(UnitLevel)(dropper, 0), seed);
}

int64_t DropQualityHook(Game* game, Unit* dropper, Unit* killer, int32_t level, int32_t item, const uint16_t* mods) noexcept {
    t_decided = {};
    const uint32_t dataFlag = d2r::DataFlag(game);
    if (dataFlag != Classic || dropper == nullptr) {
        return g_dropQuality(game, dropper, killer, level, item, mods);
    }
    uint32_t* seed = d2r::api.unitSeed(dropper);
    const bool monster = At<int32_t>(dropper, d2r::rva::UnitType) == 1;
    // A treasure class with Magic 1024 is an elite's: a champion has one for its elite drop and one for its plain drop.
    const bool magicOnly = mods != nullptr && mods[0] >= AlwaysMagic;
    const bool elite = monster && (magicOnly || IsElite(dataFlag, dropper));
    const bool bossExtra = monster && t_bossExtra(dropper, At<int32_t>(dropper, 4), magicOnly);

    t_decided = {dropper, item, Upgraded(game, dropper, item, monster, elite)};
    item = t_decided.dropped;
    if (item == item_quality::Nothing) {
        return item_quality::Magic;  // DropItemHook drops nothing
    }
    int undecided = 0;
    if (bossExtra && At<int32_t>(dropper, 4) == item_quality::BossExtra::BloodRaven && !RavenQuestOpen(game, killer)) {
        const auto* record = Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(d2r::rva::ItemRecord)(dataFlag, item);
        const bool ring = record != nullptr && At<int16_t>(record, ItemType) == RingType;
        undecided = ring ? item_quality::Magic : item_quality::Superior;
    } else if (elite || magicOnly) {
        return item_quality::EliteQuality(elite && !bossExtra && InAct4(dropper), seed);
    }
    const auto* ratio = Engine<const int32_t* (*)(uint32_t, int32_t, uint32_t, uint16_t) noexcept>(ItemRatio)(
        dataFlag, item, At<uint8_t>(game, d2r::rva::GameDifficulty), 0);
    if (!monster || killer == nullptr || At<int32_t>(killer, d2r::rva::UnitType) > 1 || ratio == nullptr) {
        return undecided;
    }
    const int magicFind = Engine<int32_t (*)(Unit*, int32_t, int32_t) noexcept>(UnitStatTotal)(killer, MagicFindStat, 0);
    const int found = item_quality::MagicFindRoll(ratio, level, magicFind, seed);
    return found != 0 ? found : undecided;
}

Unit* DropItemHook(Game* game, Unit* dropper, int32_t item, int32_t quality, int32_t fixedRow, uint32_t flags) noexcept {
    const auto decided = t_decided;
    t_decided = {};
    if (decided.dropper != nullptr && decided.dropper == dropper && decided.item == item) {
        item = decided.dropped;
    } else if (d2r::DataFlag(game) == Classic && dropper != nullptr && fixedRow == 0) {
        // D2R skips DropQuality when the quality is given: Find Item and some chests.
        item = Upgraded(game, dropper, item, At<int32_t>(dropper, d2r::rva::UnitType) == 1, false);
    }
    if (item == item_quality::Nothing) {
        // 1.06b drops nothing after a kill and gold for Find Item (treasure class 1)
        constexpr uint32_t Gold = 'g' | 'l' << 8 | 'd' << 16 | ' ' << 24;
        if (!t_findItem || Engine<const uint8_t* (*)(uint32_t, uint32_t, int32_t*) noexcept>(ItemByCode)(
                               d2r::DataFlag(game), Gold, &item) == nullptr) {
            return nullptr;
        }
    }
    return g_dropItem(game, dropper, item, quality, fixedRow, flags);
}

void FindItemHook(Game* game, Unit* corpse, Unit* player, int32_t quality) noexcept {
    const uint32_t dataFlag = d2r::DataFlag(game);
    const auto* record = dataFlag == Classic && corpse != nullptr
        ? Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(d2r::rva::MonStatsRecord)(dataFlag, At<int32_t>(corpse, 4))
        : nullptr;
    if (record == nullptr) {
        g_findItem(game, corpse, player, quality);
        return;
    }
    const auto treasure = At<uint16_t>(record, MonTreasureClass + 0x10 * At<uint8_t>(game, d2r::rva::GameDifficulty));
    const int32_t level = Engine<int32_t (*)(Unit*, int32_t) noexcept>(UnitLevel)(corpse, 0);
    t_findItem = true;
    Engine<DropTreasureFn>(DropTreasure)(game, corpse, nullptr, treasure, quality, level, 1, nullptr, nullptr, 1);
    t_findItem = false;
}

}  // namespace

void InstallItemQuality(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    const struct { uint64_t function; const uint8_t* entry; uint32_t size; } functions[] = {
        {DropQuality, DropQualityEntry, sizeof(DropQualityEntry)}, {DropItem, DropItemEntry, sizeof(DropItemEntry)},
        {FindItem, FindItemEntry, sizeof(FindItemEntry)},          {DropTreasure, DropTreasureEntry, sizeof(DropTreasureEntry)},
        {QuestInGame, QuestInGameEntry, sizeof(QuestInGameEntry)}, {MonsterOwner, MonsterOwnerEntry, sizeof(MonsterOwnerEntry)},
    };
    for (const auto& f : functions) {
        if (!context->CheckExpectedBytes(f.function, f.entry, f.size)) {
            std::snprintf(report, size, "failed: 0x%llx is not the expected code; nothing patched",
                          static_cast<unsigned long long>(f.function));
            return;
        }
    }
    if (!byte_patch::Apply(*context, item_quality::Patches, report, size)) {
        return;
    }
    if (!context->InstallInlineHook(DropItem, DropItemEntry, sizeof(DropItemEntry), DropItemHook, &g_dropItem) ||
        !context->InstallInlineHook(DropQuality, DropQualityEntry, sizeof(DropQualityEntry), DropQualityHook, &g_dropQuality) ||
        !context->InstallInlineHook(FindItem, FindItemEntry, sizeof(FindItemEntry), FindItemHook, &g_findItem)) {
        std::snprintf(report, size, "failed: a hook could not be installed; drops keep some of D2R's rolls");
        return;
    }
    std::snprintf(report, size, "on: 1.06b drop quality, magic find in full, exceptional upgrades, Find Item");
}
