// classic-rules: 1.06b rules the tables cannot carry. Shared: host and client must run the same one.
#include "parts.h"

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dr_cap.cpp
void InstallSpeed(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // speed.cpp
void InstallDualWield(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dual_wield.cpp
void InstallAttackRating(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // attack_rating.cpp
void InstallBlock(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // block.cpp
void InstallCrushingBlow(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // melee_hit.cpp
void InstallOpenWounds(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // melee_hit.cpp
void InstallColdMastery(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // cold_mastery.cpp
void InstallAbsorbOrder(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // absorb_order.cpp
void InstallConviction(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // conviction.cpp
void InstallBlockLock(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // block_lock.cpp
void InstallWhirlwind(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // whirlwind.cpp
void InstallSequences(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // sequences.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"drcap", true, InstallDrCap},
    {"speed", true, InstallSpeed},
    {"dualwield", true, InstallDualWield},
    {"attackrating", true, InstallAttackRating},
    {"block", true, InstallBlock},
    {"crushblow", true, InstallCrushingBlow},
    {"openwounds", true, InstallOpenWounds},
    {"coldmastery", true, InstallColdMastery},
    {"absorborder", true, InstallAbsorbOrder},
    {"conviction", true, InstallConviction},
    {"blocklock", true, InstallBlockLock},
    {"whirlwind", true, InstallWhirlwind},
    {"sequences", true, InstallSequences},
};
}
#include "entry.h"
