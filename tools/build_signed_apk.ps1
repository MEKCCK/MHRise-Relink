[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$signingDir = 'D:\Tools\MHRiseSigning'
$propertiesPath = Join-Path $signingDir 'keystore.properties'
$keystorePath = Join-Path $signingDir 'mhgu.keystore'
$sdkPath = 'D:\Android\Sdk'
$ndkPath = Join-Path $sdkPath 'ndk\28.2.13676358'
$gitDir = 'C:\Program Files\Git'
$bash = Join-Path $gitDir 'bin\bash.exe'
$cygpath = Join-Path $gitDir 'usr\bin\cygpath.exe'

foreach ($path in @($propertiesPath, $keystorePath, $ndkPath, $bash, $cygpath)) {
    if (-not (Test-Path -LiteralPath $path)) { throw "Required signing/build file is missing: $path" }
}

$properties = @{}
foreach ($line in [IO.File]::ReadAllLines($propertiesPath)) {
    $line = $line.Trim()
    if (-not $line -or $line.StartsWith('#') -or $line.StartsWith('!')) { continue }
    $separator = $line.IndexOf('=')
    if ($separator -lt 1) { throw 'Invalid signing properties file.' }
    $properties[$line.Substring(0, $separator).Trim()] = $line.Substring($separator + 1).Trim()
}
if (-not $properties.storePassword -or -not $properties.keyPassword -or
    -not $properties.keyAlias -or $properties.storePassword -ne $properties.keyPassword) {
    throw 'Signing properties are incomplete or use separate key and store passwords.'
}
if ([IO.Path]::GetFullPath($properties.storeFile) -ne [IO.Path]::GetFullPath($keystorePath)) {
    throw 'Signing properties point to a different keystore.'
}

$buildRoot = [IO.Path]::GetFullPath((Join-Path $root 'build'))
$apkPath = [IO.Path]::GetFullPath((Join-Path $buildRoot 'mhriseport-jp-mod-adapt-signed.apk'))
if (-not $apkPath.StartsWith($buildRoot + [IO.Path]::DirectorySeparatorChar,
        [StringComparison]::OrdinalIgnoreCase)) {
    throw 'APK output must remain inside the repository build directory.'
}
function ConvertTo-BashPath([string] $path, [string] $mode = '-m') {
    $result = & $cygpath $mode $path
    if ($LASTEXITCODE -ne 0) { throw 'Could not resolve a Git Bash path.' }
    return $result.Trim()
}

$names = @('ANDROID_HOME', 'ANDROID_SDK_ROOT', 'NDK_DIR', 'BUILD_ROOT', 'APK_OUT',
    'RELEASE', 'LUA_LAB', 'FFMPEG', 'KEYSTORE', 'KS_PASS', 'KEY_ALIAS', 'CMAKE_GENERATOR')
$previous = @{}
foreach ($name in $names) { $previous[$name] = [Environment]::GetEnvironmentVariable($name, 'Process') }
try {
    $env:ANDROID_HOME = ConvertTo-BashPath $sdkPath
    $env:ANDROID_SDK_ROOT = $env:ANDROID_HOME
    $env:NDK_DIR = ConvertTo-BashPath $ndkPath
    $env:BUILD_ROOT = ConvertTo-BashPath $buildRoot
    $env:APK_OUT = ConvertTo-BashPath $apkPath
    $env:KEYSTORE = ConvertTo-BashPath $keystorePath
    $env:KS_PASS = $properties.storePassword
    $env:KEY_ALIAS = $properties.keyAlias
    $env:RELEASE = '1'
    $env:LUA_LAB = '1'
    $env:FFMPEG = '1'
    $env:CMAKE_GENERATOR = 'Ninja'
    $repoPosix = ConvertTo-BashPath $root '-u'
    $repoPosix = $repoPosix.Replace("'", "'\''")
    & $bash -lc "cd '$repoPosix' && ./tools/build_apk.sh"
    if ($LASTEXITCODE -ne 0) { throw 'Signed APK build failed; see the build log reported above.' }
} finally {
    foreach ($name in $names) {
        if ($null -eq $previous[$name]) {
            Remove-Item "Env:\$name" -ErrorAction SilentlyContinue
        } else {
            [Environment]::SetEnvironmentVariable($name, $previous[$name], 'Process')
        }
    }
}
