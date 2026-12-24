// classic-maps: shared area and event behavior.
#include "parts.h"

void InstallCowLock(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // cow_lock.cpp
void InstallPortals(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // portals.cpp
void InstallAtma(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // atma.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"cowlock", true, InstallCowLock},
    {"portals", true, InstallPortals},
    {"atma", true, InstallAtma},
};
}
#include "entry.h"
