param([string]$Toolkit = "")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if ($Toolkit) { $env:D2R_TOOLKIT = $Toolkit }
. (Join-Path $root 'tools/ToolkitPath.ps1')
$tk = Find-D2rToolkit -From $root -Strict
# Dependency checkout is explicit; this script never downloads or installs dependencies.
if (-not (Test-Path (Join-Path $root 'third_party/PluginSDK/CMakeLists.txt'))) {
    throw 'PluginSDK missing: run git submodule update --init third_party/PluginSDK first'
}
cmake -S $PSScriptRoot -B (Join-Path $PSScriptRoot 'build') -A x64 "-DD2R_TOOLKIT=$tk" -DD2R_TOOLKIT_STRICT=1
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed ($LASTEXITCODE)" }
cmake --build (Join-Path $PSScriptRoot 'build') --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw "CMake build failed ($LASTEXITCODE)" }
ctest --test-dir (Join-Path $PSScriptRoot 'build') -C Release --output-on-failure --no-tests=error --parallel 8
if ($LASTEXITCODE -ne 0) { throw "Plugin tests failed ($LASTEXITCODE)" }
