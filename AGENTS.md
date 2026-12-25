# Resurrected Classic

Setup, build and pull requests: CONTRIBUTING.md. Read docs/agents/domain.md before code exploration and
docs/agents/issue-tracker.md before tracker operations. Use the pinned d2rAI-toolkit skills for mod work. Prefer data,
then PluginSDK services, before native hooks. Record build-specific engine facts in the toolkit when reusable;
project-only facts stay in plugin/common/. Never commit game data, saves, extracted archives, DLLs or generated output.
The one exception is plugin/loot-filter/loot-filter.dll, as pinned in its pin.json; its source stays in the private
repository named there.
Run tools/tests and merge/tests on the final head, plus merge/table_gate.py after a table change, and list the commands
and results in the PR. A merge also needs an independent review of that head, and the hosted checks green. Branch from
`next` and target it. Only a promotion changes `main`, and it publishes: read docs/releasing.md first.
Gameplay changes need a locked-slot game check and a TESTING.md entry.
The baseline is Diablo II 1.06b (106b-baseline.json) and the rules in docs/adr/0003-ruleset.md. Port only differences a
player notices. Never invent 1.06b behaviour: cite the table cell or the function address, and ask when it is unclear.
The reference files and anything converted from them are Blizzard's: never commit, upload or quote them at length.
Install only into this project's own test slots. Slot numbers and machine paths stay out of this repository.

