#Requires -Version 5.1
# Installs the Voyage instrument into a local fm1_open checkout and builds the package.
# Usage:
#   1. Download "Source + SDK" from https://open.m-vave.com/fm1-workbench (or git clone https://github.com/m-vave/fm1_open)
#   2. Install JieLi Windows toolchain 2.5.3, set $env:FM1_PI32_TOOLCHAIN = 'C:\JL\pi32'
#   3. powershell -File integration\install-into-fm1-open.ps1 -Fm1OpenPath C:\fm1_open
param(
    [Parameter(Mandatory = $true)]
    [string]$Fm1OpenPath
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$dest = Join-Path $Fm1OpenPath 'app\voyage'

New-Item -ItemType Directory -Force -Path $dest | Out-Null
Copy-Item "$repo\src\voyage\*.c" $dest -Force
Copy-Item "$repo\src\voyage\*.h" $dest -Force
Copy-Item "$repo\src\voyage\fm1\*.c" $dest -Force
Copy-Item "$repo\src\voyage\fm1\*.h" $dest -Force

Write-Host "Voyage sources copied to $dest"
Write-Host "Next steps:"
Write-Host "  1. Add app/voyage/*.c to the app build (see fm1_open build.bat / sdk project files)"
Write-Host "  2. Define VOYAGE_FM1_SDK so voyage_main.c provides fm1_engine_render / fm1_app_init / fm1_app_midi_received"
Write-Host "  3. In fm1_open: .\build.bat --package"
Write-Host "  4. Copy the produced package to this repo under dist\ and push, then test with:"
Write-Host "     https://joakimeriksson.github.io/fm1-emu/?package=https://raw.githubusercontent.com/arthurabia/voyage/main/dist/<package-file>"
