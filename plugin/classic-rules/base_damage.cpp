// basedamage: enhanced damage on an item works on the one-hand damage pair, one point higher, as in 1.06b.
//
// 1.06b D2Common 0x6fdb9460, which rolls every item mod: when enhanced damage (0x6fdb9b50) calls it, it also writes the
// table's one-hand damage + 1 on the item, the maximum (stat 22) with stat 17 and the minimum (stat 21) with stat 18. Plain
// "+ to minimum damage" (0x6fdb9420) does not ask for that. It writes the point, it does not add it, so two mods still
// give one. The percentage multiplies that pair (0x6fdd1d00). A two-handed grip then adds the plain difference of the two
// table pairs (D2Game 0x6fd1e157, screen 0x6fbb50af, tooltip 0x6fb93513), so a Great Sword with 100% does 39 to 62, and
// 26 to 38 in one hand. A bow shoots with the one-hand pair (0x6fcce3ce), which is both pairs in our table. A thrown
// weapon's pair (stats 159, 160) gets neither the point nor the percentage.
//
// D2R reads the two-hand pair from its own stats 23 and 24. patches/021 keeps the percentage off them, and this part writes
// them with the share of the one-hand pair, so tooltip, screen and swing follow. D2R 0x3d0720 writes the table's damage
// without the point. The damage is not in the save: the item decoder (0x378860, saves and network) writes the table's
// again. So it is set after both, from the mods the item holds. An ethereal weapon would lose its bonus on a reload, but a
// drop is only ethereal from item version 100 (0x4432b3); Classic makes 2.
//
// Helms and gloves: 1.06b writes 0 + 1 on them too, so War Bonnet's 40% is worth one point of damage and no percentage
// (stats 17 and 18 stay on the item, 0x6fdd1d00). D2R hands an item's percentage to the player when the item has no damage
// at that moment (0x2fa430), so it is set again once the point is there. A full set's percentage (Vidala's) sits on
// the player, where 1.06b never reads it.
//
// Tooltip: 1.06b colours the damage when the item has either percentage (D2Client 0x6fb93466). D2R's helper (0x2c2b20)
// asks whether the damage is above the item's own, which the two-hand pair no longer is, so the hook sets its answer. 1.06b
// never colours throw damage (0x6fb93918). D2RCore wraps the tooltip (0x2c0fb0) but calls it first, and that calls the helper.
//
// D2R 0x3d0c50 also turns a percentage worth less than one point into "+1 to maximum damage"; 1.06b keeps the percentage.
#include "base_damage.h"
#include "byte_patch.h"
#include "d2r.h"

#include <utility>

namespace {
namespace rva = d2r::rva;
using d2r::At;
using d2r::Engine;
using d2r::Unit;

constexpr int32_t MagicList = 0x40;
constexpr uint32_t FullSet = 6;             // the kind of mod, as 0x3d45a9 passes it
constexpr int16_t EnhancedDamage = 29;      // properties row dmg%
constexpr uint64_t ApplyProperty = 0x3d4620;
constexpr uint64_t DecodeItem = 0x378860;
constexpr uint64_t TooltipDamage = 0x2c2b20;

struct Side {
    int32_t percent, stat, table, twoHandStat, twoHandTable;
};
constexpr Side Sides[] = {{18, 21, 0x10f, 23, 0x113}, {17, 22, 0x110, 24, 0x114}};  // minimum, maximum

constexpr byte_patch::Patch Patches[] = {
    // jg -> jmp: the percentage stays a percentage
    {0x3d0c50, "small percentage", 5, {0x7f, 0x5c, 0x48, 0x8b, 0x85}, {0xeb, 0x5c, 0x48, 0x8b, 0x85}},
};
// mov rax,rsp / push rbx / push rsi / push r12 / push r13 / push r15 / sub rsp,0x60
constexpr uint8_t ApplyEntry[] = {0x48, 0x8b, 0xc4, 0x53, 0x56, 0x41, 0x54, 0x41, 0x55, 0x41, 0x57, 0x48, 0x83, 0xec, 0x60};
// mov [rsp+8],rbx / mov [rsp+0x18],r8d / push rbp / push rsi / push rdi / push r12
constexpr uint8_t DecodeEntry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x44, 0x89, 0x44, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54};
// mov r11,rsp / push rbp / push rbx / push rsi / push rdi / push r15 / mov rbp,rsp / sub rsp,0x50
constexpr uint8_t TooltipEntry[] = {0x4c, 0x8b, 0xdc, 0x55, 0x53, 0x56, 0x57, 0x41, 0x57, 0x48, 0x8b, 0xec, 0x48, 0x83, 0xec, 0x50};

using ApplyFn = uint64_t (*)(uint32_t, void*, Unit*, void*, int32_t, int32_t, void*, int32_t, int32_t, void*) noexcept;
using DecodeFn = int32_t (*)(Unit*, void*, int32_t, uint32_t, int32_t*, uint32_t) noexcept;
using TooltipFn = void (*)(Unit*, Unit*, int32_t, int32_t, int32_t*, int32_t*, uint8_t*) noexcept;
ApplyFn g_apply = nullptr;
DecodeFn g_decode = nullptr;
TooltipFn g_tooltip = nullptr;
bool g_on = false;  // all hooks or none: damage that a reload takes away is worse than none

