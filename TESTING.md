# Validation

| Check | Expected | Status |
| --- | --- | --- |
| tools/tests unit/integration tests | Modkit consumes the scaffold, layering works, no-op patch changes no gameplay | Passed, 2026-12-24, Windows |
| plugin/build.ps1 | Three x64 DLLs compile with the pinned SDK and toolkit | Passed, 2026-12-24, toolkit 59af102, PluginSDK 0.4.0 |
| classic-plugins-loaded | All three DLLs log the mod name and scaffold-only status | Requires a configured, locked Windows test slot; not run |
| slot-savepath | Slot's own save folder used | Not run |

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Lock one of the slots the machine's slot registry gives resurrected-classic before using it.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module scaffold_checks list first, then run scaffold in a locked slot.
The plugin smoke check creates no characters. Future gameplay tests use the toolkit's character/setup rules.

## World rules (#16)

Not run in game. Each part has an off word for `classic-maps-off.txt`, `classic-rules-off.txt` or `classic-ui-off.txt`;
the control run with the word set must show D2R's behaviour. Two players are needed where it says so.

| Part (off word) | Steps | Expected | Control |
| --- | --- | --- | --- |
| Hire level (`merclevel`) | Read the hire list at Kashya, Greiz and Asheara with a level 40 character, Normal | Levels start at the hireling row's Level and spread by its HiringMaxLevelDifference: 3 to 7, 9 to 13 and 15 to 19 with D2R's table; once #11's hireling table is merged, 3 to 10, 9 to 17 and 15 to 26, plus 25 in Nightmare and 40 in Hell | 35 to 39 |
| Mercenary growth (`merclevel`) | Hire below your level, let it kill until you gain a level | Kills give it no experience. When you gain a level it gains one, 10 life and full life, and "I feel much stronger now" shows over its head. At your level: nothing | It levels from its own kills |
| Mercenary after a reload (`merclevel`) | Save and exit after it gained a level, enter again | It is back at the level it was hired at | - |
| Cow lock (`cowlock`) | Finish Terror's End, open the cow level, kill the Cow King, make a new game in the same difficulty, use the cube again | The portal does not open and the character says so; it still opens in another difficulty | It opens |
| Cow lock, two players | The second player stands in the cow level when the Cow King dies | Both are locked out | Both can open it |
| Cow portal (`portals`), two players | A player without Terror's End in this difficulty clicks the cow portal | Refused | Enters |
| Town portal (`portals`), two players | Not in a party, not hostile: use the other's portal, also one to the Arcane Sanctuary without its quest | Enters | Refused |
| Town portal, hostile, two players | One declares hostility, then clicks the other's portal | Refused | Refused |
| Atma (`atma`) | Talk to Atma hurt, then to Fara | Atma does not heal, Fara does | Atma heals |
| Respec (`respec`) | Finish the Den of Evil, talk to Akara; also in Hell | No "Reset Stat/Skill Points" entry; the other entries work | The entry shows |
| Off without our help | Play an hour in Hell, open the stash | No Terror Zone message or purple level, one 6x4 stash page, no charms, keys, essences or tokens drop | - |

What D2R adds and how it is off in a Classic game (read in the code and tables, build 0x6ab3782c):

| Feature | Off by |
| --- | --- |
| Akara's stat and skill reset | Hook `respec` |
| Terror Zones and Heralds | The engine: the server leaves before it makes a zone when the game is Classic (0x488660) |
| Shared stash and extra tabs | The engine: Classic uses the 6x4 page only |
| Sunder charms, uber keys and organs, essences, Token of Absolution | The tables: items and recipes are version 100, which a Classic game does not use |
