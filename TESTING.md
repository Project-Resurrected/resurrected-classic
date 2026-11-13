# Validation

| Check | Expected | Status |
| --- | --- | --- |
| tools/tests unit/integration tests | Modkit consumes the scaffold, layering works, no-op patch changes no gameplay | Passed: 4 tests in Linux cloud against the pinned toolkit source snapshot |
| plugin/build.ps1 | Three x64 DLLs compile with the pinned SDK and toolkit | Requires Windows/MSVC; not run in Linux cloud |
| classic-plugins-loaded | All three DLLs log the mod name and scaffold-only status | Requires a configured, locked Windows test slot; not run |
| slot-savepath | Slot's own save folder used | Not run |

Copy modkit-testing.example.toml to ignored modkit-testing.toml in a Windows test environment and configure paths.
Register/reserve slots for this project before locking one; none is assigned by the scaffold.
Use MODKIT_TESTING_CONFIG and MODKIT_RUN with toolkit testing/game_slots.py and slot_install.py.
Run game_checks.py --path <absolute project>/tests/game --module scaffold_checks list first, then run scaffold in a locked slot.
The plugin smoke check creates no characters. Future gameplay tests use the toolkit's character/setup rules.

