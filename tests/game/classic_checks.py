"""Game checks for Resurrected Classic. Run only in a slot you locked (TESTING.md)."""
import os
import time

import game_ctl
import lod_checks
import menu_layout
from game_checks import check

MOD = "ResurrectedClassic"
PLUGINS = {"classic-rules": ("drcap on",), "classic-maps": (), "classic-ui": ("classicmode on",)}
VERSION_BYTE, CLASS_BYTE, STATUS_BYTE, PLACE_BYTES = 0xF8, 0x18, 0x14, 0x98
CLASSIC, HARDCORE = 1, 0x04
# class -> (the save's class byte, its portrait on the 1920x1080 create screen that patches/010 lays out)
CLASSES = {
    "amazon": (0, (0.312, 0.5)), "sorceress": (1, (0.70, 0.5)), "necromancer": (2, (0.397, 0.5)),
    "paladin": (3, (0.607, 0.5)), "barbarian": (4, (0.5, 0.5)),
}
CREATE_NEW, NAME, CREATE = (0.896, 0.869), (0.5, 0.83), (0.893, 0.932)
NORMAL, NIGHTMARE = (0.5, 0.421), (0.5, 0.482)  # the difficulty dialog
GEAR = ("cap", "qui", "whm", "hbw", "rin", "amu")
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


def section(data: bytes, mark: bytes, size: int) -> bytes:
    at = data.index(mark)
    return data[at:at + size]


def play(ctx, difficulty: tuple[float, float] | None = None) -> None:
    """From character select: enter with the character played last. The dialog shows once Nightmare is open."""
    ctx.game.click(*menu_layout.PLAY)
    if difficulty:
        time.sleep(1.5)
        ctx.shot("difficulty")
        ctx.game.click(*difficulty)
    time.sleep(7)


def full_save(ctx, char: str, hardcore: bool) -> str:
    """A character with items, waypoints and quests keeps them through a restart, and then through Nightmare."""
    fresh(ctx, char)
    create(ctx, char, "barbarian", hardcore)
    play(ctx)
    for line in ("debug_mode 1", "cheat waypoints", "cheat quests", "cheat level 40",
                 *(f"cheat spawn {code},inv 0" for code in GEAR)):
        ctx.game.console(line)
        time.sleep(0.3)
    ctx.shot(f"{char}-geared")
    lod_checks.save_and_exit(ctx, char, char)
    first = lod_checks.read_save(ctx, char)

    ctx.game.stop()
    ctx.ensure_running()
    ctx.require_harness()
    time.sleep(3)
    for difficulty in (NORMAL, NIGHTMARE):
        play(ctx, difficulty)
        ctx.shot(f"{char}-reloaded")
        lod_checks.save_and_exit(ctx, char, char)
        data = lod_checks.read_save(ctx, char)
        assert first[first.index(b"JM"):] == data[data.index(b"JM"):], f"{char}: the items changed"
        for mark, size, what in ((b"Woo!", 10 + 96, "quests"), (b"WS", 8 + 24, "waypoints")):
            assert section(first, mark, size) == section(data, mark, size), f"{char}: Normal {what} changed"
        assert data[VERSION_BYTE] == CLASSIC and bool(data[STATUS_BYTE] & HARDCORE) == hardcore
    assert data[PLACE_BYTES + 1] & 0x80, f"{char}: not in Nightmare ({data[PLACE_BYTES:PLACE_BYTES + 3].hex()})"
    return f"{char}: {len(data)} bytes, {int.from_bytes(data[data.index(b'JM') + 2:][:2], 'little')} items"


@check("classic-save-softcore", tags=["save-sc", "game"])
def save_softcore(ctx):
    """Items, waypoints, quests and Nightmare survive in a Softcore Classic save."""
    return full_save(ctx, "scsave", False)


@check("classic-save-hardcore", tags=["save-hc", "game"])
def save_hardcore(ctx):
    """The same in a Hardcore Classic save."""
    return full_save(ctx, "hcsave", True)
