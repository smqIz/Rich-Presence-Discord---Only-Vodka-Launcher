param(
    [Parameter(Mandatory=$true)][string]$BuildDirectory,
    [Parameter(Mandatory=$true)][string]$ViceHookRelease,
    [Parameter(Mandatory=$true)][string]$ViceHookLoader,
    [Parameter(Mandatory=$true)][string]$WixBin
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = (Resolve-Path -LiteralPath $BuildDirectory).Path
$wix = (Resolve-Path -LiteralPath $WixBin).Path
$release = (Resolve-Path -LiteralPath $ViceHookRelease).Path
$loader = Join-Path (Resolve-Path -LiteralPath $ViceHookLoader).Path 'xinput1_4.dll'
if ((Get-FileHash $loader -Algorithm SHA256).Hash -ne 'E0C957F516BEA32BD6DDB811F2CF81D5678DC4EF9A07F939FDAF84A8EAD09C6A') {
    throw 'Unexpected ViceHook loader.'
}
$stage = Join-Path $build ('msi-stage-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force (Join-Path $stage 'payload') | Out-Null
Copy-Item -LiteralPath (Join-Path $build 'DiscordPresence.exe') -Destination $stage
Copy-Item -LiteralPath (Join-Path $build 'DiscordPresenceData.asi') -Destination (Join-Path $stage 'payload')
Copy-Item -LiteralPath (Join-Path $release 'bin/ViceHook.dll') -Destination (Join-Path $stage 'payload')
Copy-Item -LiteralPath (Join-Path $root 'docs/VISE-LICENSE.txt') -Destination (Join-Path $stage 'payload/VISE-LICENSE.txt')
$vehicleLicenses = (Get-Content (Join-Path $root 'docs/GTA6MASTER-LICENSE.txt') -Raw) + "`r`n`r`n" +
    (Get-Content (Join-Path $root 'docs/VI-PRESENCE-LICENSE.txt') -Raw)
Set-Content -LiteralPath (Join-Path $stage 'payload/VehicleData-LICENSE.txt') -Value $vehicleLicenses -Encoding utf8
Copy-Item -LiteralPath (Join-Path $release 'LICENSE') -Destination (Join-Path $stage 'payload/ViceHook-LICENSE.txt')
Copy-Item -LiteralPath (Join-Path $release 'NOTICE.md') -Destination (Join-Path $stage 'payload/ViceHook-NOTICE.md')
Copy-Item -LiteralPath $loader -Destination (Join-Path $stage 'payload/ViceHookLoader.dll')
$compiler = Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
& $compiler /nologo /target:winexe /platform:anycpu /optimize+ /utf8output /reference:System.dll /reference:System.Windows.Forms.dll "/out:$build/DiscordPresence-Uninstall.exe" (Join-Path $root 'setup/Uninstall.cs')
if ($LASTEXITCODE -ne 0) { throw 'Uninstaller compilation failed.' }
Copy-Item -LiteralPath (Join-Path $build 'DiscordPresence-Uninstall.exe') -Destination $stage
& $compiler /nologo /target:winexe /platform:anycpu /optimize+ /utf8output /reference:System.dll /reference:System.Core.dll /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:Microsoft.CSharp.dll /reference:System.Web.Extensions.dll "/out:$stage/LauncherManager.exe" (Join-Path $root 'setup/Setup.cs') (Join-Path $root 'setup/Languages.cs') (Join-Path $build 'BuildVersion.cs')
if ($LASTEXITCODE -ne 0) { throw 'Launcher manager compilation failed.' }
$managerTest = Start-Process -FilePath (Join-Path $stage "LauncherManager.exe") -ArgumentList "--self-test" -Wait -PassThru
if ($managerTest.ExitCode -ne 0) { throw "Staged launcher manager self-test failed." }
$version = (Get-Content -Raw (Join-Path $root 'VERSION')).Trim()
$obj = Join-Path $stage 'Presence.wixobj'
& (Join-Path $wix 'candle.exe') -nologo -arch x64 "-dVersion=$version" "-dStageDir=$stage" "-dIconFile=$(Join-Path $root 'art/gta-vi.ico')" -out $obj (Join-Path $root 'setup/Presence.wxs')
if ($LASTEXITCODE -ne 0) { throw 'WiX compilation failed.' }
$msi = Join-Path $build 'DiscordPresence-Setup.msi'
& (Join-Path $wix 'light.exe') -nologo -ext (Join-Path $wix 'WixUIExtension.dll') -sice:ICE91 -out $msi $obj
if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $msi)) { throw 'MSI linking failed.' }
Get-FileHash -LiteralPath $msi -Algorithm SHA256
