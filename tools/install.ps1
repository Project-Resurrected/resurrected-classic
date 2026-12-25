# Installs into a test copy of the game. Never invoked by CI.
param([Parameter(Mandatory)][string]$Game, [string]$Toolkit = "")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if ($Toolkit) { $env:D2R_TOOLKIT = $Toolkit }
. (Join-Path $PSScriptRoot 'ToolkitPath.ps1')
$tk = Find-D2rToolkit -From $root -Strict
$Game = (Resolve-Path $Game).Path
if (-not (Test-Path (Join-Path $Game 'D2R.exe'))) { throw 'Not a D2R game folder' }
if (Get-Process D2R, D2RLoader -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($Game, 'OrdinalIgnoreCase') }) {
    throw 'Close the game before installing'
}
foreach ($dll in (Get-Content (Join-Path $root 'mod.json') -Raw | ConvertFrom-Json).plugins) {
    if (-not (Test-Path (Join-Path $root $dll))) { throw "Missing ${dll}: run plugin/build.ps1 first" }
}
$pin = (Get-Content (Join-Path $root 'plugin/loot-filter/pin.json') -Raw | ConvertFrom-Json).sha256
if ((Get-FileHash (Join-Path $root 'plugin/build/Release/loot-filter.dll') -Algorithm SHA256).Hash -ne $pin) {
    throw 'plugin/build has another loot-filter.dll than plugin/loot-filter/pin.json names: run plugin/build.ps1'
}
Push-Location $tk
try {
    python (Join-Path $root 'merge/merge_106b.py')
    if ($LASTEXITCODE -ne 0) { throw 'Table conversion failed' }
    python -m modkit build $root
    if ($LASTEXITCODE -ne 0) { throw 'modkit build failed' }
    python (Join-Path $root 'merge/table_gate.py')
    if ($LASTEXITCODE -ne 0) { throw 'Table gate failed' }
    $slot = python -c "import sys; from pathlib import Path; from modkit.install import configured_slot; print(configured_slot(Path(sys.argv[1])) or '')" $Game
    if ($LASTEXITCODE -ne 0) { throw 'Unable to read slot configuration' }
    if ($slot) {
        python testing/slot_install.py --slot $slot $root
    } else {
        python -m modkit --game $Game install $root
    }
    if ($LASTEXITCODE -ne 0) { throw 'Mod install failed' }
    # The loot filter's rules and settings: the toolkit's install copies only data and plugins. Settings that are there stay.
    $config = Join-Path $Game 'mods/ResurrectedClassic/d2rloader/config'
    Copy-Item (Join-Path $root 'companions/config/filter') $config -Recurse -Force
    if (-not (Test-Path (Join-Path $config 'loot-filter.toml'))) {
        Copy-Item (Join-Path $root 'companions/config/loot-filter.toml') $config
    }
} finally { Pop-Location }
