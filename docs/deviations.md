# Deviations

Player-visible differences from 1.06b that this mod keeps on purpose.

| Feature | 1.06b | Here | Reason |
| --- | --- | --- | --- |
| Horadric Cube | Accepts extra items and destroys them | Exact recipes only | Owner decision: it can eat a player's items |
| Experience for each extra player | Two thirds of the monster's, exact | The nearest whole percent (67, 133, 200, ...) | D2R's table holds whole percents; the total is within 0.2% |
| Physical resist of the Itchies class (swarms) | Caps at 99 percent | Caps at 95 percent, like every monster | Needs a hook of its own; only a swarm with a bonus such as Stone Skin goes past 95 |
| A minion kills while its owner is dead | The dead owner gets a share on top of the living members' | D2R's split: nothing for the owner beside two or more living members in the area, all of it beside one | Paying a dead player looks like an oversight |
| Mercenary hire level | The level is a sum of random traits, so the middle of the range is likelier | Same range, every level equally likely | The hire list has one draw per hireling |
| Town portal after hostility | No wait found | Portals stay shut for 5 seconds after a hostility change | D2R's player-kill protection |
| Loot filter | None | A filter colours the names of gems and skulls and hides nothing unless the player adds a rule; `/filter off` turns it off | Owner decision (ADR 0003): a convenience, drops do not change |
| Cube: Garnet Ring | Needs 4 or more Exploding Potions, counted over their stacks | One stack of exactly 4 | Exact recipes: D2R uses a stack up whole, and a recipe cannot add stacks together |
| Cube: Antidote Potion | Needs 1 or more Rancid Gas Potions | A stack of exactly 1 | Exact recipes: D2R uses a stack up whole |
| Cube: shield of Spikes, sword of the Leech | Also accept a rare, set or unique shield or sword | Magic ones only | Exact recipes: a better item is not used up by mistake |
| Throwing potions on the ground | One at a time | A stack of 1 to 9 | D2R rolls the amount in code; the table sets only the smallest |
| Attack rating on the character screen | Shown without the class factor (80 to 120%) that the hit roll applies | Shown with it | The screen should show the number that is rolled |
| Attack rating against demons and undead | The class factor also applies to these flat bonuses | It does not | One hook for the roll and the screen; the bonus is off by at most a fifth |
| Two Conviction auras of different level | A monster keeps the one that pulsed last | It keeps the higher one | D2R's own rule for equal auras; only a party with two of them can see it |
| The same aura at a lower level than the one still on somebody (another Paladin, or gear taken off) | Replaces it on the next pulse (D2Game 0x6fd444b0) | Waits until the higher one runs out, at most 8 seconds after its last pulse | D2R's own rule for equal effects (0x433d20) |
| Andariel, Duriel, Mephisto, Diablo, Izual, Hephasto | Exact life, defence, attack rating, experience | Up to 1.1% off, life up to 0.3% | Some values are over 32,767, the most a D2R monster cell holds; theirs are whole percents of another table |
| Enchanted uniques' missiles with damage of their own | The missile's damage is added once more as the element, for Spectral Hit a random one | Only the shooter's damage is | Few uniques shoot one; it needs a hook on every missile hit |
| Claw viper cold | On its charge only | On its bite | D2R gives the charge the bite's element |
| Drops of the Preserved Dead in Act 3 (sewers, dungeon) | Act 3's | Act 2's, where they live too | A D2R monster has one treasure class for a difficulty; every other kind lives in one act |
| Mercenary stats | Life, defence, weapon and skill drawn apart | They rise together with the level, between the same ends | D2R has one gain per level |
| Mercenary cost | A sum of the traits | Right in the middle of the range; 40% high for the cheapest rogue, 12% low for the dearest | D2R adds 15% a level |
| Mercenary kinds | One rogue in three has no skill; half of the iron wolves cast faster | Every rogue has an arrow, no fast casters; a rogue's arrow is level 1 in Normal, not 0 | D2R's list has a fixed kind per number, and no skill level 0 |
| Iron wolf spells | The monster versions (Prime Bolt, Prime Spike and so on) | The player spells D2R gives them, at 1.06b's levels | D2R's mercenary code is built on them |
| Flee, blind and freeze on hit | Every hit, whatever number the item holds | Flee on every hit; blind at most 99%, and less against monsters far above your level. The item shows its own number (blind and freeze +25) | D2R turns the number into a chance |
| Magic and exploding arrow items | No level | Shown as level 1 | D2R needs a level |
| The Eye of Etlich, cold length | 50 to 299 frames | 50 to 255 frames | D2R saves this in 8 bits |
| Enhanced damage on an item | Minimum and maximum damage roll their percentage separately | One roll for both | D2R has one roll. The range is the same, and so is the extra point on the weapon's own damage |
| Vidala's complete set, 100% enhanced damage | The percentage does nothing; one piece adds a single point of damage | Nothing at all | Which piece carries the point depends on the order they are put on |
| The point of damage from enhanced damage on armor (War Bonnet, Venomsward, Frostburn, Tancred's Skull) | Raises melee damage only | Raises bow and crossbow damage too | D2R gives an archer all plain damage that armor adds |
| Names of rare items | Own list of item types for each word | D2R's list, slightly different for about one word in four | Only the name changes |
| Gamble window | Keeps its items until you leave town | New items each time it is opened | D2R ties the items to the open trade; keeping them needs a larger hook |
| Price of a magic, rare or superior item | 1.06b's formula for each property and skill, times defense / least defense on armor, plus 100 gold when you buy; ten names of rare belts add the belt's base price | D2R's formula; no name adds to it. A skill of the last tier at +3 adds about 322,000, in 1.06b about 131,000 | Another formula for each property and skill; what a vendor pays is capped at 25,000 |
| Price of a unique or set item | Follows what the item rolled | The 1.06b price at average rolls; a poor or good roll costs the same, so the price is 0.68 to 1.76 times 1.06b's; 171 of the 191 items always stay within a tenth | D2R has one price a row for these items and none for their properties |
| Price of unidentified armor with bonus defense | Counts the bonus: an unidentified Pelta Lunata sells for 199 | Base defense only: it sells for about 21 | D2R's price reads the base defense (0x36f6a5) |
| Price of an item with gems | Scepters and staves lose their threefold price; wear takes nothing off the gems' share when you sell | They keep it; wear counts for the whole price | No room for it in D2R's code without a larger hook |
| Thorns and Iron Golem against players | Return a smaller share than against monsters | The same share | D2R has one number for both |
| Mace Mastery | Scepters, wands, clubs, hammers and maces (D2Common 0x6fe01b14) | Staves too | D2R's item type for blunt weapons includes them, and other rules use the same type |
| Blessed Hammer | Takes the caster's whole damage bonus, Might and Fanaticism too (D2Game 0x6fccfb40) | Only Concentration's | D2R's hit function reads that one aura |
| Fend | Strikes every monster in reach | At most 12 | D2R's own limit; more do not fit around a player |
| Which unique ring or amulet drops | In table order: Nagelring, Manald Heal, Stone of Jordan; Nokozan Relic, Eye of Etlich, Mahim-Oak Curio. One that a player in the game carries counts as dropped | D2R's roll by rarity among all of them. If the one it picks has already dropped in the game, the item becomes rare | Players could carry the first two and force a Stone of Jordan; open question for the owner (#14) |
| Exceptional item 3 or more levels above the monster, from the act's own list (1 drop in 20) | It stays at 3 levels, above that nothing drops | A random item of its type that the monster is high enough for, as from the monster's own lists | The drop code does not know which list an item came from |
| Find Item | Only the monster's own lists | Also the act's list, 1 time in 20 | One treasure class holds both |
| Oblivion Knight (monster AI) | Shields the last ally its search finds | Shields the nearest | D2R's own think, which is 1.06b's otherwise |
| Pets without an owner (monster AI) | Stand still | Go to the last owner | D2R's code; seen only as the owner leaves |
| Izual, fire towers (monster AI) | Fixed waits of 48 and shots every 32 frames | Within 10 frames of that | D2R's own thinks with 1.06b's numbers; no patch for a difference nobody sees |
| Baboons (monster AI) | A hurt one runs for 1 to 5 moves, and always claws with its first attack when cornered | 2 to 6 moves, and either attack | D2R's own think with 1.06b's numbers; one move more is not seen |
| Mummy sarcophagi (monster AI) | Look for a target every 20 frames | Every 25 | D2R's own think; the mummies come at 1.06b's pace of 125 frames |
| Crow nests (monster AI) | Look for a target every 20 frames | Every 25, or 20 to 29 when no bird can come out | D2R's own think; the birds come at 1.06b's pace of 100 frames |
| Corpse, crate or stash whose list gives the item 1.06b does not have (1 time in 26 to 30) | Stays closed and can be tried again | Opens empty | D2R opens it whatever falls |
| Radius in the skill panels | Two thirds of the table radius in yards (D2Client 0x6fbb71e0), less than the skill reaches | What the skill reaches | The panel should not understate the area; 1.06b's search reaches 1.73 times its radius |
| Areas inside one room | When a box of the plain radius lies wholly inside the caster's room, only that room is searched, so an area with radius 15 stops at the room's edge, 19 to 20 subtiles away, instead of 25. If the box touches a border, all neighbours are searched (D2Common 0x6fdd46f0) | The full circle | D2R picks rooms with the full radius |
| Corpse Explosion, levels where the radius is odd | Two blasts a step apart, half physical and half fire (D2Game 0x6fd41730) | Two blasts of about the middle radius | D2R halves one cell |
| Taunt without a target | Finds the nearest monster up to 34 subtiles away (D2Game 0x6fd44020) | Up to 20 | Fixed number in D2R's code |
| Fetish Shaman's aura | Reaches 21 to 35 subtiles at levels 1 to 5 (D2Game 0x6fd3f770) | 24 to 32 | D2R's code adds 2 a level |
| Second target of Double Swing, Frenzy and Leap Attack | Within 5 subtiles, whatever the weapon (D2Game 0x6fd3a040) | In melee reach and within 4 subtiles plus the weapon's reach | D2R's code asks for both; the difference is about a subtile |
| Charge, next target when the first is gone | In melee reach and within 5 subtiles (D2Game 0x6fd4af20) | In melee reach and within 3 | One register holds the radius and the target filter in D2R's code (0x5622c0); melee reach is nearly the same limit |
