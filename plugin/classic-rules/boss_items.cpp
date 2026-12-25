// bossitems: the bonus item of Duriel, Mephisto, Diablo and the Cow King.
//
// 1.06b D2Game 0x6fcffe60 drops one more item for each of them, on top of the treasure class: rare in 60 of 100, unique in 30 and
// set in 10. The base comes from the boss's own list (0x6fcc9f70: Duriel 61, Mephisto 62, Diablo and the Cow King 64), all
// equally likely, and is exceptional 20 times in 100 in Nightmare and 40 in Hell. When the item cannot have that quality, the
// item is taken back and another base is tried; the fourth stays whatever it is, and so does a rare in place of a unique.
// The four callers decide when (0x6fd0d05d, 0x6fd142d5, 0x6fd162d6 once for each player who gets the kill, 0x6fd047ba).
//
// D2R has the same four calls with the same conditions, but what they call is an empty function that 615 other places call
// too (0x78d20). So the calls are sent here. merge/ports/chests.py brings the lists. A call reaches only 2 GB and the plugin is
// further away: it goes through the padding in front of a function.
#include "sig_patch.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace boss_items {

constexpr int Set = 5, Rare = 6, Unique = 7;
constexpr int Tries = 4;

constexpr auto Quality(uint32_t percent) noexcept -> int { return percent < 60 ? Rare : percent < 90 ? Unique : Set; }

constexpr auto UpgradePercent(int difficulty) noexcept -> uint32_t { return difficulty * 20; }

constexpr auto ListName(int list) noexcept -> const char* {
    return list == 0x3d ? "Classic bonus Duriel" : list == 0x3e ? "Classic bonus Mephisto" : list == 0x40 ? "Classic bonus Diablo" : nullptr;
}

constexpr auto Stays(int wanted, int got, int made) noexcept -> bool {
    return got == wanted || (wanted == Unique && got == Rare) || made == Tries;
}

// make() -> an item of a new base or null, quality(item), takeBack(item). 1.06b goes on for ever where nothing can be made.
template <class Make, class QualityOf, class TakeBack>
void Drop(int wanted, const Make& make, const QualityOf& quality, const TakeBack& takeBack) noexcept {
    for (int made = 1; made <= Tries; ++made) {
        auto* item = make();
        if (item == nullptr || Stays(wanted, quality(item), made)) {
            return;
        }
        takeBack(item);
    }
}

// The compiled treasure class: where the shares end, and entries that hold where each one's share starts.
struct Share {
    int32_t from, fromExpansion, id;
    uint8_t flags, rest[19];
};
static_assert(sizeof(Share) == 32);
constexpr uint8_t IsClass = 4;
constexpr int ClassTotal = 0x10, ClassShares = 0x38, ClassCount = 0x40;

inline auto Pick(const Share* shares, uint64_t count, int32_t roll) noexcept -> const Share* {
    const Share* found = nullptr;
    for (uint64_t i = 0; i < count && shares[i].from <= roll; ++i) {
        found = &shares[i];
    }
    return found;
}

}  // namespace boss_items

