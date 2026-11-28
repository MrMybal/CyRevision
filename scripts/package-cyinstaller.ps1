param(
    [Parameter(Mandatory=$true)][string]$Version,
    [Parameter(Mandatory=$true)][string]$AppDirectory,
    [Parameter(Mandatory=$true)][string]$OutputDirectory,
    [string]$EngineDirectory=''
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if (-not $EngineDirectory) { $EngineDirectory=Join-Path $root '.tools/cyinstaller-0.1.0/cyinstall-win-x64' }
& python (Join-Path $PSScriptRoot 'package-cyinstaller.py') --version $Version --app-dir $AppDirectory --output $OutputDirectory --engine-dir $EngineDirectory --platform win-x64
if ($LASTEXITCODE -ne 0) { throw 'CyInstaller package generation failed.' }
