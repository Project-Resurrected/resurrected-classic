"""Opt-in Windows checks; run only in a locked, configured test slot."""
from game_checks import check
import lod_checks

@check("classic-plugins-loaded", tags=["scaffold", "game"])
def plugins_loaded(ctx):
    return "; ".join(lod_checks.assert_plugin_loaded(
        ctx, name, "ResurrectedClassic", expect=("scaffold only: no gameplay changes",),
        scope="mod") for name in ("classic-rules", "classic-maps", "classic-ui"))

