// aa-settings-host: the page behind Esc > Loot Filter. The loot filter looks for a plugin of this name.
#include "parts.h"

void InstallHost(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // host.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Client | D2RL::PluginFlags::ModScopedOnly
#define CLASSIC_ANY_MOD "The loot filter's settings page."  // the other Resurrected mods can ship this build as it is
namespace {
parts::Part g_parts[] = {
    {"filterpage", true, InstallHost},
};
}
#include "entry.h"
