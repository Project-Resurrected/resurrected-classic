// chests: what chests, barrels, urns, corpses and other objects drop.
//
// D2R kept 1.06b's object code (locks, traps, magic items of glowing chests, Hellforge and boss chests). What differs is the
// roll they all share, 1.06b D2Game 0x6fce7010 and D2R 0x5930b0:
//   * 1.06b drops exactly one item of the area's list (merge/ports/chests.py); D2R makes four picks that are mostly nothing.
//   * The list is one of three by the area's level within the act, half the time the next lower one.
//   * Gold ignores the opener's gold find. There is no magic find either, but the exceptional upgrade (item_quality.cpp).
// Large chests hold a second item half the time (0x6fce3530, SpawnMax 2 in objects.txt), which D2R left out. An object's item
// level is at most 64 (0x6fccd340). The chests of the cube, the staff and the scroll and the sun altar hold the quest item
// only (0x6fd092c0, 0x6fd091e0, 0x6fd09110, 0x6fd09d80); D2R adds a magic item and 5 to 9 piles of gold.
// Armor stands and weapon racks choose from all bases of their level (0x6fcca2c0, 0x6fcca4e0) that 1.06b marks spawnable: 43
// armors and 86 weapons, none exceptional. The game's calls go to the loader's pickers (D2RCore 1.3.1 0x8165e0 and 0x81d570),
// and those ask the game's own filter 0x4445e0 through a pointer. `rarity`, which only that filter reads, is a table cell.
#include "byte_patch.h"
#include "item_base.h"

#include "d2r.h"

#include <cstring>

namespace chests {

constexpr byte_patch::Patch Patches[] = {
    // call 0x5930b0 -> nop, and add eax,5 (piles of gold) -> xor eax,eax
    {0x59f123, "cube chest item", 5, {0xe8, 0x88, 0x3f, 0xff, 0xff}, {0x0f, 0x1f, 0x44, 0x00, 0x00}},
    {0x59f142, "cube chest gold", 3, {0x83, 0xc0, 0x05}, {0x31, 0xc0, 0x90}},
    {0x59f24b, "scroll chest item", 5, {0xe8, 0x60, 0x3e, 0xff, 0xff}, {0x0f, 0x1f, 0x44, 0x00, 0x00}},
    {0x59f26a, "scroll chest gold", 3, {0x83, 0xc0, 0x05}, {0x31, 0xc0, 0x90}},
    {0x5a0b24, "staff chest item", 5, {0xe8, 0x87, 0x25, 0xff, 0xff}, {0x0f, 0x1f, 0x44, 0x00, 0x00}},
    {0x5a0b43, "staff chest gold", 3, {0x83, 0xc0, 0x05}, {0x31, 0xc0, 0x90}},
    {0x5a0e37, "sun altar item", 5, {0xe8, 0x74, 0x22, 0xff, 0xff}, {0x0f, 0x1f, 0x44, 0x00, 0x00}},
    {0x5a0e51, "sun altar gold", 3, {0x83, 0xc0, 0x05}, {0x31, 0xc0, 0x90}},
    // unchanged, only compared: the calls of the loader's pickers
    {0x43f57f, "armor stand", 5, {0xe8, 0x9e, 0xc0, 0x9e, 0x03}, {0xe8, 0x9e, 0xc0, 0x9e, 0x03}},
    {0x441561, "weapon rack", 5, {0xe8, 0xc2, 0xa0, 0x9e, 0x03}, {0xe8, 0xc2, 0xa0, 0x9e, 0x03}},
};

struct Act {
    int first, last;  // the areas whose levels bound the act (0x6fd60248)
    const char* lists[3];
};
constexpr Act Acts[] = {{2, 39, {"Classic chest 1a", "Classic chest 1b", "Classic chest 1c"}},
                        {41, 73, {"Classic chest 2a", "Classic chest 2b", "Classic chest 2c"}},
                        {76, 102, {"Classic chest 3a", "Classic chest 3b", "Classic chest 3c"}},
                        {104, 108, {"Classic chest 4", "Classic chest 4", "Classic chest 4"}}};

constexpr int ActOf(int area) noexcept {
    return area < 40 ? 0 : area < 75 ? 1 : area < 103 ? 2 : 3;
}

// Which of the act's three lists: area, first and last are monster levels (0x6fce70c6 to 0x6fce71b6).
inline int List(int area, int first, int last, uint32_t* seed) noexcept {
    if (area < first) {
        return 0;
    }
    if (area > last) {
        return (d2r::Roll(seed) & 1) != 0 ? 2 : 1;
    }
    const int third = ((last > first ? last - first : first - last) + 1) / 3;
    for (int list = 0; list < 3; ++list) {
        if (area < first + third * (list + 1)) {
            return list != 0 && (d2r::Roll(seed) & 1) == 0 ? list - 1 : list;
        }
    }
    return 2;
}

constexpr bool IsLarge(int object) noexcept {  // SpawnMax 2
    return object == 5 || object == 6 || object == 87 || object == 88 || object == 181;
}

constexpr int HighestItemLevel = 64;

// Whether a stand or rack leaves out this base that D2R would choose. Other items have no normal code and stay.
constexpr bool LeftOut(uint32_t code, uint32_t normal, int version) noexcept {
    return normal != 0 && normal != 0x20202020 && !item_quality::Offered(code, normal, true, false, version);
}

// Whether a picker of the loader still asks `filter`: mov r10,[slot] at +0x160 and call r10 at +0x17a.
inline bool Asks(const uint8_t* picker, const void* filter) noexcept {
    constexpr uint8_t Load[] = {0x4c, 0x8b, 0x15}, Call[] = {0x41, 0xff, 0xd2};
    if (picker == nullptr || std::memcmp(picker + 0x160, Load, sizeof(Load)) != 0 || std::memcmp(picker + 0x17a, Call, sizeof(Call)) != 0) {
        return false;
    }
    int32_t slot = 0;
    std::memcpy(&slot, picker + 0x163, sizeof(slot));
    return std::memcmp(picker + 0x167 + slot, &filter, sizeof(filter)) == 0;
}

}  // namespace chests

