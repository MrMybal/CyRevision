param([string]$Configuration='Release',[string]$RuntimeIdentifier='win-x64',[string]$CurlRoot=$env:CURL_ROOT,[string]$CurlSource,[switch]$BuildTests,[switch]$WithoutCodeMode,[switch]$Insight,[string]$QuickJsSource,[string]$CyInsightSource,[string]$BuildDirectory,[string]$Destination)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if ($RuntimeIdentifier -ne 'win-x64') { throw 'Build this native SDK on its target platform; Windows supports win-x64.' }
$lock=Get-Content -LiteralPath (Join-Path $root 'native/cymcp.lock.json') -Raw | ConvertFrom-Json
foreach($entry in $lock.files.PSObject.Properties) {
    $file=Join-Path $root ('native/vendor/CyMCPSDK/'+$entry.Name)
    if (-not (Test-Path -LiteralPath $file) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -ne $entry.Value) { throw "SDK snapshot mismatch: $($entry.Name)" }
}
$cmakeCommand=Get-Command cmake -ErrorAction SilentlyContinue
$cmake=if($cmakeCommand){$cmakeCommand.Source}else{$null}
if (-not $cmake) {
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $installation=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $cmake=Join-Path $installation 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
}
if (-not (Test-Path -LiteralPath $cmake)) { throw 'CMake and Visual Studio C++ tools are required for CyMCPSDK.' }
if ($CurlSource) {
    $CurlSource=(Resolve-Path -LiteralPath $CurlSource).ProviderPath
    $curlBuild=Join-Path $root 'artifacts/cymcp-curl-build/win-x64'
    $CurlRoot=Join-Path $root '.tools/curl/win-x64'
    & $cmake -S $CurlSource -B $curlBuild -A x64 "-DCMAKE_INSTALL_PREFIX=$CurlRoot" -DBUILD_SHARED_LIBS=OFF -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DCURL_STATIC_CRT=ON -DCURL_USE_SCHANNEL=ON -DCURL_USE_OPENSSL=OFF -DCURL_ZLIB=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_NGHTTP2=OFF -DCURL_USE_LIBPSL=OFF -DCURL_USE_LIBSSH2=OFF -DCURL_DISABLE_LDAP=ON
    if ($LASTEXITCODE -ne 0) { throw 'libcurl configuration failed.' }
    & $cmake --build $curlBuild --config $Configuration --parallel 4
    if ($LASTEXITCODE -ne 0) { throw 'libcurl compilation failed.' }
    & $cmake --install $curlBuild --config $Configuration
    if ($LASTEXITCODE -ne 0) { throw 'libcurl installation failed.' }
}
$build=if($BuildDirectory){[IO.Path]::GetFullPath($BuildDirectory)}else{Join-Path $root 'artifacts/cymcp-build/win-x64'}
$destination=if($Destination){[IO.Path]::GetFullPath($Destination)}else{Join-Path $root 'artifacts/cymcp/win-x64'}
$configure=@('-S',(Join-Path $root 'native/CyRevision.CyMcp'),'-B',$build,'-A','x64',"-DCYREVISION_CYMCP_BUILD_TESTS=$($BuildTests.IsPresent.ToString().ToUpperInvariant())", "-DCYMCP_BUILD_CODE_MODE=$((!$WithoutCodeMode).ToString().ToUpperInvariant())", "-DCYMCP_ENABLE_INSIGHT=$($Insight.IsPresent.ToString().ToUpperInvariant())")
if($QuickJsSource){$configure+="-DCYMCP_QUICKJS_SOURCE_DIR=$((Resolve-Path -LiteralPath $QuickJsSource).ProviderPath)"}
if($CyInsightSource){$configure+="-DFETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB=$((Resolve-Path -LiteralPath $CyInsightSource).ProviderPath)"}
if (-not $CurlRoot) {
    $localCurl=Join-Path $root '.tools/curl/win-x64'
    if (Test-Path -LiteralPath (Join-Path $localCurl 'lib/cmake/CURL/CURLConfig.cmake')) { $CurlRoot=$localCurl }
}
if ($CurlRoot) {
    $CurlRoot=(Resolve-Path -LiteralPath $CurlRoot).ProviderPath
    $configure+="-DCURL_ROOT=$CurlRoot"
    $configure+="-DCURL_DIR=$(Join-Path $CurlRoot 'lib/cmake/CURL')"
    Write-Output "libcurl: $CurlRoot"
}
& $cmake @configure
if ($LASTEXITCODE -ne 0) { throw 'CyMCPSDK configuration failed.' }
& $cmake --build $build --config $Configuration --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'CyMCPSDK compilation failed.' }
& $cmake --install $build --config $Configuration --prefix $destination --component CyRevisionCyMcp
if ($LASTEXITCODE -ne 0) { throw 'CyMCPSDK installation failed.' }
if($BuildTests){
    & (Join-Path (Split-Path $cmake) 'ctest.exe') --test-dir $build -C $Configuration --output-on-failure --parallel 4
    if($LASTEXITCODE -ne 0){throw 'CyMCPSDK tests failed.'}
}
Write-Output (Join-Path $destination 'CyRevision.CyMcpNative.dll')
Write-Output "CyMCPSDK $($lock.version), source revision $($lock.revision)"
