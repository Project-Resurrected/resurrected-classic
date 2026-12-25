"""Game checks for Resurrected Classic. Run only in a slot you locked (TESTING.md)."""
import os
import time

import game_ctl
import lod_checks
from game_checks import check

MOD = "ResurrectedClassic"
RULES = ("drcap", "monbase", "monresist", "monelem", "monplayers", "minions", "noplayers", "partyexp", "lowexp", "corpseexp",
         "merclevel", "speed", "dualwield", "attackrating", "block", "crushblow", "openwounds", "coldmastery", "absorborder",
         "conviction", "blocklock", "whirlwind", "sequences", "basedamage", "gambling", "vendorstock", "wornprice",
         "itemrolls", "itemquality", "dropchance",
         "ai-mephisto", "ai-oblivion-knight", "ai-fetish-shaman", "ai-pet", "ai-bat", "ai-sand-raider", "ai-fallen-shaman",
         "ai-panther-woman", "ai-claw-viper", "ai-vampire", "ai-fetish", "ai-brute", "ai-thorn-hulk", "ai-blunderbore",
         "ai-maggot-young", "ai-spider", "ai-vulture", "ai-greater-mummy", "ai-zealot", "ai-maggot-queen",
         "ai-water-watcher", "ai-skeleton-mage", "ai-panther-javelin", "ai-finger-mage", "ai-frog", "ai-regurgitator",
         "ai-zakarum-priest", "ai-high-council", "ai-summoner", "ai-arrow-trap", "ai-evil-hole", "ai-fallen", "ai-gloam",
         "ai-corrupt-archer", "ai-diablo", "chests",
         "championdamage", "enchanted", "fireburst", "dollburst", "bossdeath", "hitrecovery",
         "ltngmastery", "mercmaiden", "monsterbolts", "freezearrow", "multishot", "auramana", "auralength",
         "throwingdrops", "bossitems", "petstats", "meleedamage", "flatreduction", "castermin", "extrafast", "elitetele",
         "magicres", "stunresist", "modifierchain", "auraenchanted")
PLUGINS = {
    "classic-rules": tuple(f"{part} on" for part in RULES),
    "classic-maps": ("cowlock on", "portals on", "atma on"),
    "classic-ui": ("classicmode on", "respec on", "speedwords on"),
    "aa-settings-host": ("filterpage on",),
}
VERSION_BYTE, CLASS_BYTE, STATUS_BYTE = 0xF8, 0x18, 0x14
CLASSIC, HARDCORE = 1, 0x04
# class -> (the save's class byte, its portrait on the 1920x1080 create screen that patches/010 lays out)
CLASSES = {
    "amazon": (0, (0.312, 0.5)), "sorceress": (1, (0.70, 0.5)), "necromancer": (2, (0.397, 0.5)),
    "paladin": (3, (0.607, 0.5)), "barbarian": (4, (0.5, 0.5)),
}
CREATE_NEW, NAME, CREATE = (0.896, 0.869), (0.5, 0.83), (0.893, 0.932)
HARDCORE_BOX, WARNING_OK = (0.5, 0.885), (0.427, 0.537)


@check("classic-plugins-loaded", tags=["classic", "game"])
def plugins_loaded(ctx):
    return "; ".join(lod_checks.assert_plugin_loaded(ctx, name, MOD, expect=expect, scope="mod")
                     for name, expect in PLUGINS.items())


def create(ctx, char: str, class_name: str, hardcore: bool = False) -> bytes:
    """From character select: make a character, enter the game, save and exit. Returns the save."""
    class_id, portrait = CLASSES[class_name]
    ctx.game.click(*CREATE_NEW)
    time.sleep(2)
    ctx.game.click(*portrait)
    time.sleep(1)
    if hardcore:
        ctx.game.click(*HARDCORE_BOX)
        time.sleep(1)
    ctx.game.click(*NAME)
    for letter in char:
        ctx.game.key(letter)
    ctx.shot(f"{char}-create")
    ctx.game.click(*CREATE)
    path = lod_checks.save_path(ctx, char)
    if hardcore:
        time.sleep(1)
        ctx.shot(f"{char}-warning")
        ctx.game.click(*WARNING_OK)
    game_ctl.wait_for(lambda: os.path.isfile(path), 30, 0.5, f"{char}.d2s created")
    time.sleep(6)  # entering the game
    ctx.shot(f"{char}-game")
    lod_checks.save_and_exit(ctx, char, char)
    data = lod_checks.read_save(ctx, char)
    assert data[CLASS_BYTE] == class_id, f"{char}: class byte {data[CLASS_BYTE]}, not {class_id}"
    assert data[VERSION_BYTE] == CLASSIC, f"{char}: version byte {data[VERSION_BYTE]}, not Classic"
    assert bool(data[STATUS_BYTE] & HARDCORE) == hardcore, f"{char}: status byte {data[STATUS_BYTE]:#x}"
    return data


def fresh(ctx, *chars: str) -> None:
    ctx.game.stop()  # character select caches the list
    for char in chars:
        lod_checks.delete_character(ctx, char)
    ctx.ensure_running()
    ctx.require_harness()
    time.sleep(3)


@check("classic-create-a", tags=["create-a", "game"])
def create_a(ctx):
    """Amazon, Necromancer and Barbarian are made as Classic characters and saved."""
    fresh(ctx, "amatest", "nectest", "bartest")
    return ", ".join(f"{c} {len(create(ctx, n, c))} bytes" for n, c in
                     (("amatest", "amazon"), ("nectest", "necromancer"), ("bartest", "barbarian")))


@check("classic-create-b", tags=["create-b", "game"])
def create_b(ctx):
    """Paladin and Sorceress are made as Classic characters and saved."""
    fresh(ctx, "paltest", "sortest")
    return ", ".join(f"{c} {len(create(ctx, n, c))} bytes" for n, c in (("paltest", "paladin"), ("sortest", "sorceress")))


@check("classic-create-hardcore", tags=["create-hc", "game"])
def create_hardcore(ctx):
    """A Hardcore Barbarian is made as a Classic character and saved."""
    fresh(ctx, "hardtest")
    return f"{len(create(ctx, 'hardtest', 'barbarian', hardcore=True))} bytes"
