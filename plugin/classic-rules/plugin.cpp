// classic-rules: 1.06b rules the tables cannot carry. Shared: host and client must run the same one.
#include "parts.h"

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dr_cap.cpp
void InstallMonsterResist(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_resist.cpp
void InstallMonsterElement(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_element.cpp
void InstallMonsterPlayers(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_players.cpp
void InstallNoPlayersCommand(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // no_players_command.cpp
void InstallPartyExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // party_exp.cpp
void InstallLowLevelExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // low_level_exp.cpp
void InstallCorpseExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // corpse_exp.cpp
void InstallMercLevel(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // merc_level.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"drcap", true, InstallDrCap},
    {"monresist", true, InstallMonsterResist},
    {"monelem", true, InstallMonsterElement},
    {"monplayers", true, InstallMonsterPlayers},
    {"noplayers", true, InstallNoPlayersCommand},
    {"partyexp", true, InstallPartyExp},
    {"lowexp", true, InstallLowLevelExp},
    {"corpseexp", true, InstallCorpseExp},
    {"merclevel", true, InstallMercLevel},
};
}
#include "entry.h"
