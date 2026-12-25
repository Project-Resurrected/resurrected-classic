// The names the page's widgets have in aa-settings-host/lootfilterhd.json.
#pragma once

#include <string>
#include <string_view>

namespace settings_rows {

inline constexpr char PanelId[] = "LootFilter";
inline constexpr char Panel[] = "aa-settings-host/LootFilter";
inline constexpr char FirstRow[] = "loot-filter:loot-filter_selected_filter";
inline constexpr char FilterPlugin[] = "loot-filter";

// A click on a row's button sends PanelManager:OpenPanel:<ClickPrefix><plugin>/<key>.
inline constexpr std::string_view ClickPrefix = "aa-settings-host/";

inline auto RowName(const std::string& plugin, const std::string& key) -> std::string { return plugin + "/" + key; }

// The tick over a checkbox: shown when the value is on.
inline auto TickWidget(const std::string& row) -> std::string { return row + ":on"; }

// D2R's search for a widget reads "/" as a step down the tree.
inline auto DropdownWidget(std::string row) -> std::string {
    row[row.find('/')] = ':';
    return row;
}

}  // namespace settings_rows