namespace {

using d2r::At;
using d2r::Engine;
using d2r::Game;
using d2r::Unit;
using sig_patch::Entry;
using sig_patch::Kind;

// (quest, event, list): the empty function's callers
Entry g_duriel {"Duriel's item", "bossitems", Kind::Code, 0, 0, "e8 ?? ?? ?? ?? 33 ed c6 47 21 01"};
Entry g_mephisto {"Mephisto's item", "bossitems", Kind::Code, 0, 0, "e8 ?? ?? ?? ?? 48 8b 4e 18 48 8b 7b 08"};
Entry g_diablo {"Diablo's item", "bossitems", Kind::Code, 0, 0, "e8 ?? ?? ?? ?? ff c3 3b 5e 40 7c e8"};
Entry g_cowKing {"the Cow King's item", "bossitems", Kind::Code, 0, 0, "e8 ?? ?? ?? ?? 48 8b 4f 10 ba 76 70 73 20"};
// (unit, code): what MakeItem drops from this unit (0x34f390, 1.06b's unit +0xd4)
Entry g_setCode {"SetDropCode", "bossitems", Kind::Rip, 4, 8, "48 8b ce e8 ?? ?? ?? ?? eb 8d"};
// (game, dropper, quality, int32* level out, 0, -1, 0) -> the item on the ground or null (0x43fbf0, 1.06b 0x6fccce10)
Entry g_makeItem {"MakeItem", "bossitems", Kind::Code, -18, 0,
                  "48 81 ec 58 01 00 00 48 8b 05 ?? ?? ?? ?? 48 33 c4 48 89 45 40 4c 8b b5 c0 00 00 00"};
Entry g_deleteItem {"DeleteItem", "bossitems", Kind::Rip, 1, 5, "e8 ?? ?? ?? ?? eb 58 48 85 db 74 2e"};  // (game, item), 0x43ec10
// The toolkit's patterns, scanned for here
Entry g_dataTables = d2r::sig::DataTables, g_tcIndexByName = d2r::sig::TcIndexByName, g_tcRecord = d2r::sig::TcRecord,
      g_itemRecord = d2r::sig::ItemRecord, g_itemQuality = d2r::sig::ItemQuality, g_unitSeed = d2r::sig::UnitSeed;
Entry g_padding = d2r::sig::TcRecord;  // moved to the 12 bytes in front of it

constexpr uint32_t Classic = 1;
constexpr int EventGame = 0x00, EventBoss = 0x10;                       // of the quest event; 1.06b +0 and +8
constexpr int ItemCode = 0x80, ItemUberCode = 0x88;                     // of the items record
constexpr uint32_t Blank = 0x20202020, Zero = 0x20202030, Ring = 0x206e6972;  // "    ", "0   ", "rin "

// A base of the list, or a ring where 1.06b has none.
auto RollCode(Game* game, uint32_t* seed, const char* list) noexcept -> uint32_t {
    const uint32_t dataFlag = d2r::DataFlag(game);
    const void* tables = Engine<const void* (*)(uint32_t) noexcept>(g_dataTables)(dataFlag);
    const auto classRecord = Engine<const uint8_t* (*)(uint32_t, uint16_t, int32_t) noexcept>(g_tcRecord);
    int32_t id = Engine<int32_t (*)(const void*, const char*, int32_t) noexcept>(g_tcIndexByName)(
        At<const void*>(tables, d2r::rva::TablesTcNames), list, 0);
    for (int depth = 0; depth < 4; ++depth) {
        const uint8_t* record = id > 0 ? classRecord(dataFlag, static_cast<uint16_t>(id), 0) : nullptr;
        if (record == nullptr) {
            return Ring;
        }
        const auto* share = boss_items::Pick(
            At<const boss_items::Share*>(record, boss_items::ClassShares), At<uint64_t>(record, boss_items::ClassCount),
            static_cast<int32_t>(d2r::RandomBelow(seed, At<uint32_t>(record, boss_items::ClassTotal))));
        if (share == nullptr) {
            return Ring;
        }
        id = share->id;
        if ((share->flags & boss_items::IsClass) == 0) {
            const auto* item = Engine<const uint8_t* (*)(uint32_t, int32_t) noexcept>(g_itemRecord)(dataFlag, id);
            if (item == nullptr) {
                return Ring;
            }
            const uint32_t code = At<uint32_t>(item, ItemCode), uber = At<uint32_t>(item, ItemUberCode);
            const bool upgrade = uber != 0 && uber != Blank && uber != Zero && d2r::RandomBelow(seed, 100) <
                                 boss_items::UpgradePercent(At<uint8_t>(game, d2r::rva::GameDifficulty));
            return upgrade ? uber : code;
        }
    }
    return Ring;
}

void DropBossItem(void*, const void* event, int32_t list) noexcept {
    Game* game = At<Game*>(event, EventGame);
    Unit* boss = At<Unit*>(event, EventBoss);
    const char* name = boss_items::ListName(list);
    if (game == nullptr || boss == nullptr || name == nullptr || d2r::DataFlag(game) != Classic) {
        return;
    }
    uint32_t* seed = Engine<d2r::UnitSeedFn>(g_unitSeed)(boss);
    const int wanted = boss_items::Quality(d2r::RandomBelow(seed, 100));
    const auto setCode = Engine<void (*)(Unit*, uint32_t) noexcept>(g_setCode);
    boss_items::Drop(
        wanted,
        [&] {
            int32_t level = 0;
            setCode(boss, RollCode(game, seed, name));
            return Engine<Unit* (*)(Game*, Unit*, int32_t, int32_t*, void*, int32_t, int32_t) noexcept>(g_makeItem)(
                game, boss, wanted, &level, nullptr, -1, 0);
        },
        [](Unit* item) { return Engine<int32_t (*)(Unit*) noexcept>(g_itemQuality)(item); },
        [&](Unit* item) { Engine<void (*)(Game*, Unit*) noexcept>(g_deleteItem)(game, item); });
    setCode(boss, 0);
}

}  // namespace

void InstallBossItems(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    Entry* const entries[] = {&g_duriel,     &g_mephisto,   &g_diablo,        &g_cowKing,  &g_padding,    &g_setCode,     &g_makeItem,
                              &g_deleteItem, &g_dataTables, &g_tcIndexByName, &g_tcRecord, &g_itemRecord, &g_itemQuality, &g_unitSeed};
    if (!sig_patch::Resolve(context->exeBase, entries, report, size)) {
        return;
    }
    HMODULE self = nullptr;  // the game holds a pointer into this plugin from now on
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&DropBossItem), &self)) {
        std::snprintf(report, size, "failed: the plugin could not be kept loaded; nothing patched");
        return;
    }
    g_padding.name = "way to the plugin";
    g_padding.rva -= 12;
    sig_patch::Site sites[] = {
        {&g_padding, 12, {0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc},
         {0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax,DropBossItem
          0xff, 0xe0}},                        // jmp rax
        {&g_duriel, 5, {0xe8, 0x47, 0x2c, 0xad, 0xff}, {0xe8}},
        {&g_mephisto, 5, {0xe8, 0x36, 0x78, 0xa8, 0xff}, {0xe8}},
        {&g_diablo, 5, {0xe8, 0x9b, 0x17, 0xa9, 0xff}, {0xe8}},
        {&g_cowKing, 5, {0xe8, 0x76, 0x62, 0xa9, 0xff}, {0xe8}},
    };
    const auto target = &DropBossItem;
    std::memcpy(sites[0].bytes + 2, &target, sizeof(target));
    for (auto& site : std::span(sites).subspan(1)) {
        const auto way = static_cast<int32_t>(static_cast<int64_t>(g_padding.rva) - static_cast<int64_t>(site.at->rva) - 5);
        std::memcpy(site.bytes + 1, &way, sizeof(way));
    }
    if (sig_patch::Apply(*context, sites, report, size)) {
        std::snprintf(report, size, "on: a rare, unique or set item from Duriel, Mephisto, Diablo and the Cow King");
    }
}
