// The rows of the loot filter's page: names, and that the layout has a widget for each control.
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
    std::ifstream file(PAGE_LAYOUT);
    const std::string layout {std::istreambuf_iterator<char>(file), {}};
    const auto has = [&](const std::string& text) { check(layout.find("\"" + text + "\"") != std::string::npos, text); };
    has(Panel);
    has(DropdownWidget("loot-filter/loot-filter_selected_filter"));
    const std::string click = "PanelManager:OpenPanel:" + std::string(ClickPrefix);
    for (const char* key : {"minimap_icons", "light_beams", "light_glows", "drop_sounds", "drop_sound_3d_attenuation",
                            "auto_show_items_on_join", "alt_pickup_override", "auto_reload"}) {
        const std::string row = RowName(FilterPlugin, std::string("loot-filter_") + key);
        has(TickWidget(row));
        has(click + row);
    }
    if (failed == 0) {
        std::printf("settings_rows_test ok\n");
    }
    return failed;
}
