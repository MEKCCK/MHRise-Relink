param(
    [string]$Out = 'D:/Temp/Codex/rise-touch-modules-20261127/tests',
    [string]$Jdk = 'D:/Tools/jdk-21.0.12.1+1',
    [string]$Sdk = 'D:/Android/Sdk'
)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$Out = [IO.Path]::GetFullPath($Out)
if (-not $Out.StartsWith('D:', [StringComparison]::OrdinalIgnoreCase)) { throw 'Test outputs must be on D:.' }
$env:TEMP = $Out
$env:TMP = $Out
New-Item -ItemType Directory -Force -Path "$Out/java", "$Out/lua", "$Out/include" | Out-Null
Push-Location $Out
try {
    function Check([string]$what) { if ($LASTEXITCODE -ne 0) { throw "$what failed ($LASTEXITCODE)" } }
    $src = "$root/android/java/io/github/iamwilmar/mhriseport"
    $jar = "$Sdk/platforms/android-33/android.jar"
    $classes = @('Controls', 'RiseItemBarTouch', 'RiseAutoZr', 'RiseTargetLock', 'RiseMenuTouch', 'RiseButtonPulse') |
        ForEach-Object { "$src/$_.java" }
    & "$Jdk/bin/javac.exe" -encoding UTF-8 -cp $jar -d "$Out/java" @classes "$PSScriptRoot/RiseItemBarTouchTest.java" "$PSScriptRoot/RiseTouchModulesTest.java"
    Check 'Java compile'
    foreach ($test in @('RiseItemBarTouchTest', 'RiseTouchModulesTest')) {
        & "$Jdk/bin/java.exe" -cp "$Out/java;$jar" "io.github.iamwilmar.mhriseport.$test"
        Check $test
    }
    $ndk = "$Sdk/ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/sysroot/usr/include"
    foreach ($folder in @('vulkan', 'vk_video')) { Copy-Item -LiteralPath "$ndk/$folder" -Destination "$Out/include" -Recurse -Force }
    & cl.exe /nologo /std:c++20 /EHsc /I "$root/runtime/src" /I "$Out/include" "$PSScriptRoot/mhgu_display_test.cpp" "$root/runtime/src/nnsdk/nvn/mhgu_display.cpp" "/Fo$Out/" "/Fe$Out/mhgu_display_test.exe"
    Check 'Display test compile'
    & "$Out/mhgu_display_test.exe"; Check 'Display test'
    & cl.exe /nologo /std:c++20 /EHsc /I "$root/runtime/src" "$PSScriptRoot/game_profile_test.cpp" "/Fo$Out/" "/Fe$Out/game_profile_test.exe"
    Check 'Game profile compile'
    & "$Out/game_profile_test.exe"; Check 'Game profile test'
    $lua = "$root/build/android-release-Ninja/_deps/lua54-src/src"
    $sources = Get-ChildItem -LiteralPath $lua -Filter '*.c' | Where-Object { $_.Name -notin @('lua.c', 'luac.c') } | ForEach-Object { $_.FullName }
    if ($sources.Count -lt 20) { throw 'Configure the Android Lua build before running these tests.' }
    & cl.exe /nologo /O2 /c /TC /D_CRT_SECURE_NO_WARNINGS /I $lua @sources "/Fo$Out/lua/" *> "$Out/lua-build.log"
    Check 'Host Lua compile'
    $objects = Get-ChildItem "$Out/lua/*.obj" | ForEach-Object { $_.FullName }
    & lib.exe /nologo "/OUT:$Out/lua-host.lib" @objects
    Check 'Host Lua library'
    & cl.exe /nologo /std:c++20 /EHsc /I "$root/runtime/src" /I $lua "$PSScriptRoot/rise_touch_test.cpp" "$Out/lua-host.lib" "/Fo$Out/" "/Fe$Out/rise_touch_test.exe"
    Check 'Built-in touch tests compile'
    & "$Out/rise_touch_test.exe"; Check 'Built-in touch tests'
    Write-Output 'Touch/display/profile host tests passed. No device used.'
} finally { Pop-Location }
