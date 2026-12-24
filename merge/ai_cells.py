"""The monstats cells D2R's monster AI reads, aip1 to aip8, for a monster to think as in 1.06b.

`p[1]` to `p[5]` are the row's AIParam1 to 5, `d` is 0, 1, 2 for Normal, Nightmare and Hell. The numbers come from 1.06b's
thinks (D2Game, the address beside each); the `ai-*` parts of #17 rely on the same cells.
None, and any aip not listed, stays D2R's: an `ai-*` part replaces the think that reads it, or no think reads it. The cells that
D2R's own thinks read are listed in tests/test_monsters.py, with the few of them that are left alone and why.
"""
from treasure import DIFFICULTIES

# An `ai-*` part replaces the think, or D2R's is the same: the first n cells are the parameters themselves.
SAME = {
    **dict.fromkeys(("SandRaider", "PantherWoman", "ClawViper", "Vampire", "PinHead", "Tentacle", "TentacleHead", "PantherJavelin",
                     "SandMaggot", "SkeletonBow"), 5),
    **dict.fromkeys(("ThornHulk", "MaggotLarva", "FingerMage", "HighPriest", "SandLeaper", "FlyingScimitar"), 4),
    **dict.fromkeys(("Brute", "FallenShaman", "ZakarumPriest", "WillOWisp", "HellMeteor"), 3),  # HellMeteor: 0x6fd32460
    **dict.fromkeys(("FetishShaman", "MaggotEgg", "SandMaggotQueen"), 2),
    "SkeletonMage": 1,
}
_ = None
THINKS = {  # by AI; a row of its own comes first, by id
    "Arach": lambda p, d: (p[1], _, p[3], p[4], p[5]),
    "FrogDemon": lambda p, d: (p[1], p[2], _, _, _, _, _, 9),
    "Regurgitator": lambda p, d: (p[1], _, p[3], _, p[5]),
    "Summoner": lambda p, d: (p[1], p[2], p[3], _, p[5]),
    "Skeleton": lambda p, d: (p[1], p[3], p[2], p[4]),  # 0x6fd2c750
    "Zombie": lambda p, d: (p[2] + 10 * d, p[1] + 5 * d, _, p[3]),  # 0x6fd2fee0: a roll, within a distance; then A1 or A2
    "zombie4": lambda p, d: (100, 255, _, p[3]),  # 0x6fd2ffd9: this class always comes
    "Bighead": lambda p, d: (p[1], 40, 0, 60),  # 0x6fd2ea10
    "BloodHawk": lambda p, d: (30, 89, 0, 50, 100),  # 0x6fd2e8f0
    "Fallen": lambda p, d: (p[1], p[3], p[4], p[2]),  # 0x6fd2f2f0
    "Wraith": lambda p, d: (p[1], p[3], p[2]),  # 0x6fd2c960
    "CorruptRogue": lambda p, d: (p[1], p[3], p[2], 100, 15 * d),  # 0x6fd2ed60
    "Baboon": lambda p, d: (33, p[3], p[1], p[2], 1),  # 0x6fd28d50
    "Goatman": lambda p, d: (75, 10, 80),  # 0x6fd28370
    "QuillRat": lambda p, d: (p[1], p[2], p[3], p[4]),  # 0x6fd2fca0
    "Swarm": lambda p, d: (60, 20, 50),  # 0x6fd30990
    "Scarab": lambda p, d: (p[1], p[2], p[3], p[4], 20),  # 0x6fd2d610
    "Mummy": lambda p, d: (p[1], p[2], 100, p[3], 10),  # 0x6fd30760
    "GreaterMummy": lambda p, d: (p[1], p[2], p[3], p[4], 25),  # 0x6fd2f6e0
    "Vulture": lambda p, d: (p[1], 8, 75, 30, p[5]),  # 0x6fd28650
    "Mosquito": lambda p, d: (_, _, p[3], p[4], 5),  # 0x6fd34ef0
    "Andariel": lambda p, d: (30, 10, 30, 50),  # 0x6fd2d970
    "CorruptArcher": lambda p, d: (p[1], p[2], p[3], p[4] + 10 * d, 20 - 3 * d, 0, 0, 10),  # 0x6fd2eb70
    "CorruptLancer": lambda p, d: (p[1], p[2], p[3], 15 * d, 15, 0, 0),  # 0x6fd2f170
    "ZakarumZealot": lambda p, d: (p[1], p[2], p[3], p[4] + 10 * d),  # 0x6fd2ae10
    "FetishBlowgun": lambda p, d: (20, 30),
    "Duriel": lambda p, d: (5, 34, 50, 50, 60),  # 0x6fd30b00
    "Izual": lambda p, d: (p[1], 75, 33, 0, 32, 0),  # 0x6fd35710
    "VileMother": lambda p, d: (16, 5, 35, 80, 70, 100, 10),  # 0x6fd35b00
    "VileDog": lambda p, d: (80, 10, 80),  # 0x6fd35d20
    "DoomKnight": lambda p, d: (90, 10, 80, 10),  # 0x6fd27dd0
    "AbyssKnight": lambda p, d: (40, 80, 90, 10, 6, 1, 70, 32767),  # 0x6fd27e40
    "OblivionKnight": lambda p, d: (6, 25, 500, 50, 80, 30, 30, 9),  # 0x6fd27ff0
    "QuillMother": lambda p, d: (p[1], p[2], p[3], p[3]),  # 0x6fd2fde0
    "GargoyleTrap": lambda p, d: (p[1], p[2], p[3], p[3]),
    "FoulCrowNest": lambda p, d: (p[1], _, p[3]),
    "ElementalBeast": lambda p, d: (p[1], 16, p[3]),  # 0x6fd30650
    "Sarcophagus": lambda p, d: (125, _, 16),  # 0x6fd31050
    "Megademon": lambda p, d: (0, 100 - p[1], 100, 80, 0, 0),  # 0x6fd2d440: 1.06b rolls for the blow, D2R for the fire
    "EvilHole": lambda p, d: (10, 25),  # 0x6fd331e0
    "InvisoSpawner": lambda p, d: (4, 5, 0),  # 0x6fd35880
    "MosquitoNest": lambda p, d: (16, 25, 199),  # 0x6fd31130
    "Trap-RightArrow": lambda p, d: (6, 14, 30, 200),  # 0x6fd352e0
    "Trap-LeftArrow": lambda p, d: (6, 14, 30, 200),  # 0x6fd35420
    "Trap-Missile": lambda p, d: (19, 1),  # 0x6fd35100
    "Trap-Poison": lambda p, d: (19, 1),  # 0x6fd35160
    "Trap-Nova": lambda p, d: (19, 1),  # 0x6fd35220
    "Trap-Melee": lambda p, d: (70, 20),  # 0x6fd35560
    "ArcaneTower": lambda p, d: (1, 182, 182, 1, 150, 150),  # 0x6fd305b0
    "firetower": lambda p, d: (30, 32767, 30, 32767, 16),  # 0x6fd30370; the other turrets stay D2R's
}


def think_cells(src, d2r, difficulty: int) -> tuple:
    """aip1, aip2 ... as numbers, None where D2R's cell stays."""
    p = [0] + [int(src[f"aiparam{n}"] or 0) for n in range(1, 6)]
    if same := SAME.get(d2r["ai"]):
        return tuple(p[1:same + 1])
    think = THINKS.get(d2r["id"]) or THINKS.get(d2r["ai"])
    return think(p, difficulty) if think else ()


def aip(number: int, difficulty: int):
    def take(src, d2r):
        cells = think_cells(src, d2r, difficulty)
        value = cells[number - 1] if number <= len(cells) else None
        return d2r[f"aip{number}{DIFFICULTIES[difficulty]}".lower()] if value is None else value
    return take


AIP = {f"aip{n}{name}": aip(n, d) for n in range(1, 9) for d, name in enumerate(DIFFICULTIES)}
