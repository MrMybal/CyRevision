param([Parameter(Mandatory)][string]$Ndk,[string]$QuickJsSource,[string]$Adb='adb',[switch]$WithoutCodeMode)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$cmake=Get-Command cmake -ErrorAction SilentlyContinue
if(-not $cmake){
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $cmakePath=Join-Path $vs 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
}else{$cmakePath=$cmake.Source}
$ninja=Join-Path (Split-Path (Split-Path (Split-Path $cmakePath))) 'Ninja/ninja.exe'
$mode=if($WithoutCodeMode){'off'}else{'on'}
$build=Join-Path $root "artifacts/cymcp-080/android-$mode"
& python (Join-Path $root 'scripts/verify-cymcp-snapshot.py')
if($LASTEXITCODE -ne 0){throw 'SDK snapshot mismatch.'}
$configure=@('-S',(Join-Path $root 'native/vendor/CyMCPSDK'),'-B',$build,'-G','Ninja',"-DCMAKE_MAKE_PROGRAM=$ninja","-DCMAKE_TOOLCHAIN_FILE=$Ndk/build/cmake/android.toolchain.cmake",'-DANDROID_ABI=arm64-v8a','-DANDROID_PLATFORM=android-26','-DCMAKE_BUILD_TYPE=Release',"-DCYMCP_BUILD_CODE_MODE=$((!$WithoutCodeMode).ToString().ToUpperInvariant())",'-DCYMCP_BUILD_PLATFORM=OFF','-DCYMCP_BUILD_HTTP=OFF','-DCYMCP_BUILD_MCP=OFF','-DCYMCP_BUILD_AI=OFF','-DCYMCP_BUILD_LOCAL=OFF','-DCYMCP_BUILD_EXAMPLES=OFF','-DCYMCP_BUILD_TESTS=ON','-DCYMCP_ENABLE_INSIGHT=OFF')
if($QuickJsSource){$configure+="-DCYMCP_QUICKJS_SOURCE_DIR=$QuickJsSource"}
& $cmakePath @configure
if($LASTEXITCODE -ne 0){throw 'Android configuration failed.'}
$tests=@('cymcp_core_tests','cymcp_resource_tests','cymcp_documentation_tests','cymcp_optional_core_tests','cymcp_insight_tests')
if(-not $WithoutCodeMode){$tests+='cymcp_code_mode_tests'}
& $cmakePath --build $build --parallel 4 --target @tests
if($LASTEXITCODE -ne 0){throw 'Android compilation failed.'}
$remote='/data/local/tmp/cyrevision-sdk-'+[Guid]::NewGuid().ToString('N')
& $Adb shell mkdir $remote
if($LASTEXITCODE -ne 0){throw 'An authorized ARM64 Android device is required.'}
try{
    foreach($test in $tests){
        & $Adb push (Join-Path $build $test) "$remote/$test"
        if($LASTEXITCODE -ne 0){throw "Cannot deploy $test"}
        & $Adb shell chmod 700 "$remote/$test"
        & $Adb shell "cd $remote && ./$test"
        if($LASTEXITCODE -ne 0){throw "Android test failed: $test"}
    }
}finally{
    # Only the unique, literal test directory created above is removed.
    & $Adb shell rm -r $remote
}
