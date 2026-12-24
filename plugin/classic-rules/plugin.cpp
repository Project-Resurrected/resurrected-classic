// classic-rules: 1.06b rules the tables cannot carry. Shared: host and client must run the same one.
#include "parts.h"

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dr_cap.cpp
void InstallChampionDamage(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // champion_damage.cpp
void InstallEnchanted(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // enchanted.cpp
void InstallFireBurst(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // fire_burst.cpp
void InstallDollBurst(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // doll_burst.cpp
void InstallBossDeath(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // boss_death.cpp
void InstallHitRecovery(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // hit_recovery.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"drcap", true, InstallDrCap},
    {"championdamage", true, InstallChampionDamage},
    {"enchanted", true, InstallEnchanted},
    {"fireburst", true, InstallFireBurst},
    {"dollburst", true, InstallDollBurst},
    {"bossdeath", true, InstallBossDeath},
    {"hitrecovery", true, InstallHitRecovery},
};
}
#include "entry.h"