auto Mod(uint32_t flag, void* mods, int32_t stat) noexcept -> int32_t {
    return Engine<int32_t (*)(uint32_t, void*, int32_t, int32_t) noexcept>(rva::ListStatValue)(flag, mods, stat, 0);
}

void SetDamage(Unit* item) noexcept {
    if (!g_on || item == nullptr || At<int32_t>(item, rva::UnitType) != 4) {
        return;
    }
    void* mods = Engine<void* (*)(Unit*, int32_t, int32_t) noexcept>(rva::UnitFlagList)(item, 0, MagicList);
    const uint32_t flag = Engine<uint8_t (*)(Unit*) noexcept>(rva::UnitDataFlag)(item);
    const uint8_t* record =
        Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(rva::ItemRecord)(flag, At<int32_t>(item, rva::UnitClassId));
    if (mods == nullptr || record == nullptr) {
        return;
    }
    const auto setMod = Engine<void (*)(uint32_t, void*, int32_t, int32_t, int32_t) noexcept>(rva::SetListStat);
    const auto setBase = Engine<void (*)(Unit*, int32_t, int32_t, int32_t) noexcept>(rva::SetUnitStat);
    for (const Side& side : Sides) {
        const int32_t percent = Mod(flag, mods, side.percent);
        if (percent == 0) {
            continue;
        }
        const int32_t oneHand = record[side.table];
        const int32_t twoHand = record[side.twoHandTable];
        const bool hadDamage = Engine<int32_t (*)(Unit*, int32_t, int32_t) noexcept>(rva::UnitBaseStat)(item, side.stat, 0) != 0;
        setBase(item, side.stat, base_damage::OneHand(oneHand), 0);
        if (twoHand != 0 || oneHand == 0) {  // a one-handed weapon has no such damage
            setBase(item, side.twoHandStat, base_damage::TwoHand(oneHand, twoHand, percent), 0);
        }
        if (!hadDamage) {
            setMod(flag, mods, side.percent, 0, 0);
            setMod(flag, mods, side.percent, percent, 0);
        }
    }
}

auto OnApply(uint32_t type, void* unit, Unit* item, void* mods, int32_t index, int32_t set, void* property, int32_t state,
             int32_t flags, void* last) noexcept -> uint64_t {
    if (g_on && type == FullSet && unit != nullptr && property != nullptr && At<int16_t>(property, 0) == EnhancedDamage) {
        return 0;
    }
    const uint64_t result = g_apply(type, unit, item, mods, index, set, property, state, flags, last);
    SetDamage(item);
    return result;
}

auto OnDecode(Unit* item, void* bits, int32_t full, uint32_t version, int32_t* sockets, uint32_t format) noexcept -> int32_t {
    const int32_t result = g_decode(item, bits, full, version, sockets, format);
    SetDamage(item);
    return result;
}

void OnTooltip(Unit* player, Unit* item, int32_t least, int32_t most, int32_t* leastOut, int32_t* mostOut,
               uint8_t* coloured) noexcept {
    g_tooltip(player, item, least, most, leastOut, mostOut, coloured);
    if (!g_on || item == nullptr || (least != Sides[0].stat && least != Sides[0].twoHandStat)) {
        return;
    }
    void* mods = Engine<void* (*)(Unit*, int32_t, int32_t) noexcept>(rva::UnitFlagList)(item, 0, MagicList);
    const uint32_t flag = Engine<uint8_t (*)(Unit*) noexcept>(rva::UnitDataFlag)(item);
    if (mods != nullptr && (Mod(flag, mods, Sides[0].percent) != 0 || Mod(flag, mods, Sides[1].percent) != 0)) {
        *coloured = 1;
    }
}
}  // namespace

void InstallBaseDamage(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (!context->CheckExpectedBytes(ApplyProperty, ApplyEntry, sizeof(ApplyEntry)) ||
        !context->CheckExpectedBytes(DecodeItem, DecodeEntry, sizeof(DecodeEntry)) ||
        !context->CheckExpectedBytes(TooltipDamage, TooltipEntry, sizeof(TooltipEntry))) {
        std::snprintf(report, size, "failed: a hook site is not the expected code; two-handed weapons and bows lose their enhanced damage");
        return;
    }
    if (!byte_patch::Apply(*context, Patches, report, size)) {
        return;
    }
    if (!context->InstallInlineHook(ApplyProperty, ApplyEntry, sizeof(ApplyEntry), OnApply, &g_apply) ||
        !context->InstallInlineHook(DecodeItem, DecodeEntry, sizeof(DecodeEntry), OnDecode, &g_decode) ||
        !context->InstallInlineHook(TooltipDamage, TooltipEntry, sizeof(TooltipEntry), OnTooltip, &g_tooltip)) {
        std::snprintf(report, size, "failed: a hook could not be installed; two-handed weapons and bows lose their enhanced damage");
        return;
    }
    g_on = true;
    std::snprintf(report, size, "on: enhanced damage works on the one-hand damage, one point higher");
}
