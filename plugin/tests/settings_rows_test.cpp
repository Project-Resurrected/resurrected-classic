// The rows of the loot filter's page: names, the on/off box, and that the layout has a widget for each control.
#include "../settings-host/rows.h"

#include <cstdio>
#include <fstream>
#include <iterator>

int main() {
    using namespace settings_rows;
    int failed = 0;
    const auto check = [&](bool ok, const std::string& what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what.c_str());
            ++failed;
        }
    };
    const std::vector<std::string> options = {"None (Off)", "Classic", "Mine"};
    check(TurnOn(options, "Mine") == 2, "on brings the last profile back");
    check(TurnOn(options, "") == 1 && TurnOn(options, "deleted") == 1, "without one, the first");
    check(TurnOn({"None (Off)"}, "Mine") == 0, "no filter file: stays off");

    std::ifstream file(PAGE_LAYOUT);
    const std::string layout {std::istreambuf_iterator<char>(file), {}};
    const auto has = [&](const std::string& text) { check(layout.find("\"" + text + "\"") != std::string::npos, text); };
    has(Panel);
    has(DropdownWidget("loot-filter/loot-filter_selected_filter"));
    has(TickWidget(Power));
    const std::string click = "PanelManager:OpenPanel:" + std::string(ClickPrefix);
    has(click + Power);
    has(click + Reload);
    for (const char* key : {"auto_show_items_on_join", "alt_pickup_override", "auto_reload"}) {
        const std::string row = RowName(FilterPlugin, std::string("loot-filter_") + key);
        has(TickWidget(row));
        has(click + row);
    }
    // Loader 1.3.1 cannot draw these.
    check(layout.find("light_") == std::string::npos, "no light beams or glows on the page");
    if (failed == 0) {
        std::printf("settings_rows_test ok\n");
    }
    return failed;
}
