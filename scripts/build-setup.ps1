param([string]$Application = "", [string]$BuildDirectory = "", [Parameter(Mandatory=$true)][string]$ViceHookRelease)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = if ($BuildDirectory) { [IO.Path]::GetFullPath($BuildDirectory) } else { Join-Path $root '.build' }
if (-not $Application) { $Application = Join-Path $build 'DiscordPresence.exe' }
if (-not (Test-Path -LiteralPath $Application -PathType Leaf)) { throw 'Compilez d’abord DiscordPresence.exe.' }
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $compiler)) { throw '.NET Framework 4 x64 est nécessaire pour compiler le setup.' }
$applicationPath = (Resolve-Path -LiteralPath $Application).Path
$source = Join-Path $root 'setup\Setup.cs'
$output = Join-Path $build 'DiscordPresence-Setup.exe'
$release = (Resolve-Path -LiteralPath $ViceHookRelease).Path
$resources = @(
    "/resource:$applicationPath,DiscordPresence.exe",
    "/resource:$build\DiscordPresenceData.asi,DiscordPresenceData.asi",
    "/resource:$release\bin\ViceHook.dll,ViceHook.dll",
    "/resource:$release\LICENSE,ViceHook-LICENSE.txt",
    "/resource:$release\NOTICE.md,ViceHook-NOTICE.md"
)
& $compiler /nologo /target:winexe /platform:anycpu /optimize+ /utf8output /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:Microsoft.CSharp.dll /reference:System.dll /reference:System.Core.dll @resources "/out:$output" $source (Join-Path $root 'setup\Languages.cs') (Join-Path $build 'BuildVersion.cs')
if ($LASTEXITCODE -ne 0) { throw 'Compilation du setup impossible.' }
$test = Start-Process -FilePath $output -ArgumentList '--self-test' -Wait -PassThru
if ($test.ExitCode -ne 0) { throw 'Setup resource test failed.' }
Write-Host "Setup créé : $output"
