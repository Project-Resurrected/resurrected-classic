// The names the page's widgets have in aa-settings-host/lootfilterhd.json, and the page's own two controls.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace settings_rows {

inline constexpr char PanelId[] = "LootFilter";
inline constexpr char Panel[] = "aa-settings-host/LootFilter";
inline constexpr char FilterPlugin[] = "loot-filter";

// A click on a row's button sends PanelManager:OpenPanel:<ClickPrefix><plugin>/<key>.
inline constexpr std::string_view ClickPrefix = "aa-settings-host/";
// The page's own: they work on the profile row, whose first option is "off".
inline constexpr char Power[] = "loot-filter/power";
inline constexpr char Reload[] = "loot-filter/reload";

inline auto RowName(const std::string& plugin, const std::string& key) -> std::string { return plugin + "/" + key; }

// The tick over a checkbox: shown when the value is on.
inline auto TickWidget(const std::string& row) -> std::string { return row + ":on"; }

// D2R's search for a widget reads "/" as a step down the tree.
inline auto DropdownWidget(std::string row) -> std::string {
    row[row.find('/')] = ':';
    return row;
}

// The option that turns the filter on: the last one used, else the first there is; 0 when there is none.
// shortcut: "last" is forgotten when the game closes, as the filter's settings keep no profile while it is off.
inline auto TurnOn(const std::vector<std::string>& options, const std::string& last) -> int32_t {
    for (size_t i = 1; i < options.size(); ++i) {
        if (options[i] == last) {
            return static_cast<int32_t>(i);
        }
    }
    return options.size() > 1 ? 1 : 0;
}

}  // namespace settings_rows
