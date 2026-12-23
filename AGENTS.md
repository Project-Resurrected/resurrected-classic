# Resurrected Classic

Read docs/agents/domain.md before code exploration and docs/agents/issue-tracker.md before tracker operations.
Use the pinned d2rAI-toolkit skills for mod work. Prefer data, then PluginSDK services, before native hooks.
Record build-specific engine facts in the toolkit when reusable; project-only facts stay in plugin/common/.
Never commit game data, saves, extracted archives, DLLs or generated output.
Run tools/tests on the final head and list the command and result in the PR. A merge also needs an independent
review of that head. GitHub Actions is started by hand only, when a clean machine is the thing being tested.
Gameplay changes need a locked-slot game check and a TESTING.md entry.
Do not install dependencies or the mod on the owner's PC as part of scaffolding.
Do not invent a classic patch baseline, game-mode policy or gameplay requirements: those remain open.

