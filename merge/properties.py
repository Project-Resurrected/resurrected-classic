"""1.06b's item property codes in D2R's words, and what a value of one becomes. For every port that carries item mods.

    from properties import mod
    cols = mod("mod1", ("mod1code", "mod1param", "mod1min", "mod1max"))

The pairs stand in the order of 1.06b's property numbers (code table D2Common 0x6fdef610, functions 0x6fdfab90). D2R's
properties.txt starts with the same 121 properties in the same order; merge/tests/test_items.py checks that.
"""
from __future__ import annotations

from rules import Row

PROPERTY = dict(pair.split("=") for pair in """
    ar00=ac ar08=ac-miss ar09=ac-hth ar01=red-dmg ar07=red-dmg% ar02=ac% ar03=red-mag st00=str dx00=dex vt00=vit
    in00=enr mm00=mana mm01=mana% mh00=hp mh01=hp% ht00=att bl00=block dc00=cold-min dc01=cold-max dc03=cold-len
    df00=fire-min df01=fire-max dl00=ltng-min dl01=ltng-max dp00=pois-min dp01=pois-max dp02=pois-len dm01=dmg-min
    dm00=dmg-max dm02=dmg% dm03=dmg-to-mana rf00=res-fire rf01=res-fire-max rl00=res-ltng rl01=res-ltng-max
    rc00=res-cold rc01=res-cold-max rm00=res-mag rm01=res-mag-max rp00=res-pois rp01=res-pois-max ra00=res-all
    ra01=res-all-max af00=abs-fire% af01=abs-fire al00=abs-ltng% al01=abs-ltng am00=abs-mag% am01=abs-mag
    ac00=abs-cold% ac01=abs-cold du00=dur du01=dur% lf00=regen at00=thorns at01=swing1 at02=swing2 at03=swing3
    ib00=gold% ib01=mag% ko00=knock hl08=regen-stam hl11=regen-mana hl12=stam tm00=time mm03=manasteal
    mh03=lifesteal sk00=ama sk01=pal sk02=nec sk03=sor sk04=bar sk05=herb lt00=light lt01=color rq00=ease ve00=move1
    ve01=move2 ve02=move3 gh00=balance1 gh01=balance2 gh02=balance3 bl01=block1 bl02=block2 bl03=block3 ca00=cast1
    ca01=cast2 ca02=cast3 pd00=res-pois-len nd00=dmg hw00=howl hw01=stupidity ar04=ignore-ac ar06=reduce-ac
    hl10=noheal dc02=half-freeze ht01=att% ar05=dmg-ac md00=dmg-demon md01=dmg-undead md02=att-demon md03=att-undead
    sp00=throw sk07=fireskill sk08=allskills at04=light-thorns sp01=freeze sp02=openwounds sp03=crush sp04=kick
    sp05=mana-kill sp11=demon-heal sp06=bloody ds00=deadly sp07=slow sp10=nofreeze hl13=stamdrain sp12=reanimate
    sp13=pierce sp14=magicarrow sp15=explosivearrow
""".split())

# 1.06b only asks whether these are above zero, so the number an item shows there says nothing. D2R turns it into a
# chance or a skill level.
SWITCHES = {
    "hw00": "128",  # flee: on every hit (D2Game 0x6fd3d9e0, 0x6fd3d4b0); D2R rolls value / 128 (0x583d20)
    "hw01": "25",  # blind: on every hit (0x6fd3d510); D2R's chance is 5 * (4 * value + level difference + 6) (0x583400)
    "sp01": "25",  # freeze: on every hit (0x6fd3d720); D2R as above (0x583580). Its save field ends at 31
    "sp14": "1",  # magic arrow: 1.06b passes no level on (0x6fd447c0); D2R takes the value as the level
    "sp15": "1",  # exploding arrow: the same
}
LARGEST = {"dc03": 255}  # D2R saves the cold length in 8 bits


def low(code: str, least: str, most: str) -> str:
    return SWITCHES.get(code, least)


def high(code: str, least: str, most: str) -> str:
    """1.06b rolls least + rand(most - least), so `most` never comes up (D2Common 0x6fdb9460). D2R leaves it out only for
    items of format 0; a Classic game makes format 2 (0x405058), which can roll it (0x3d55fd)."""
    if code in SWITCHES or least == most:
        return low(code, least, most)
    top = int(most) - (1 if int(most) > int(least) else -1)
    return str(min(top, LARGEST.get(code, top)))


def mod(source: str, target: tuple[str, str, str, str]):
    """Rule.cols for one mod: 1.06b's <source>code/min/max into D2R's code, parameter, min and max columns."""
    def take(value):
        def cell(src: Row, d2r: Row) -> str:
            code = src[source + "code"]
            return value(code, src[source + "min"], src[source + "max"]) if code else ""
        return cell
    code, param, least, most = target
    return {code: take(lambda c, a, b: PROPERTY[c]), param: take(lambda c, a, b: ""), least: take(low), most: take(high)}
