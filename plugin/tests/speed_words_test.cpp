// speedwords: the text function comes back on the five stats, and on nothing when an item would still list one of them.
#include "speed_words.cpp"

#include "fake_engine.h"

#include <vector>

namespace {

struct Tables {
    std::vector<uint8_t> rows = std::vector<uint8_t>(383 * speed_words::RowSize);
    std::vector<int16_t> list = {17, 20, 368, 382};
    uint8_t manager[0x1300] = {};

    auto Get() -> const void* {
        for (int16_t stat = 0; stat < 383; ++stat) {
            std::memcpy(&rows[stat * speed_words::RowSize], &stat, sizeof(stat));
        }
        const auto set = [this](int offset, auto value) { std::memcpy(manager + offset, &value, sizeof(value)); };
        set(speed_words::Rows, rows.data());
        set(speed_words::RowCount, uint64_t {383});
        set(speed_words::List, list.data());
        set(speed_words::ListSize, static_cast<uint64_t>(list.size()));
        return manager;
    }
    auto Written() const -> std::vector<int> {
        std::vector<int> stats;
        for (int stat = 0; stat < 383; ++stat) {
            if (rows[stat * speed_words::RowSize + speed_words::RowTextFunction] == speed_words::TextFunction) {
                stats.push_back(stat);
            }
        }
        return stats;
    }
};
Tables g_classic, g_other;

auto TablesOf(uint32_t dataFlag) -> const void* { return dataFlag == 1 ? g_classic.Get() : dataFlag == 2 ? g_other.Get() : nullptr; }

}  // namespace

int main() {
    int failed = 0;
    const auto check = [&failed](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failed;
        }
    };
    char report[200] = "on";
    speed_words::g_report = report;
    speed_words::g_reportSize = sizeof(report);
    fake_engine::Set(d2r::rva::DataTables, TablesOf);

    speed_words::OnTables(nullptr, nullptr, nullptr);
    const std::vector<int> speeds = {93, 96, 99, 102, 105};
    check(g_classic.Written() == speeds && g_other.Written() == speeds, "only the five stats get the text function, in all tables");
    check(std::strcmp(report, "on") == 0, "the part stays on");

    g_classic = {};
    g_classic.list.push_back(105);  // D2R's own table, or a loader that lists by another rule
    speed_words::OnTables(nullptr, nullptr, nullptr);
    check(g_classic.Written().empty(), "a listed stat: nothing is written");
    check(std::strncmp(report, "failed:", 7) == 0, "and the part says failed");
    return failed;
}
