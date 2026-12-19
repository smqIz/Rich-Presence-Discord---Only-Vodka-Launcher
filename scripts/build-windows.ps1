param([string]$SdkPackage = "", [string]$BuildDirectory = "")
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot 'test-locales.ps1')
$build = if ($BuildDirectory) { [IO.Path]::GetFullPath($BuildDirectory) } else { Join-Path $root '.build' }
New-Item -ItemType Directory -Force $build | Out-Null
$package = Join-Path $build 'webview2.nupkg'
$sdk = Join-Path $build 'webview2'
$hash = 'E36E2B9865345BE9BBE06DC733AB3E32F3C365AF2119D22C53CEEF4605439332A0EBBAB91E9DADEEABB37445D6AA1D4A9287D41E4720C078F6759B6CD5F0D1D1'
if ($SdkPackage) { Copy-Item -LiteralPath $SdkPackage -Destination $package -Force }
if (-not (Test-Path $package)) {
    Invoke-WebRequest -UseBasicParsing -Uri 'https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.4402.50/microsoft.web.webview2.1.0.4402.50.nupkg' -OutFile $package
}
if ((Get-FileHash $package -Algorithm SHA512).Hash -ne $hash) { throw 'WebView2 SDK checksum mismatch.' }
if (-not (Test-Path (Join-Path $sdk 'build/native/include/WebView2.h'))) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::ExtractToDirectory($package, $sdk)
}
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (-not (Test-Path $vswhere)) { throw 'Visual Studio Build Tools x64 are required.' }
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual C++ build tools not found.' }
$vc = Join-Path $vs 'VC/Auxiliary/Build/vcvars64.bat'
$native = Join-Path $sdk 'build/native'
$batch = Join-Path $build 'compile.cmd'
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$version = (Get-Content -Raw (Join-Path $root 'VERSION')).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid VERSION.' }
$channel = (Get-Content -Raw (Join-Path $root 'CHANNEL')).Trim()
if ($channel -notmatch '^(stable|rc\.\d+)$') { throw 'Invalid CHANNEL.' }
$versionSource = Join-Path $build 'BuildVersion.cs'
$display = if ($channel -eq 'stable') { $version } else { "$version-$channel" }
[IO.File]::WriteAllText($versionSource, "internal static class BuildVersion { internal const string Value = `"$version`", Display = `"$display`"; }", [Text.Encoding]::ASCII)
& $compiler /nologo /target:winexe /platform:anycpu /optimize+ /utf8output /reference:System.dll /reference:System.Core.dll /reference:System.Windows.Forms.dll /reference:System.Web.Extensions.dll "/out:$build\PresenceUpdater.exe" (Join-Path $root 'setup\PresenceUpdater.cs') $versionSource
if ($LASTEXITCODE -ne 0) { throw 'Updater compilation failed.' }
$updaterTest = Start-Process -FilePath (Join-Path $build 'PresenceUpdater.exe') -ArgumentList '--self-test' -Wait -PassThru
if ($updaterTest.ExitCode -ne 0) { throw 'Updater simulation failed.' }
$resourceScript = Join-Path $build 'application.rc'
$resourcePath = (Join-Path $build 'PresenceUpdater.exe').Replace('\','\\')
$rc = [IO.File]::ReadAllText((Join-Path $root 'src\ui.rc')) + "`r`n105 RCDATA `"$resourcePath`"`r`n"
[IO.File]::WriteAllText($resourceScript, $rc, [Text.Encoding]::ASCII)
$commands = @"
@echo off
call "$vc" >nul
if errorlevel 1 exit /b 1
cd /d "$root"
rc /nologo /fo "$build\ui.res" "$resourceScript"
if errorlevel 1 exit /b 1
cl /nologo /c /MT /O2 /W3 /utf-8 src\web_bridge.c /Fo"$build\bridge.obj"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /std:c++17 /MT /O2 /W3 /utf-8 /I"$native\include" src\web_host.cpp "$build\bridge.obj" "$build\ui.res" /Fo"$build\host.obj" /Fe"$build\DiscordPresence.exe" /link /SUBSYSTEM:WINDOWS "$native\x64\WebView2LoaderStatic.lib" ole32.lib oleaut32.lib user32.lib gdi32.lib shell32.lib shlwapi.lib version.lib advapi32.lib
if errorlevel 1 exit /b 1
cl /nologo /MT /O2 /utf-8 /D_CRT_SECURE_NO_WARNINGS src\tests.c /Fo"$build\tests.obj" /Fe"$build\presence-tests.exe" /link user32.lib gdi32.lib version.lib
if errorlevel 1 exit /b 1
exit /b 0
"@
Set-Content -LiteralPath $batch -Value $commands -Encoding ASCII
& $batch
if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
Push-Location $build
try {
    & .\presence-tests.exe
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }
    $test = Start-Process -FilePath '.\DiscordPresence.exe' -ArgumentList '--self-test' -Wait -PassThru
    if ($test.ExitCode -ne 0) { throw 'HTML resource test failed.' }
} finally { Pop-Location }
Write-Host "Built $build\DiscordPresence.exe"
