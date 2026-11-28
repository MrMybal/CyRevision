param(
    [Parameter(Mandatory = $true)]
    [ValidatePattern('^\d+\.\d+\.\d+([-.][0-9A-Za-z.-]+)?$')]
    [string]$Version,

    [ValidateSet('Release')]
    [string]$Configuration = 'Release',

    [switch]$SkipTests,
    [string]$CyInstallerEngineDirectory='',
    [switch]$CompileOnly
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Invoke-NativeCommand
{
    param(
        [Parameter(Mandatory = $true)]
        [string]$FilePath,

        [Parameter(Mandatory = $true)]
        [string[]]$ArgumentList
    )

    & $FilePath @ArgumentList
    if ($LASTEXITCODE -ne 0)
    {
        throw "Command '$FilePath' failed with exit code $LASTEXITCODE."
    }
}

function Get-Sha256Hex
{
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    $stream = [IO.File]::OpenRead($Path)
    try
    {
        $algorithm = [Security.Cryptography.SHA256]::Create()
        try
        {
            return ([BitConverter]::ToString($algorithm.ComputeHash($stream))).Replace('-', '').ToLowerInvariant()
        }
        finally
        {
            $algorithm.Dispose()
        }
    }
    finally
    {
        $stream.Dispose()
    }
}

$repositoryRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$desktopProject = Join-Path $repositoryRoot 'src\CyRevision.Desktop\CyRevision.Desktop.csproj'
$agentProject = Join-Path $repositoryRoot 'src\CyRevision.Discord.Agent\CyRevision.Discord.Agent.csproj'
$buildAgentProject = Join-Path $repositoryRoot 'src\CyRevision.Build.Agent\CyRevision.Build.Agent.csproj'
$solution = Join-Path $repositoryRoot 'CyRevision.sln'
$releaseRoot = Join-Path $repositoryRoot "artifacts\release\$Version"
$publishDirectory = Join-Path $releaseRoot 'win-x64'
$agentPublishDirectory = Join-Path $publishDirectory 'Agent'
$buildAgentPublishDirectory = Join-Path $publishDirectory 'BuildAgent'
$portableArchive = Join-Path $releaseRoot "CyRevision-$Version-win-x64-portable.zip"

Invoke-NativeCommand 'python' @((Join-Path $repositoryRoot 'scripts/check-repository-privacy.py'), '--ref', 'HEAD')

if (Test-Path -LiteralPath $releaseRoot)
{
    $resolvedReleaseRoot = [IO.Path]::GetFullPath($releaseRoot)
    $expectedParent = [IO.Path]::GetFullPath((Join-Path $repositoryRoot 'artifacts\release'))
    if (-not $resolvedReleaseRoot.StartsWith($expectedParent + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase))
    {
        throw "The release output path is outside the expected artifacts directory: $resolvedReleaseRoot"
    }

    throw "Release output exists; preserve it and choose a fresh version: $resolvedReleaseRoot"
}

New-Item -ItemType Directory -Path $publishDirectory -Force | Out-Null

& (Join-Path $PSScriptRoot 'prepare-syncthing-runtime.ps1') -Runtime 'win-x64'

Invoke-NativeCommand 'dotnet' @('restore', $solution)
& (Join-Path $PSScriptRoot 'build-cymcp.ps1')
Invoke-NativeCommand 'dotnet' @('restore', $desktopProject, '--runtime', 'win-x64', '/p:SelfContained=true')
Invoke-NativeCommand 'dotnet' @('restore', $agentProject, '--runtime', 'win-x64', '/p:SelfContained=true')
Invoke-NativeCommand 'dotnet' @('restore', $buildAgentProject, '--runtime', 'win-x64', '/p:SelfContained=true')
Invoke-NativeCommand 'dotnet' @('build', $solution, '-c', $Configuration, '--no-restore', "/p:Version=$Version")
if (-not $SkipTests)
{
    Invoke-NativeCommand 'dotnet' @('test', $solution, '-c', $Configuration, '--no-build', '--no-restore', "/p:Version=$Version")
}

Invoke-NativeCommand 'dotnet' @(
    'publish', $desktopProject,
    '-c', $Configuration,
    '--runtime', 'win-x64',
    '--self-contained', 'true',
    '-o', $publishDirectory,
    "/p:Version=$Version",
    '/p:DebugType=None',
    '/p:DebugSymbols=false'
)

Invoke-NativeCommand 'dotnet' @(
    'publish', $agentProject,
    '-c', $Configuration,
    '--runtime', 'win-x64',
    '--self-contained', 'true',
    '-o', $agentPublishDirectory,
    "/p:Version=$Version",
    '/p:DebugType=None',
    '/p:DebugSymbols=false'
)

Invoke-NativeCommand 'dotnet' @(
    'publish', $buildAgentProject,
    '-c', $Configuration,
    '--runtime', 'win-x64',
    '--self-contained', 'true',
    '-o', $buildAgentPublishDirectory,
    "/p:Version=$Version",
    '/p:DebugType=None',
    '/p:DebugSymbols=false'
)

& (Join-Path $PSScriptRoot 'build-native-v2.ps1') -SkipManagedBuild -OutputDirectory $publishDirectory -Version $Version
Invoke-NativeCommand 'dotnet' @('publish',(Join-Path $repositoryRoot 'src/CyRevision.Cli/CyRevision.Cli.csproj'),'-c',$Configuration,'--runtime','win-x64','--self-contained','true','-o',(Join-Path $publishDirectory 'Cli'),"/p:Version=$Version",'/p:DebugType=None','/p:DebugSymbols=false')

Copy-Item -LiteralPath (Join-Path $repositoryRoot 'LICENSE') -Destination $publishDirectory
Copy-Item -LiteralPath (Join-Path $repositoryRoot 'README.md') -Destination $publishDirectory

# Symbols from third-party NuGet dependencies are not part of a release payload.
Get-ChildItem -LiteralPath $publishDirectory -Filter '*.pdb' -File -Recurse | Remove-Item -Force
Invoke-NativeCommand 'python' @((Join-Path $repositoryRoot 'scripts/audit-release-privacy.py'), '--tree', $publishDirectory)

if ($CompileOnly) { Write-Output "Compiled payload: $publishDirectory"; return }

$cyInstallerOutput=Join-Path $releaseRoot 'cyinstaller'
& (Join-Path $PSScriptRoot 'package-cyinstaller.ps1') -Version $Version -AppDirectory $publishDirectory -OutputDirectory $cyInstallerOutput -EngineDirectory $CyInstallerEngineDirectory
Get-ChildItem -LiteralPath $cyInstallerOutput -File | Copy-Item -Destination $releaseRoot -Force

$releaseFiles = Get-ChildItem -LiteralPath $releaseRoot -File |
    Where-Object { $_.Extension -in '.exe', '.zip', '.json', '.sig' } |
    Sort-Object Name
$checksumPath = Join-Path $releaseRoot 'SHA256SUMS-win-x64.txt'
$checkRoot=Join-Path $repositoryRoot "artifacts/release-checks/$Version"
New-Item -ItemType Directory -Force -Path $checkRoot | Out-Null
Invoke-NativeCommand 'python' @((Join-Path $repositoryRoot 'scripts/audit-cyinstaller-release.py'), $cyInstallerOutput, '--report', (Join-Path $checkRoot 'CyInstaller-audit-win-x64.json'))
Invoke-NativeCommand 'python' @((Join-Path $repositoryRoot 'scripts/audit-release-privacy.py'), '--package', $portableArchive, '--report', (Join-Path $checkRoot 'portable-win-x64.privacy.json'))
$checksumLines = foreach ($file in $releaseFiles)
{
    $hash = Get-Sha256Hex -Path $file.FullName
    "$hash  $($file.Name)"
}
Set-Content -LiteralPath $checksumPath -Value $checksumLines -Encoding ascii

Write-Host ''
Write-Host "CyRevision $Version release artifacts:" -ForegroundColor Cyan
$releaseFiles + (Get-Item -LiteralPath $checksumPath) |
    Select-Object Name, Length, LastWriteTime |
    Format-Table -AutoSize
Write-Host "Output: $releaseRoot" -ForegroundColor Green
