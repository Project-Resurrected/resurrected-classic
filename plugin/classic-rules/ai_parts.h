// The monster AI parts: one word in classic-rules-off.txt per monster.
#pragma once

#include "parts.h"

#define AI_PART(name) void name(const D2RL::PluginContext* context, char* report, size_t size) noexcept
AI_PART(InstallAiMephisto);
AI_PART(InstallAiOblivionKnight);
AI_PART(InstallAiFetishShaman);
AI_PART(InstallAiPet);
AI_PART(InstallAiBat);
#undef AI_PART

#define AI_PARTS \
    {"ai-mephisto", true, InstallAiMephisto}, \
    {"ai-oblivion-knight", true, InstallAiOblivionKnight}, \
    {"ai-fetish-shaman", true, InstallAiFetishShaman}, \
    {"ai-pet", true, InstallAiPet}, \
    {"ai-bat", true, InstallAiBat},