namespace {

using d2r::At;
using d2r::Engine;
using d2r::Game;
using d2r::Unit;

struct Operation {
    Game* game;
    Unit* object;
    Unit* player;
    uint32_t* seed;
};
constexpr uint64_t OperateChest = 0x58e2f0;  // (Operation*)
constexpr uint8_t OperateChestEntry[] = {0x48, 0x89, 0x4c, 0x24, 0x08, 0x55, 0x48, 0x8b, 0xec, 0x48, 0x81, 0xec, 0x80, 0x00, 0x00, 0x00};
constexpr uint64_t ObjectDrop = 0x5930b0;  // (Operation*, quality or 0) -> the first item
constexpr uint8_t ObjectDropEntry[] = {0x40, 0x55, 0x56, 0x57, 0x41, 0x56, 0x48, 0x8d, 0x6c, 0x24, 0xc1, 0x48, 0x81, 0xec, 0xd8, 0x00, 0x00, 0x00};
constexpr uint64_t ItemLevel = 0x43e8a0;  // (dropper, area) -> the level of what it drops
constexpr uint8_t ItemLevelEntry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x20, 0x8b, 0xfa, 0x48, 0x8b, 0xd9};
// (game, dropper, killer, treasure class, quality or 0, level, 1 to skip NoDrop, items out, count out, most items)
constexpr uint64_t DropTreasure = 0x441300;
constexpr uint8_t DropTreasureEntry[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57};
constexpr uint64_t CanBeMagic = 0x3741c0;  // (item) -> bool
constexpr uint64_t ItemFilter = 0x4445e0;  // (dataFlag, seed, items record, level, type or -1, 1 to skip rarity) -> 1 to choose it
constexpr uint8_t ItemFilterEntry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0xfa, 0x45, 0x85, 0xc9};
constexpr uint64_t ArmorJump = 0x3e2b622, WeaponJump = 0x3e2b628;  // jmp [slot], to the loader's pickers
constexpr uint8_t ArmorJumpEntry[] = {0xff, 0x25, 0x80, 0xf6, 0xff, 0xff};
constexpr uint8_t WeaponJumpEntry[] = {0xff, 0x25, 0x82, 0xf6, 0xff, 0xff};
constexpr uint64_t PickerSlots[] = {0x3e2aca8, 0x3e2acb0};
constexpr uint32_t Classic = 1;

using OperateChestFn = int64_t (*)(Operation*) noexcept;
using ObjectDropFn = Unit* (*)(Operation*, int32_t) noexcept;
using ItemLevelFn = int32_t (*)(Unit*, int32_t) noexcept;
using ItemFilterFn = int32_t (*)(uint32_t, uint32_t*, const uint8_t*, int32_t, int32_t, int32_t) noexcept;
using DropTreasureFn = void (*)(Game*, Unit*, Unit*, uint16_t, int32_t, int32_t, int32_t, Unit**, int32_t*, int32_t) noexcept;
OperateChestFn g_operateChest = nullptr;
ObjectDropFn g_objectDrop = nullptr;
ItemLevelFn g_itemLevel = nullptr;
ItemFilterFn g_itemFilter = nullptr;
thread_local bool t_second = false;  // the chest being opened still owes its second item

int64_t OperateChestHook(Operation* op) noexcept {
    t_second = d2r::DataFlag(op->game) == Classic && chests::IsLarge(At<int32_t>(op->object, 4)) && (d2r::Roll(op->seed) & 1) != 0;
    const int64_t result = g_operateChest(op);
    t_second = false;
    return result;
}

Unit* DropOne(Operation* op, uint16_t treasure, int32_t quality) noexcept {
    Unit* item = nullptr;
    int32_t count = 0;
    Engine<DropTreasureFn>(DropTreasure)(op->game, op->object, nullptr, treasure, quality, 0, 0, &item, &count, 1);
    return item;
}

