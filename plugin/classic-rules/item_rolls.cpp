// itemrolls: affixes, rares, sockets, sets and uniques are picked as in 1.06b.
//
// D2R still has 1.06b's rolls, for items of format 0. An item of a Classic game gets format 2 (0x4050a3) and expansion's
// rolls, because each branch asks "format < 1". The patches ask "format < 100"; expansion items (100 and more) keep theirs.
// Two sites have no such branch and change for every item: the unique's level (0x443c66) and superior sockets (0x44356d).
// The loader sends 1.06b's affix pick, 0x58ce80, to its own copy with the same rules (call at 0x58ae60); it still asks
// AffixAllowed, so the hook below works for both.
//   affix    any allowed one up to item level + 2, all equally likely      1.06b D2Common 0x6fdc1bf0
//   rare     4 to 6 affixes                                                D2Common 0x6fdc2090
//   sockets  33%, always the type's maximum, plain normal items only       D2Game 0x6fccb680
//   set      no level gate, twice the durability                           D2Common 0x6fdc23e0
//   unique   no level gate, five times the durability, which a failed      D2Game 0x6fccab90
//            roll keeps (one of each per game is already D2R's rule)
// 1.06b hands out rings and amulets with several uniques in table order; D2R's rarity roll stays (docs/deviations.md).
#include "byte_patch.h"

#include "d2r.h"

namespace item_rolls {

constexpr byte_patch::Patch Patches[] = {
    // cmp ax,1 -> 100
    {0x58ae24, "affix pick", 4, {0x66, 0x83, 0xf8, 0x01}, {0x66, 0x83, 0xf8, 0x64}},
    {0x58aca2, "rare", 4, {0x66, 0x83, 0xf8, 0x01}, {0x66, 0x83, 0xf8, 0x64}},
    {0x58acf9, "set pick", 4, {0x66, 0x83, 0xf8, 0x01}, {0x66, 0x83, 0xf8, 0x64}},
    {0x4420bc, "socket count", 4, {0x66, 0x83, 0xf8, 0x01}, {0x66, 0x83, 0xf8, 0x64}},
    // unchanged, only compared: the call of the loader's copy
    {0x58ae60, "loader's affix pick", 5, {0xe8, 0xcf, 0x01, 0x8a, 0x03}, {0xe8, 0xcf, 0x01, 0x8a, 0x03}},
    // cmp ax,r13w (1) -> cmp al,100: a failed set roll does not double the durability a second time
    {0x44345e, "failed set", 4, {0x66, 0x41, 0x3b, 0xc5}, {0x3c, 0x64, 0x90, 0x90}},
    // jne -> jmp: a superior item (quality 3) gets no sockets
    {0x44356d, "superior sockets", 2, {0x75, 0x0e}, {0xeb, 0x0e}},
    // cmp ecx,eax / jg next row -> cmp ecx,eax / nop: the unique's level against the item's
    {0x443c66, "unique level", 8, {0x3b, 0xc8, 0x0f, 0x8f, 0x94, 0x00, 0x00, 0x00},
     {0x3b, 0xc8, 0x66, 0x0f, 0x1f, 0x44, 0x00, 0x00}},
    // test si,si / jne skip -> cmp esi,100 / jae skip (esi is the format): five times the durability
    {0x4439a0, "unique durability", 5, {0x66, 0x85, 0xf6, 0x75, 0x5c}, {0x83, 0xfe, 0x64, 0x73, 0x5c}},
    // cmp ax,r13w (1) -> cmp al,100: a failed unique roll does not triple it on top
    {0x44313b, "failed unique", 4, {0x66, 0x41, 0x3b, 0xc5}, {0x3c, 0x64, 0x90, 0x90}},
};

constexpr uint16_t Expansion = 100;

// D2R's old pick takes every affix row below format 100, so also the 1.08 rows (format 1), which 1.06b does not have.
constexpr bool RowFits(uint16_t itemFormat, uint16_t rowFormat) noexcept {
    return itemFormat >= Expansion || rowFormat == 0;
}

}  // namespace item_rolls

namespace {

using AffixAllowedFn = uint64_t (*)(d2r::Unit* item, const uint8_t* affix) noexcept;
using ItemFormatFn = uint16_t (*)(d2r::Unit* item) noexcept;
AffixAllowedFn g_affixAllowed = nullptr;

uint64_t AffixAllowedHook(d2r::Unit* item, const uint8_t* affix) noexcept {
    if (item != nullptr && affix != nullptr &&
        !item_rolls::RowFits(d2r::Engine<ItemFormatFn>(d2r::rva::ItemVersion)(item), d2r::At<uint16_t>(affix, 0x22))) {
        return 0;
    }
    return g_affixAllowed(item, affix);
}

}  // namespace

void InstallItemRolls(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    if (!byte_patch::Apply(*context, item_rolls::Patches, report, size)) {
        return;
    }
    if (!context->InstallInlineHook(d2r::rva::AffixAllowed, d2r::rva::AffixAllowedEntry, sizeof(d2r::rva::AffixAllowedEntry),
                                    AffixAllowedHook, &g_affixAllowed)) {
        std::snprintf(report, size, "failed: no hook at 0x%llx; 1.06b's rolls are on, but affixes of 1.08 can appear",
                      static_cast<unsigned long long>(d2r::rva::AffixAllowed));
        return;
    }
    std::snprintf(report, size, "on: 1.06b affix, rare, socket, set and unique picks");
}
