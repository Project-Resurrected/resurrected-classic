// speedwords: an item names its speed bonuses in words, "Fast Cast Rate", and shows no number, as in 1.06b.
//
// The words are lines of stats of their own. D2R's five stats with the real bonus have no text function in the table
// (merge/ports/speed_words.py), so the list of stats an item can show leaves them out: D2R's loop (0x31f0fd) and the one
// D2RLoader has put in its place (called at 0x31f0c1) both test that byte, and all item texts walk the list.
// The advanced stats page does not use the list. It hands the table's row to the line writer (0x2d6520), which reads the byte
// each time. So this part puts D2R's text function back once the tables are loaded and the lists are made. Without the
// part, items still show words only, but those five lines of the page are empty.
#include "d2r.h"
#include "log.h"

#include <D2RLPlugin/api.h>
#include "byte_patch.h"

#include <algorithm>

namespace speed_words {

constexpr int16_t Stats[] = {93, 96, 99, 102, 105};  // attack, run/walk, hit recovery, block, cast
constexpr uint8_t TextFunction = 19;                 // D2R's own cell
constexpr int Rows = 0x1258, RowCount = 0x1260, List = 0x1278, ListSize = 0x1280;  // in the game's tables
constexpr int RowSize = 0x144, RowTextFunction = 0x32;

// Places the page depends on: its call of 0x2d97e0, that function's call of the line writer, and the read of the byte.
struct Site {
    uint64_t rva;
    uint8_t code[5];
};
constexpr Site Sites[] = {{0x14eb2c3, {0xe8, 0x18, 0xe5, 0xde, 0xfe}},
                          {0x2d98ba, {0xe8, 0x61, 0xcc, 0xff, 0xff}},
                          {0x2d654d, {0x0f, 0xb6, 0x7a, 0x32, 0x48}}};

char* g_report = nullptr;
size_t g_reportSize = 0;

// False, and nothing written, when an item would still show one of the five stats.
auto Restore(const void* tables) noexcept -> bool {
    using d2r::At;
    uint8_t* const rows = At<uint8_t*>(tables, Rows);
    const int16_t* const list = At<const int16_t*>(tables, List);
    const int16_t* const end = list + At<uint64_t>(tables, ListSize);
    for (const int16_t stat : Stats) {
        if (list == end || At<uint64_t>(tables, RowCount) <= static_cast<uint64_t>(stat) ||
            At<int16_t>(rows, stat * RowSize) != stat || std::find(list, end, stat) != end) {
            return false;
        }
    }
    for (const int16_t stat : Stats) {
        rows[stat * RowSize + RowTextFunction] = TextFunction;
    }
    return true;
}

void __cdecl OnTables(const D2RL::PluginContext*, const D2RL::Lifecycle::DataTablesLoadedEvent*, void*) noexcept {
    for (uint32_t dataFlag = 1; dataFlag <= 3; ++dataFlag) {  // Classic, and the two kinds of game this mod does not make
        const void* tables = d2r::Engine<const void* (*)(uint32_t) noexcept>(d2r::rva::DataTables)(dataFlag);
        if (tables != nullptr && d2r::At<const void*>(tables, Rows) != nullptr && !Restore(tables)) {
            std::snprintf(g_report, g_reportSize, "failed: items still list a speed stat with a number (tables %u)", dataFlag);
            plog::Error("speedwords %s", g_report);
            return;
        }
    }
}

}  // namespace speed_words

void InstallSpeedWords(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace speed_words;
    for (const Site& site : Sites) {
        if (!context->CheckExpectedBytes(site.rva, site.code, sizeof(site.code)) ||
            byte_patch::ReplacedByLoader(reinterpret_cast<const uint8_t*>(context->exeBase), site.rva)) {
            std::snprintf(report, size, "failed: 0x%llx (advanced stats) is not the expected code; its speed lines stay empty",
                          static_cast<unsigned long long>(site.rva));
            return;
        }
    }
    g_report = report;
    g_reportSize = size;
    const D2RL::LifecycleService* lifecycle = nullptr;
    const D2RL::Lifecycle::DataTablesLoadedListener listener = {D2RL::Lifecycle::DataTablesLoadedListenerSize, 0, OnTables, nullptr};
    D2RL::Lifecycle::ListenerHandle handle = D2RL::Lifecycle::InvalidHandle;
    if (context->QueryService(&lifecycle) != D2RL::ServiceQueryResult::Success ||
        !D2RL::HasLifecycleServiceField(lifecycle, D2RL::LifecycleServiceRequiredSize) ||
        lifecycle->registerDataTablesLoadedListener(context, &listener, &handle) != D2RL::Lifecycle::Result::Success) {
        std::snprintf(report, size, "failed: no event for loaded tables; the speed lines of the advanced stats stay empty");
        return;
    }
    std::snprintf(report, size, "on: speed bonuses on items in words, in numbers on the advanced stats page");
}
