// basedamage: 1.06b's damage of items with enhanced damage, worked by hand for one item of each kind.
#include "base_damage.cpp"

#include "fake_engine.h"

#include <cstdio>

namespace {

int g_failed = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what);
        ++g_failed;
    }
}

// An item with the table's damage and a list of mods, as the game leaves it before the part runs.
struct {
    alignas(8) uint8_t unit[0x200];
    uint8_t record[0x200];
    int32_t base[200], mod[200];
    bool onPlayer[200];  // the game hands a percentage to the player when the item has no damage at that moment
} g_item;
int g_applied = 0;

auto Mods(Unit*, int32_t, int32_t flag) -> void* { return flag == MagicList ? &g_item.mod : nullptr; }
auto Flag(Unit*) -> uint8_t { return 1; }
auto Record(uint32_t, int32_t) -> const uint8_t* { return g_item.record; }
auto ListMod(uint32_t, void*, int32_t stat, int32_t) -> int32_t { return g_item.mod[stat]; }
auto Base(Unit*, int32_t stat, int32_t) -> int32_t { return g_item.base[stat]; }
void SetBase(Unit*, int32_t stat, int32_t value, int32_t) { g_item.base[stat] = value; }
void SetMod(uint32_t, void*, int32_t stat, int32_t value, int32_t) {
    g_item.mod[stat] = value;
    g_item.onPlayer[stat] = value != 0 && g_item.base[stat == 18 ? 21 : 22] == 0;
}
auto Apply(uint32_t, void*, Unit*, void*, int32_t, int32_t, void*, int32_t, int32_t, void*) noexcept -> uint64_t {
    ++g_applied;
    return 1;
}
// The game's tooltip helper colours a damage above the item's own.
void Tooltip(Unit*, Unit*, int32_t least, int32_t, int32_t*, int32_t*, uint8_t* coloured) noexcept {
    if (least == 21 && g_item.base[21] * g_item.mod[18] / 100 > 0) {
        *coloured = 1;
    }
}
auto Coloured(int32_t least) -> bool {
    uint8_t coloured = 0;
    int32_t low = 0, high = 0;
    OnTooltip(nullptr, reinterpret_cast<Unit*>(g_item.unit), least, least + 1, &low, &high, &coloured);
    return coloured != 0;
}
auto Item() -> Unit* { return reinterpret_cast<Unit*>(g_item.unit); }

struct Pair {
    int32_t least, most;
    bool operator==(const Pair&) const = default;
};

void Decode(int32_t percent) {  // what the game writes: the table's damage, then the mods
    std::memset(g_item.base, 0, sizeof(g_item.base));
    for (const Side& side : Sides) {
        g_item.base[side.stat] = g_item.record[side.table];
        g_item.base[side.twoHandStat] = g_item.record[side.twoHandTable];
        SetMod(1, nullptr, side.percent, percent, 0);
    }
    SetDamage(Item());
}
void Make(Pair oneHand, Pair twoHand, int32_t percent) {
    g_item = {};
    const int32_t type = 4;
    std::memcpy(g_item.unit + rva::UnitType, &type, sizeof(type));
    g_item.record[0x10f] = static_cast<uint8_t>(oneHand.least);
    g_item.record[0x110] = static_cast<uint8_t>(oneHand.most);
    g_item.record[0x113] = static_cast<uint8_t>(twoHand.least);
    g_item.record[0x114] = static_cast<uint8_t>(twoHand.most);
    Decode(percent);
}
// The game's own part: patches/021 leaves the one-hand pair as the percentage's only target.
auto OneHand() -> Pair {
    return {g_item.base[21] + g_item.base[21] * g_item.mod[18] / 100, g_item.base[22] + g_item.base[22] * g_item.mod[17] / 100};
}
auto TwoHand() -> Pair { return {g_item.base[23], g_item.base[24]}; }

}  // namespace

