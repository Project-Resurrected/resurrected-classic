# Explicit future-use installer. Never invoked by CI or project creation.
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
foreach ($name in @('core-rules','core-maps','core-ui')) {
    if (-not (Test-Path (Join-Path $root "plugin/build/Release/$name.dll"))) {
        throw "Missing $name.dll: build the plugins first"
    }
}
Push-Location $tk
try {
    python -m modkit build $root
    if ($LASTEXITCODE -ne 0) { throw 'modkit build failed' }
    $slot = python -c "import sys; from pathlib import Path; from modkit.install import configured_slot; print(configured_slot(Path(sys.argv[1])) or '')" $Game
    if ($LASTEXITCODE -ne 0) { throw 'Unable to read slot configuration' }
    if ($slot) {
        python testing/slot_install.py --slot $slot $root
    } else {
        python -m modkit --game $Game install $root
    }
    if ($LASTEXITCODE -ne 0) { throw 'Mod install failed' }
} finally { Pop-Location }
$dest = Join-Path $Game 'd2rloader/plugins'
New-Item -ItemType Directory -Force $dest | Out-Null
foreach ($name in @('core-rules','core-maps','core-ui')) {
    Copy-Item (Join-Path $root "plugin/build/Release/$name.dll") $dest -Force
}

