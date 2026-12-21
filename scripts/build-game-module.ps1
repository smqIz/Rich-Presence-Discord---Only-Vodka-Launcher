param([Parameter(Mandatory=$true)][string]$Sdk)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sdkRoot = (Resolve-Path -LiteralPath $Sdk).Path
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual C++ x64 requis.' }
$vc = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$build = Join-Path $root '.build'
New-Item -ItemType Directory -Force $build | Out-Null
$batch = Join-Path $build 'compile-module.cmd'
@"
@echo off
call "$vc" >nul
if errorlevel 1 exit /b 1
cl /nologo /MT /O2 /EHsc /std:c++17 /utf-8 "$root\game-module\test_vehicle_identities.cpp" /Fo"$build\test_vehicle_identities.obj" /Fe"$build\test_vehicle_identities.exe"
if errorlevel 1 exit /b 1
"$build\test_vehicle_identities.exe"
if errorlevel 1 exit /b 1
cl /nologo /LD /MT /O2 /EHsc /std:c++17 /utf-8 /I"$sdkRoot\inc" "$root\game-module\presence_data.cpp" /Fo"$build\presence_data.obj" /Fe"$build\DiscordPresenceData.asi" /link /IMPLIB:"$build\DiscordPresenceData.lib" "$sdkRoot\lib\ViceHook.lib"
exit /b %errorlevel%
"@ | Set-Content -LiteralPath $batch -Encoding ASCII
& $batch
if ($LASTEXITCODE -ne 0) { throw 'Compilation du module impossible.' }
Write-Host "Module créé : $(Join-Path $build 'DiscordPresenceData.asi')"
