// classic-rules: 1.06b rules the tables cannot carry. Shared: host and client must run the same one.
#include "parts.h"

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dr_cap.cpp
void InstallBaseDamage(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // base_damage.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"drcap", true, InstallDrCap},
    {"basedamage", true, InstallBaseDamage},
};
}
#include "entry.h"
