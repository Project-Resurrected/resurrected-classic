// The monster AI parts: one word in classic-rules-off.txt per monster.
#pragma once

#include "parts.h"

#define AI_PART(name) void name(const D2RL::PluginContext* context, char* report, size_t size) noexcept
AI_PART(InstallAiMephisto);
AI_PART(InstallAiOblivionKnight);
AI_PART(InstallAiFetishShaman);
AI_PART(InstallAiPet);
AI_PART(InstallAiBat);
AI_PART(InstallAiSandRaider);
AI_PART(InstallAiFallenShaman);
AI_PART(InstallAiPantherWoman);
AI_PART(InstallAiClawViper);
AI_PART(InstallAiVampire);
AI_PART(InstallAiFetish);
AI_PART(InstallAiBrute);
AI_PART(InstallAiThornHulk);
AI_PART(InstallAiBlunderbore);
AI_PART(InstallAiMaggotYoung);
AI_PART(InstallAiSpider);
AI_PART(InstallAiVulture);
AI_PART(InstallAiGreaterMummy);
AI_PART(InstallAiZealot);
AI_PART(InstallAiMaggotQueen);
AI_PART(InstallAiWaterWatcher);
AI_PART(InstallAiSkeletonMage);
AI_PART(InstallAiPantherJavelin);
AI_PART(InstallAiFingerMage);
AI_PART(InstallAiFrog);
AI_PART(InstallAiRegurgitator);
AI_PART(InstallAiZakarumPriest);
AI_PART(InstallAiHighCouncil);
AI_PART(InstallAiSummoner);
AI_PART(InstallAiArrowTrap);
AI_PART(InstallAiEvilHole);
AI_PART(InstallAiFallen);
AI_PART(InstallAiGloam);
AI_PART(InstallAiCorruptArcher);
AI_PART(InstallAiDiablo);
#undef AI_PART

#define AI_PARTS \
    {"ai-mephisto", true, InstallAiMephisto}, \
    {"ai-oblivion-knight", true, InstallAiOblivionKnight}, \
    {"ai-fetish-shaman", true, InstallAiFetishShaman}, \
    {"ai-pet", true, InstallAiPet}, \
    {"ai-bat", true, InstallAiBat}, \
    {"ai-sand-raider", true, InstallAiSandRaider}, \
    {"ai-fallen-shaman", true, InstallAiFallenShaman}, \
    {"ai-panther-woman", true, InstallAiPantherWoman}, \
    {"ai-claw-viper", true, InstallAiClawViper}, \
    {"ai-vampire", true, InstallAiVampire}, \
    {"ai-fetish", true, InstallAiFetish}, \
    {"ai-brute", true, InstallAiBrute}, \
    {"ai-thorn-hulk", true, InstallAiThornHulk}, \
    {"ai-blunderbore", true, InstallAiBlunderbore}, \
    {"ai-maggot-young", true, InstallAiMaggotYoung}, \
    {"ai-spider", true, InstallAiSpider}, \
    {"ai-vulture", true, InstallAiVulture}, \
    {"ai-greater-mummy", true, InstallAiGreaterMummy}, \
    {"ai-zealot", true, InstallAiZealot}, \
    {"ai-maggot-queen", true, InstallAiMaggotQueen}, \
    {"ai-water-watcher", true, InstallAiWaterWatcher}, \
    {"ai-skeleton-mage", true, InstallAiSkeletonMage}, \
    {"ai-panther-javelin", true, InstallAiPantherJavelin}, \
    {"ai-finger-mage", true, InstallAiFingerMage}, \
    {"ai-frog", true, InstallAiFrog}, \
    {"ai-regurgitator", true, InstallAiRegurgitator}, \
    {"ai-zakarum-priest", true, InstallAiZakarumPriest}, \
    {"ai-high-council", true, InstallAiHighCouncil}, \
    {"ai-summoner", true, InstallAiSummoner}, \
    {"ai-arrow-trap", true, InstallAiArrowTrap}, \
    {"ai-evil-hole", true, InstallAiEvilHole}, \
    {"ai-fallen", true, InstallAiFallen}, \
    {"ai-gloam", true, InstallAiGloam}, \
    {"ai-corrupt-archer", true, InstallAiCorruptArcher}, \
    {"ai-diablo", true, InstallAiDiablo},
