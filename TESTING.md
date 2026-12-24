# Validation

| Check | Expected | Status |
| --- | --- | --- |
| tools/tests unit/integration tests | Modkit consumes the scaffold, layering works, no-op patch changes no gameplay | Passed, 2026-12-24, Windows |
| plugin/build.ps1 | Three x64 DLLs compile with the pinned SDK and toolkit | Passed, 2026-12-24, toolkit 59af102, PluginSDK 0.4.0 |
| merge/tests, merge/table_gate.py | Every difference from 1.06b in a ported table is taken or has a reason | Passed, 2026-12-24 |
| classic-plugins-loaded | Three plugins load, `drcap on`, `classicmode on` | Passed, 2026-12-24 |
| classic-create-a, -b, -hardcore | The five classes, and a Hardcore Barbarian, save as Classic (version byte 1) | Passed, 2026-12-24 |

By hand, create screen: only the five classes and only "Classic" in the version list show; the same in legacy graphics (Toggle),
with no Expansion box. A character that somehow is another class is refused, and no save is written.
By hand, weapon table: a normal War Hammer shows 11 to 20 damage and a Hunter's Bow 2 to 7, with no level requirement.
With a controller, character select: on a Classic character the convert button does nothing. No dialog opens, and select, delete,
create and the tabs still work. Not run yet.
On a profile that has not seen the tutorial, with no characters: its tips end after Delete, with none about converting. Not run yet.
`drcap` has nothing to show alone: it covers players and mercenaries, and no 1.06b item grants physical resistance. D2R does not
cap other monsters; that is issue #12.

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module classic_checks list first, then run a tag in a locked slot.
A slot on another drive must be reached through a junction on the drive the config names, or the game exits at start-up.

## Monster AI (#17)

Needs the cells of [docs/ai-cells.md](docs/ai-cells.md). Each part has its own word in the off list and logs `ai: <monster> (n so far)`
the 1st, 100th and 10,000th time it thinks; the byte patches (`ai-greater-mummy`, `ai-zealot`, `ai-maggot-queen`,
`ai-arrow-trap`, `ai-evil-hole`, `ai-corrupt-archer`, `ai-diablo`) only report `on` at start. Not run in a game yet.

| Check | Expected |
| --- | --- |
| classic-rules log at start | 35 `ai-*` parts say `on`, none `failed` |
| Diablo | Casts his fire wall (skill 197) in mode S1, not S3; when he does nothing he waits 10 frames in every difficulty |
| Mephisto, in reach and at 10 tiles | Strikes or casts the nova up close, one volley in nine thinks; volleys of three different missiles; beyond 20 he comes closer; at 20% life he runs |
| Oblivion Knight | One curse in six is Iron Maiden |
| Fetish Shaman | Raises his own dead fetishes within 100 (skill 327, D2R's number); puts Fetish Aura on a living one when you are nearer than 20 |
| Clay Golem | Follows, fights and returns by 1.06b's leash |
| Bats | Swoop in, bite and flutter off; no straight chase |
| Fallen | Run when one dies within 20 along the map's x axis (screen upper left to lower right) or 40 along y (upper right to lower left); their shaman raises only his own |
| Gloam that appears beside you | Strikes at once, or shoots if you stepped back; never drifts off first |
| Hurt baboon (below 33% life) | On half its thinks runs up to 15 tiles, for a few moves, then comes back |
| Zealot in reach | After its first strike it strikes on part of its thinks and else waits or circles; a wait does not make the next strike certain |
| Corrupt Archer beyond 20 tiles | Runs in 9 tiles at a time, in Normal too |
| Crow nest (Stony Field, Black Marsh, Far Oasis), within 20 | One bird every 100 frames; dies after 6, 8 and 10 |
| Mummy sarcophagus (Act II tombs), within 25 | One mummy every 125 frames in every difficulty; dies after 17 |
| Corpulent beside a corpse | Eats it, spits once, then runs 16 |
| Frog demon at 20 tiles | Stays up; it dives again only beyond 32 |
| Zakarum priest in reach | Never casts; below 33% life teleports past you |
| High Council at full life | No Hydra; below 99% Hydra or a heal; below 20% runs, five times at most |
| Summoner | Frost Nova nearer than 4; Glacial Spike, Fire Ball, Fire Wall and Weaken otherwise; favours the element you resist less |
| Izual | Walks in on half his thinks, Frost Nova only within 10, about every other second |
| Evil Hole | Opens at 10 tiles; ten monsters, one every 50 frames |
| Arrow trap that shoots a special ball (Act II and later) | Eight seconds between shots; the plain one 30 frames |
