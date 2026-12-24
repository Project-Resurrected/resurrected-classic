// classic-rules: 1.06b rules the tables cannot carry. Shared: host and client must run the same one.
#include "parts.h"

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dr_cap.cpp
void InstallLightningMastery(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // lightning_mastery.cpp
void InstallFreezingArrow(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // freezing_arrow.cpp
void InstallIronMaidenMerc(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // iron_maiden_merc.cpp
void InstallMonsterBolts(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_bolts.cpp
void InstallMultishot(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // multishot.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"drcap", true, InstallDrCap},
    {"ltngmastery", true, InstallLightningMastery},
    {"mercmaiden", true, InstallIronMaidenMerc},
    {"monsterbolts", true, InstallMonsterBolts},
    {"freezearrow", true, InstallFreezingArrow},
    {"multishot", true, InstallMultishot},
};
}
#include "entry.h"
