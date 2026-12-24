// classic-maps: shared area and event behavior. No parts yet.
#include "parts.h"

#include <cstdio>

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly
namespace {
parts::Part g_parts[] = {
    {"none", false, [](const D2RL::PluginContext*, char* out, size_t size) noexcept { std::snprintf(out, size, "no parts yet"); }},
};
}
#include "entry.h"
