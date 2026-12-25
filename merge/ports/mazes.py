"""How many rooms the random dungeons have. 1.06b has one number for every difficulty; D2R's Nightmare and Hell add rooms to the
crypts, the Tower's cellar and the Durance of Hate (it reads Rooms, Rooms(N) and Rooms(H) by difficulty, 0x3e96d0).
"""
from rules import ACT5, Rule, port

port({
    "lvlmaze": Rule(
        key=("level", "level"),
        cols={"Rooms": "rooms", "Rooms(N)": "rooms", "Rooms(H)": "rooms", "SizeX": "sizex", "SizeY": "sizey", "Merge": "merge"},
        kept={"name": "a note", "beta": "development flag"},
        kept_rows={"#REF!": "a broken cell, so no area reads the row; D2R says 0"},
        new_rows={"0": "the broken row's", "1[1-3][0-9]": ACT5},
    ),
})
