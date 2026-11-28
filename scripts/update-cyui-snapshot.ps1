#requires -Version 7.0
param(
    [Parameter(Mandatory)][string]$SourceRepository,
    [string]$Revision = '1e9ed1f5fb6981fb54644184766c44a3cb93691e'
)
$ErrorActionPreference = 'Stop'
$repositoryRoot = Split-Path -Parent $PSScriptRoot
$vendorRoot = [IO.Path]::GetFullPath((Join-Path $repositoryRoot 'native/vendor/CyUI'))
$sourceRoot = (Resolve-Path -LiteralPath $SourceRepository).ProviderPath
$commit = (& git -c 'safe.directory=*' -C $sourceRoot rev-parse "$Revision^{commit}").Trim()
if ($LASTEXITCODE -ne 0 -or $commit -ne $Revision) { throw 'An exact CyUI commit is required.' }
# Refuse to overwrite application patches or another contributor's in-progress edits.
$lockPath = Join-Path $repositoryRoot 'native/cyui.lock.json'
if (Test-Path -LiteralPath $vendorRoot) {
    if (-not (Test-Path -LiteralPath $lockPath)) { throw 'Existing CyUI snapshot has no lock; preserve and review it before updating.' }
    $previous = Get-Content -LiteralPath $lockPath -Raw | ConvertFrom-Json
    $existing = @(Get-ChildItem -LiteralPath $vendorRoot -Recurse -File)
    if ($existing.Count -ne @($previous.files.PSObject.Properties).Count) { throw 'CyUI snapshot file set was modified; preserve local adaptations before updating.' }
    foreach ($file in $existing) {
        $relative = [IO.Path]::GetRelativePath($vendorRoot, $file.FullName).Replace('\', '/')
        $expected = $previous.files.PSObject.Properties[$relative]
        if (-not $expected -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected.Value) {
            throw "CyUI snapshot was modified: $relative. Preserve local adaptations before updating."
        }
    }
}
$paths = @('CMakeLists.txt', 'LICENSE', 'THIRD_PARTY_NOTICES.md', 'include', 'src', 'third_party', 'docs', 'data', 'locales')
$staging = Join-Path $repositoryRoot ('artifacts/cyui-snapshot-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $staging -Force | Out-Null
$archive = Join-Path $staging 'source.tar'
& git -c 'safe.directory=*' -C $sourceRoot archive --format=tar "--output=$archive" $commit -- @paths
if ($LASTEXITCODE -ne 0) { throw 'CyUI archive failed.' }
$export = Join-Path $staging 'export'
New-Item -ItemType Directory -Path $export -Force | Out-Null
& tar -xf $archive -C $export
if ($LASTEXITCODE -ne 0) { throw 'CyUI extraction failed.' }
# This directory contains only the dependency snapshot, never application files.
if ($vendorRoot -ne [IO.Path]::GetFullPath((Join-Path $repositoryRoot 'native/vendor/CyUI'))) { throw 'Unexpected vendor target.' }
if (Test-Path -LiteralPath $vendorRoot) {
    foreach ($oldFile in Get-ChildItem -LiteralPath $vendorRoot -Recurse -File) {
        $relative = [IO.Path]::GetRelativePath($vendorRoot, $oldFile.FullName)
        if (-not (Test-Path -LiteralPath (Join-Path $export $relative))) { Remove-Item -LiteralPath $oldFile.FullName }
    }
}
New-Item -ItemType Directory -Path $vendorRoot -Force | Out-Null
Copy-Item -Path (Join-Path $export '*') -Destination $vendorRoot -Recurse -Force
$files = [ordered]@{}
Get-ChildItem -LiteralPath $vendorRoot -Recurse -File | Sort-Object FullName | ForEach-Object {
    $relative = [IO.Path]::GetRelativePath($vendorRoot, $_.FullName).Replace('\', '/')
    $files[$relative] = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
}
$lock = [ordered]@{
    repository = 'https://github.com/MrMybal/CyUI'
    commit = $commit
    tree = (& git -c 'safe.directory=*' -C $sourceRoot rev-parse "$commit^{tree}").Trim()
    archiveSha256 = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
    paths = $paths
    files = $files
}
$lock | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $lockPath -Encoding utf8NoBOM
Write-Output "CyUI snapshot: $commit ($($files.Count) files)"
