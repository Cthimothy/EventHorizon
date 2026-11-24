# Copies the built Event Horizon plugins to the standard Windows plugin folders.
# Run from an administrator PowerShell after building (Release).
$ErrorActionPreference = 'Stop'
$art = Join-Path $PSScriptRoot 'build\EventHorizon_artefacts\Release'
$vst3Dest = 'C:\Program Files\Common Files\VST3'
$clapDest = 'C:\Program Files\Common Files\CLAP'
New-Item -ItemType Directory -Force $vst3Dest, $clapDest | Out-Null
Copy-Item -Recurse -Force (Join-Path $art 'VST3\Event Horizon.vst3') $vst3Dest
Copy-Item -Force (Join-Path $art 'CLAP\Event Horizon.clap') $clapDest
Write-Host "Installed Event Horizon.vst3 and Event Horizon.clap"
