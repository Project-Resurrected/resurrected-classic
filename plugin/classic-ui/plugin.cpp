// classic-ui: client presentation and the front end.
#include "parts.h"

void InstallClassicMode(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // classic_mode.cpp
void InstallRespec(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // respec.cpp
void InstallSpeedWords(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // speed_words.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Client | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"classicmode", true, InstallClassicMode},
    {"respec", true, InstallRespec},
    {"speedwords", true, InstallSpeedWords},
};
}
#include "entry.h"
