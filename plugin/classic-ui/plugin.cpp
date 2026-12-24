// classic-ui: client presentation and the front end.
#include "parts.h"

void InstallClassicMode(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // classic_mode.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Client | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"classicmode", true, InstallClassicMode},
};
}
#include "entry.h"
