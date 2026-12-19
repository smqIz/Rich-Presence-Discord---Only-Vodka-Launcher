param([Parameter(Mandatory=$true)][string]$BuildDirectory)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
$compiler = Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
& $compiler /nologo /target:winexe /platform:anycpu /optimize+ /utf8output /define:LEGACY_BRIDGE /reference:System.dll /reference:System.Core.dll /reference:System.Windows.Forms.dll /reference:System.Web.Extensions.dll "/out:$build/DiscordPresence-Setup.exe" (Join-Path $root 'setup/PresenceUpdater.cs') (Join-Path $build 'BuildVersion.cs')
if ($LASTEXITCODE -ne 0) { throw 'Legacy bridge compilation failed.' }
$test = Start-Process -FilePath (Join-Path $build 'DiscordPresence-Setup.exe') -ArgumentList '--self-test' -Wait -PassThru
if ($test.ExitCode -ne 0) { throw 'Legacy bridge self-test failed.' }
