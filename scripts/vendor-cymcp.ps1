param([string]$Source = '../CyMCPSDK', [string]$Revision = '35d2d4fd85982d3d0ba278594e85fa37f325b4f2', [switch]$Update)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ($Revision -notmatch '^[0-9a-f]{40}$') { throw 'Use a full exact CyMCPSDK commit.' }
$sourcePath = if ([IO.Path]::IsPathRooted($Source)) { $Source } else { Join-Path $root $Source }
if (-not (Test-Path -LiteralPath $sourcePath)) {
    $sourcePath = Join-Path $root 'artifacts/cymcp-source'
    if (-not (Test-Path -LiteralPath $sourcePath)) {
        & git clone 'https://github.com/MrMybal/CyMCPSDK' $sourcePath
        if ($LASTEXITCODE -ne 0) { throw 'Cannot access CyMCPSDK sources.' }
    }
}
$sourcePath = (Resolve-Path -LiteralPath $sourcePath).ProviderPath
$resolvedRevision = & git -c "safe.directory=$($sourcePath.Replace('\', '/'))" -C $sourcePath rev-parse "$Revision`^{commit}"
if ($LASTEXITCODE -ne 0 -or $resolvedRevision.Trim() -ne $Revision) { throw 'Use an exact available CyMCPSDK commit.' }
if (& git -c "safe.directory=$($sourcePath.Replace('\', '/'))" -C $sourcePath status --porcelain --untracked-files=no) { throw 'Preserve local SDK edits before snapshotting.' }
$target = Join-Path $root 'native/vendor/CyMCPSDK'
if (Test-Path -LiteralPath $target) {
    if (-not $Update) { throw 'The SDK snapshot already exists; use -Update after reviewing the new revision.' }
    $oldLock = Get-Content -LiteralPath (Join-Path $root 'native/cymcp.lock.json') -Raw | ConvertFrom-Json
    $oldFiles = @($oldLock.files.PSObject.Properties.Name)
    foreach ($file in Get-ChildItem -LiteralPath $target -Recurse -File) {
        $relative = [IO.Path]::GetRelativePath($target, $file.FullName).Replace('\', '/')
        if ($relative -notin $oldFiles -or (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -ne $oldLock.files.$relative) {
            throw 'Preserve local vendored SDK changes before updating.'
        }
    }
}
$archive = Join-Path $root 'artifacts/cymcp-source.zip'
New-Item -ItemType Directory -Path (Split-Path -Parent $archive) -Force | Out-Null
& git -c "safe.directory=$($sourcePath.Replace('\', '/'))" -C $sourcePath archive --format=zip --output $archive $Revision CMakeLists.txt include src cmake third_party LICENSE THIRD_PARTY_NOTICES.md README.md VERSION.md
if ($LASTEXITCODE -ne 0) { throw 'SDK snapshot failed.' }
Expand-Archive -LiteralPath $archive -DestinationPath $target -Force
$hashes = [ordered]@{}
Get-ChildItem -LiteralPath $target -File -Recurse | Sort-Object FullName | ForEach-Object {
    $relative = [IO.Path]::GetRelativePath($target, $_.FullName).Replace('\', '/')
    $hashes[$relative] = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
}
$versionMatch = [regex]::Match((Get-Content -LiteralPath (Join-Path $target 'CMakeLists.txt') -Raw), 'project\(CyMCPSDK VERSION ([0-9.]+) ')
if (-not $versionMatch.Success) { throw 'Cannot read the SDK source version.' }
$manifest = [ordered]@{version=$versionMatch.Groups[1].Value;revision=$Revision;repository='https://github.com/MrMybal/CyMCPSDK';modules=@('Core','Platform','Http','MCP','AI');files=$hashes}
[IO.File]::WriteAllText((Join-Path $root 'native/cymcp.lock.json'), ($manifest | ConvertTo-Json -Depth 6) + "`n", [Text.UTF8Encoding]::new($false))
Write-Output "CyMCPSDK snapshot: $Revision"
