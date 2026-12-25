// classic-rules: 1.06b rules the tables cannot carry. Shared: host and client must run the same one.
#include "ai_parts.h"
#include "parts.h"

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dr_cap.cpp
void InstallMonsterBase(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_base.cpp
void InstallMonsterResist(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_resist.cpp
void InstallMonsterElement(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_element.cpp
void InstallMonsterPlayers(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_players.cpp
void InstallMinions(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // minions.cpp
void InstallNoPlayersCommand(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // no_players_command.cpp
void InstallPartyExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // party_exp.cpp
void InstallLowLevelExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // low_level_exp.cpp
void InstallCorpseExp(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // corpse_exp.cpp
void InstallMercLevel(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // merc_level.cpp
void InstallSpeed(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // speed.cpp
void InstallMoveSpeed(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // move_speed.cpp
void InstallCharge(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // charge.cpp
void InstallStashGold(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // stash_gold.cpp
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
void InstallBaseDamage(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // base_damage.cpp
void InstallGambling(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // gambling.cpp
void InstallVendorStock(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // vendor_stock.cpp
void InstallWornPrice(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // worn_price.cpp
void InstallItemRolls(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // item_rolls.cpp
void InstallItemQuality(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // item_quality.cpp
void InstallDropChance(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // drop_chance.cpp
void InstallChests(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // chests.cpp
void InstallChampionDamage(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // champion_damage.cpp
void InstallEnchanted(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // enchanted.cpp
void InstallFireBurst(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // fire_burst.cpp
void InstallDollBurst(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // doll_burst.cpp
void InstallBossDeath(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // boss_death.cpp
void InstallHitRecovery(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // hit_recovery.cpp
void InstallAuraMana(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // aura_mana.cpp
void InstallAuraLength(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // aura_length.cpp
void InstallLightningMastery(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // lightning_mastery.cpp
void InstallFreezingArrow(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // freezing_arrow.cpp
void InstallIronMaidenMerc(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // iron_maiden_merc.cpp
void InstallMonsterBolts(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // monster_bolts.cpp
void InstallMultishot(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // multishot.cpp
void InstallThrowingDrops(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // throwing_drops.cpp
void InstallBossItems(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // boss_items.cpp
void InstallPetStats(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // pet_stats.cpp
void InstallMeleeDamage(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // melee_damage.cpp
void InstallFlatReduction(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // flat_reduction.cpp
void InstallCasterMinions(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // caster_minions.cpp
void InstallExtraFast(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // extra_fast.cpp
void InstallTeleportElite(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // teleport_elite.cpp
void InstallMagicResistant(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // magic_resistant.cpp
void InstallStunResist(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // stun_resist.cpp
void InstallModifierChain(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // modifier_chain.cpp
void InstallAuraEnchanted(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // aura_enchanted.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"drcap", true, InstallDrCap},
    {"monbase", true, InstallMonsterBase},
    {"monresist", true, InstallMonsterResist},
    {"monelem", true, InstallMonsterElement},
    {"monplayers", true, InstallMonsterPlayers},
    {"minions", true, InstallMinions},
    {"noplayers", true, InstallNoPlayersCommand},
    {"partyexp", true, InstallPartyExp},
    {"lowexp", true, InstallLowLevelExp},
    {"corpseexp", true, InstallCorpseExp},
    {"merclevel", true, InstallMercLevel},
    {"speed", true, InstallSpeed},
    {"movespeed", true, InstallMoveSpeed},
    {"charge", true, InstallCharge},
    {"stashgold", true, InstallStashGold},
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
    {"basedamage", true, InstallBaseDamage},
    {"gambling", true, InstallGambling},
    {"vendorstock", true, InstallVendorStock},
    {"wornprice", true, InstallWornPrice},
    {"itemrolls", true, InstallItemRolls},
    {"itemquality", true, InstallItemQuality},
    {"dropchance", true, InstallDropChance},
    AI_PARTS
    {"chests", true, InstallChests},
    {"championdamage", true, InstallChampionDamage},
    {"enchanted", true, InstallEnchanted},
    {"fireburst", true, InstallFireBurst},
    {"dollburst", true, InstallDollBurst},
    {"bossdeath", true, InstallBossDeath},
    {"hitrecovery", true, InstallHitRecovery},
    {"ltngmastery", true, InstallLightningMastery},
    {"auramana", true, InstallAuraMana},
    {"auralength", true, InstallAuraLength},
    {"mercmaiden", true, InstallIronMaidenMerc},
    {"monsterbolts", true, InstallMonsterBolts},
    {"freezearrow", true, InstallFreezingArrow},
    {"multishot", true, InstallMultishot},
    {"throwingdrops", true, InstallThrowingDrops},
    {"bossitems", true, InstallBossItems},
    {"petstats", true, InstallPetStats},
    {"meleedamage", true, InstallMeleeDamage},
    {"flatreduction", true, InstallFlatReduction},
    {"castermin", true, InstallCasterMinions},
    {"extrafast", true, InstallExtraFast},
    {"elitetele", true, InstallTeleportElite},
    {"magicres", true, InstallMagicResistant},
    {"stunresist", true, InstallStunResist},
    {"modifierchain", true, InstallModifierChain},
    {"auraenchanted", true, InstallAuraEnchanted},
};
}
#include "entry.h"
