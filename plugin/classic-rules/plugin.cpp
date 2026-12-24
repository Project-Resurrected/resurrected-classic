// classic-rules: 1.06b rules the tables cannot carry. Shared: host and client must run the same one.
#include "parts.h"

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dr_cap.cpp
void InstallItemRolls(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // item_rolls.cpp
void InstallItemQuality(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // item_quality.cpp
void InstallDropChance(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // drop_chance.cpp
void InstallChests(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // chests.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"drcap", true, InstallDrCap},
    {"itemrolls", true, InstallItemRolls},
    {"itemquality", true, InstallItemQuality},
    {"dropchance", true, InstallDropChance},
    {"chests", true, InstallChests},
};
}
#include "entry.h"