int main() {
    fake_engine::Set(rva::UnitFlagList, Mods);
    fake_engine::Set(rva::UnitDataFlag, Flag);
    fake_engine::Set(rva::ItemRecord, Record);
    fake_engine::Set(rva::ListStatValue, ListMod);
    fake_engine::Set(rva::UnitBaseStat, Base);
    fake_engine::Set(rva::SetUnitStat, SetBase);
    fake_engine::Set(rva::SetListStat, SetMod);
    g_on = true;

    Make({12, 18}, {25, 42}, 100);
    Check(TwoHand() == Pair {39, 62} && OneHand() == Pair {26, 38}, "Great Sword, 100%: 39-62, a Barbarian's one hand 26-38");
    Decode(100);
    SetDamage(Item());
    Check(TwoHand() == Pair {39, 62} && OneHand() == Pair {26, 38}, "a reload or a second mod adds nothing");
    Make({12, 18}, {25, 42}, 15);
    Check(TwoHand() == Pair {27, 45} && OneHand() == Pair {14, 21}, "superior Great Sword, 15%: 27-45");
    Make({12, 18}, {25, 42}, 0);
    Check(TwoHand() == Pair {25, 42} && OneHand() == Pair {12, 18}, "no enhanced damage: the table's damage");
    Make({5, 12}, {13, 30}, 30);
    Check(TwoHand() == Pair {15, 34}, "Soulflay, a Claymore with 30%: 15-34");

    Make({35, 55}, {35, 55}, 100);
    Check(TwoHand() == Pair {72, 112}, "Great Maul, 100%: 72-112, the full bonus");
    Make({1, 25}, {1, 27}, 100);
    Check(TwoHand() == Pair {4, 54}, "Dimoak's Hew, a Bardiche with 100%: 4-54");
    Make({2, 7}, {2, 7}, 100);
    Check(TwoHand() == Pair {6, 16} && OneHand() == Pair {6, 16}, "Hunter's Bow, 100%: 6-16");

    Make({5, 6}, {0, 0}, 100);
    Check(OneHand() == Pair {12, 14} && TwoHand() == Pair {0, 0}, "Stoutnail, 100%: 12-14 and no two-hand damage");
    Make({4, 7}, {0, 0}, 10);
    g_item.base[159] = 8;
    SetDamage(Item());
    Check(OneHand() == Pair {5, 8} && g_item.base[159] == 8, "superior throwing weapon: the throw damage stays the table's");

    Make({0, 0}, {0, 0}, 40);
    Check(OneHand() == Pair {1, 1} && TwoHand() == Pair {1, 1} && !g_item.onPlayer[17] && !g_item.onPlayer[18],
          "War Bonnet, 40%: one point of damage, no percentage for the player");
    Check(g_item.mod[17] == 40 && g_item.mod[18] == 40, "the item still says 40%");
    Make({0, 0}, {0, 0}, 0);
    Check(OneHand() == Pair {0, 0} && TwoHand() == Pair {0, 0}, "a helm without enhanced damage gives none");

    g_tooltip = Tooltip;
    Make({35, 55}, {35, 55}, 100);
    Check(Coloured(23), "Great Maul, 100%: the two-hand damage is blue");
    Make({1, 4}, {0, 0}, 5);
    Check(Coloured(21), "a Dagger with 5%: blue, though the percentage adds no point");
    Check(!Coloured(159), "throw damage keeps the game's colour");
    Make({35, 55}, {35, 55}, 0);
    Check(!Coloured(23), "a plain Great Maul stays white");

    g_apply = Apply;
    int32_t player = 0;
    int16_t property[8] = {EnhancedDamage};
    OnApply(FullSet, &player, Item(), nullptr, 0, 0, property, 0, 0, nullptr);
    Check(g_applied == 0, "Vidala's full set: no percentage for the player");
    OnApply(FullSet, nullptr, Item(), nullptr, 0, 0, property, 0, 0, nullptr);
    OnApply(3, &player, Item(), nullptr, 0, 0, property, 0, 0, nullptr);
    property[0] = EnhancedDamage + 1;
    OnApply(FullSet, &player, Item(), nullptr, 0, 0, property, 0, 0, nullptr);
    Check(g_applied == 3, "its text, an item's own percentage and a set's other mods stay");
    return g_failed;
}
