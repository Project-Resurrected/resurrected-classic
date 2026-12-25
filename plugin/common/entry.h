// Plugin lifecycle, compiled separately into each DLL. plugin.cpp defines CLASSIC_PLUGIN_FLAGS and g_parts first, and
// CLASSIC_ANY_MOD, its description, for a plugin that is not only for this mod.
// "<plugin>-off.txt" beside the plugin's config leaves parts out by their word.
#pragma once
#include <D2RLPlugin/api.h>
#include "build_guard.h"
#include "crash_guard.h"
#include "d2r.h"
#include "log.h"
#include "off_switch.h"
#include "parts.h"
#include <cstring>
#include <iterator>

namespace {
const D2RL::PluginContext* g_context = nullptr;
constexpr D2RL::PluginInfo Info {
    .infoSize = D2RL::PluginInfoSize,
    .abiVersion = D2RL_PLUGIN_ABI_VERSION,
    .id = CLASSIC_PLUGIN_NAME,
    .name = CLASSIC_PLUGIN_NAME,
    .version = CLASSIC_PLUGIN_VERSION,
#ifdef CLASSIC_ANY_MOD
    .author = "Project Resurrected",
    .description = CLASSIC_ANY_MOD,
#else
    .author = "Resurrected Classic",
    .description = "Diablo II 1.06b rules for Resurrected Classic.",
#endif
    .flags = CLASSIC_PLUGIN_FLAGS,
};
auto Status(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept
    -> D2RL::ConsoleCommandResult {
    if (command == nullptr || command->plugin == nullptr || g_context == nullptr) {
        return D2RL::ConsoleCommandResult::Failed;
    }
    parts::WriteStatus(g_parts, std::size(g_parts), command);
    return D2RL::ConsoleCommandResult::Handled;
}
}
D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* { return &Info; }
D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
    if (context == nullptr || context->activeMod == nullptr) {
        return false;
    }
#ifndef CLASSIC_ANY_MOD
    if (std::strcmp(context->activeMod, "ResurrectedClassic") != 0) {
        return false;
    }
#endif
    g_context = context;
    plog::Init(context, CLASSIC_PLUGIN_NAME);
    crash_guard::Install(CLASSIC_PLUGIN_VERSION, context->exeBase);
    off_switch::Read(context->pluginConfigPath);
    const bool imageOk = d2r::Bind(context->exeBase);
    char image[200];
    build_guard::Describe(image, sizeof(image),
        build_guard::ImageStamp(static_cast<uintptr_t>(context->exeBase)), D2RL::GetBuildVersion(context));
    plog::Info("%s loaded (mod %s, %s)", CLASSIC_PLUGIN_VERSION, context->activeMod, image);
    parts::InstallAll(g_parts, std::size(g_parts), context, CLASSIC_PLUGIN_NAME, imageOk);
    if (!context->RegisterConsoleCommand(CLASSIC_PLUGIN_NAME, Status, "The state of this plugin's parts.")) {
        crash_guard::Remove();
        g_context = nullptr;
        return false;
    }
    return true;
}
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {
    crash_guard::Remove();
    g_context = nullptr;
}