Unit* ObjectDropHook(Operation* op, int32_t quality) noexcept {
    const uint32_t dataFlag = d2r::DataFlag(op->game);
    void* room = dataFlag == Classic && op->object != nullptr
        ? Engine<void* (*)(Unit*) noexcept>(d2r::rva::UnitRoom)(op->object) : nullptr;
    if (room == nullptr) {
        return g_objectDrop(op, quality);
    }
    const auto level = [op](int32_t area) {
        return Engine<int32_t (*)(Game*, int32_t, uint8_t, int32_t) noexcept>(d2r::rva::AreaMonsterLevelFn)(
            op->game, area, At<uint8_t>(op->game, d2r::rva::GameDifficulty), 0);
    };
    const int32_t area = Engine<int32_t (*)(void*) noexcept>(d2r::rva::RoomLevelId)(room);
    const chests::Act& act = chests::Acts[chests::ActOf(area)];
    const void* tables = Engine<const void* (*)(uint32_t) noexcept>(d2r::rva::DataTables)(dataFlag);
    const auto rollList = [&] {
        const char* list = act.lists[chests::List(level(area), level(act.first), level(act.last), op->seed)];
        return Engine<int32_t (*)(const void*, const char*, int32_t) noexcept>(d2r::rva::TcIndexByName)(
            At<const void*>(tables, d2r::rva::TablesTcNames), list, 0);
    };
    const int32_t treasure = rollList();
    if (treasure <= 0) {  // a build without merge/ports/chests.py
        return g_objectDrop(op, quality);
    }
    Unit* item = DropOne(op, static_cast<uint16_t>(treasure), quality);
    if (t_second) {
        t_second = false;
        // A glowing chest rolls on until one item can be magic: answer with that one.
        Unit* other = DropOne(op, static_cast<uint16_t>(rollList()), quality);
        if (other != nullptr && (item == nullptr || Engine<int32_t (*)(Unit*) noexcept>(CanBeMagic)(other) != 0)) {
            item = other;
        }
    }
    return item;
}

int32_t ItemLevelHook(Unit* dropper, int32_t area) noexcept {
    const int32_t level = g_itemLevel(dropper, area);
    return level > chests::HighestItemLevel && dropper != nullptr && At<int32_t>(dropper, d2r::rva::UnitType) > 1 &&
                   d2r::api.unitDataFlag(dropper) == Classic
               ? chests::HighestItemLevel : level;
}

int32_t ItemFilterHook(uint32_t dataFlag, uint32_t* seed, const uint8_t* record, int32_t level, int32_t type, int32_t any) noexcept {
    if (dataFlag == Classic && chests::LeftOut(At<uint32_t>(record, 0x80), At<uint32_t>(record, 0x84), At<uint16_t>(record, 0xfe))) {
        return 0;
    }
    return g_itemFilter(dataFlag, seed, record, level, type, any);
}

}  // namespace

void InstallChests(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    const struct { uint64_t function; const uint8_t* entry; uint32_t size; } functions[] = {
        {OperateChest, OperateChestEntry, sizeof(OperateChestEntry)}, {ObjectDrop, ObjectDropEntry, sizeof(ObjectDropEntry)},
        {ItemLevel, ItemLevelEntry, sizeof(ItemLevelEntry)},          {DropTreasure, DropTreasureEntry, sizeof(DropTreasureEntry)},
        {ItemFilter, ItemFilterEntry, sizeof(ItemFilterEntry)},       {ArmorJump, ArmorJumpEntry, sizeof(ArmorJumpEntry)},
        {WeaponJump, WeaponJumpEntry, sizeof(WeaponJumpEntry)},
    };
    for (const auto& f : functions) {
        if (!context->CheckExpectedBytes(f.function, f.entry, f.size)) {
            std::snprintf(report, size, "failed: 0x%llx is not the expected code; nothing patched",
                          static_cast<unsigned long long>(f.function));
            return;
        }
    }
    for (const uint64_t slot : PickerSlots) {
        if (!chests::Asks(*Engine<const uint8_t* const*>(slot), Engine<const void*>(ItemFilter))) {
            std::snprintf(report, size, "failed: the loader's picker at 0x%llx no longer asks 0x%llx; nothing patched",
                          static_cast<unsigned long long>(slot), static_cast<unsigned long long>(ItemFilter));
            return;
        }
    }
    if (!byte_patch::Apply(*context, chests::Patches, report, size)) {
        return;
    }
    if (!context->InstallInlineHook(ItemFilter, ItemFilterEntry, sizeof(ItemFilterEntry), ItemFilterHook, &g_itemFilter) ||
        !context->InstallInlineHook(ObjectDrop, ObjectDropEntry, sizeof(ObjectDropEntry), ObjectDropHook, &g_objectDrop) ||
        !context->InstallInlineHook(OperateChest, OperateChestEntry, sizeof(OperateChestEntry), OperateChestHook, &g_operateChest) ||
        !context->InstallInlineHook(ItemLevel, ItemLevelEntry, sizeof(ItemLevelEntry), ItemLevelHook, &g_itemLevel)) {
        std::snprintf(report, size, "failed: a hook could not be installed; some objects keep D2R's drops");
        return;
    }
    std::snprintf(report, size, "on: 1.06b chest, stand and rack drops");
}
