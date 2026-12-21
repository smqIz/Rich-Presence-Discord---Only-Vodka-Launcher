param([Parameter(Mandatory=$true)][string]$Msi)
$ErrorActionPreference = 'Stop'
$package = (Resolve-Path -LiteralPath $Msi).Path
$install = Join-Path $env:LOCALAPPDATA 'DiscordPresence'
$desktop = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'GTA VI Discord Presence.lnk'
$uninstallMenu = Join-Path ([Environment]::GetFolderPath('Programs')) 'Uninstall Discord Presence.lnk'
$startup = Join-Path ([Environment]::GetFolderPath('Startup')) 'Discord Presence.lnk'
if ((Test-Path -LiteralPath (Join-Path $install 'DiscordPresence.exe')) -or
    (Test-Path -LiteralPath (Join-Path $install 'LauncherManager.exe'))) {
    throw 'MSI smoke test requires a runner without an existing installation.'
}
if (Test-Path -LiteralPath $startup) { throw 'MSI smoke test requires no pre-existing startup shortcut.' }

$mods = Join-Path $env:RUNNER_TEMP 'presence-smoke/mods'
$web = Join-Path $env:LOCALAPPDATA 'DiscordPresenceWeb'
New-Item -ItemType Directory -Force $mods | Out-Null
$installed = $false
try {
    $startupShell = New-Object -ComObject WScript.Shell
    $legacy = $startupShell.CreateShortcut($startup)
    $legacy.TargetPath = Join-Path $install 'DiscordPresence.exe'
    $legacy.Arguments = '--background'
    $legacy.Save()
    $result = Start-Process msiexec.exe -ArgumentList "/i `"$package`" /qn /norestart" -PassThru -Wait
    if ($result.ExitCode -ne 0) { throw "Fresh installation failed: $($result.ExitCode)" }
    $installed = $true
    foreach ($path in @('DiscordPresence.exe', 'LauncherManager.exe', 'DiscordPresence-Uninstall.exe', 'payload/DiscordPresenceData.asi', 'payload/ViceHook.dll', 'payload/VehicleData-LICENSE.txt')) {
        if (!(Test-Path -LiteralPath (Join-Path $install $path))) { throw "Missing installed file: $path" }
    }
    if (!(Test-Path -LiteralPath $desktop)) { throw 'Desktop shortcut missing.' }
    if (!(Test-Path -LiteralPath $uninstallMenu)) { throw 'Uninstall Start menu shortcut missing.' }
    if (Test-Path -LiteralPath $startup) { throw 'Legacy startup shortcut was not removed.' }
    foreach ($exe in @('DiscordPresence.exe', 'LauncherManager.exe', 'DiscordPresence-Uninstall.exe')) {
        $result = Start-Process (Join-Path $install $exe) -ArgumentList '--self-test' -PassThru -Wait
        if ($result.ExitCode -ne 0) { throw "$exe failed its installed self-test." }
    }
    Copy-Item -LiteralPath (Join-Path $install 'payload/ViceHook.dll') -Destination $mods
    Set-Content -LiteralPath (Join-Path $mods 'unrelated.asi') -Value 'Preserve this fixture.'
    Set-Content -LiteralPath (Join-Path $install 'selected-launcher.txt') -Value $mods -Encoding unicode
    $manager = Join-Path $install 'LauncherManager.exe'
    $result = Start-Process $manager -ArgumentList '--sync-modules' -PassThru -Wait
    if ($result.ExitCode -ne 0) { throw 'Module synchronization failed.' }
    if ((Get-FileHash (Join-Path $mods 'DiscordPresenceData.asi')).Hash -ne
        (Get-FileHash (Join-Path $install 'payload/DiscordPresenceData.asi')).Hash) { throw 'Installed module differs from MSI payload.' }
    Copy-Item (Join-Path $mods 'DiscordPresenceData.asi') (Join-Path $mods 'DiscordPresenceData.asi.previous')
    Set-Content -LiteralPath (Join-Path $mods 'DiscordPresenceData.asi.new') -Value 'Unknown file must survive.'
    Set-Content -LiteralPath (Join-Path $mods 'discord_presence.json') -Value '{"provider":"DiscordPresenceData","activity":{"mode":"loading"}}'
    Set-Content -LiteralPath (Join-Path $mods 'discord_presence.json.tmp') -Value '{"provider":"OtherProvider"}'
    Set-Content -LiteralPath (Join-Path $install 'preferences.ini') -Value '[presence]'
    Set-Content -LiteralPath (Join-Path $install 'user-file.txt') -Value 'Preserve this fixture.'
    New-Item -ItemType Directory -Force (Join-Path $web 'EBWebView/Default'), (Join-Path $web 'ui-2.4.33') | Out-Null
    Set-Content -LiteralPath (Join-Path $web 'EBWebView/Default/cache') -Value 'Generated WebView fixture.'
    Set-Content -LiteralPath (Join-Path $web 'ui-2.4.33/index.html') -Value 'Generated UI fixture.'
    Set-Content -LiteralPath (Join-Path $web 'user-file.txt') -Value 'Preserve this fixture too.'

    # Run the same dedicated uninstaller shipped with the release, from outside the install directory.
    $uninstaller = Join-Path $env:RUNNER_TEMP 'DiscordPresence-Uninstall.exe'
    Copy-Item -LiteralPath (Join-Path $install 'DiscordPresence-Uninstall.exe') -Destination $uninstaller -Force
    $result = Start-Process $uninstaller -ArgumentList '--quiet' -PassThru -Wait
    if ($result.ExitCode -ne 0) { throw "Dedicated uninstaller failed: $($result.ExitCode)" }
    $installed = $false
    foreach ($removed in @((Join-Path $mods 'DiscordPresenceData.asi'), (Join-Path $mods 'DiscordPresenceData.asi.previous'),
        (Join-Path $mods 'discord_presence.json'), (Join-Path $install 'DiscordPresence.exe'), (Join-Path $install 'DiscordPresence-Uninstall.exe'),
        (Join-Path $install 'preferences.ini'), (Join-Path $install 'module-install.txt'), (Join-Path $web 'EBWebView'), (Join-Path $web 'ui-2.4.33/index.html'), $desktop, $uninstallMenu)) {
        if (Test-Path -LiteralPath $removed) { throw "Uninstaller left owned file: $removed" }
    }
    foreach ($preserved in @((Join-Path $mods 'unrelated.asi'), (Join-Path $mods 'ViceHook.dll'), (Join-Path $mods 'DiscordPresenceData.asi.new'),
        (Join-Path $mods 'discord_presence.json.tmp'), (Join-Path $install 'user-file.txt'), (Join-Path $web 'user-file.txt'))) {
        if (!(Test-Path -LiteralPath $preserved)) { throw "Uninstaller removed unrelated file: $preserved" }
    }
    $result = Start-Process $uninstaller -ArgumentList '--quiet' -PassThru -Wait
    if ($result.ExitCode -ne 0) { throw 'Repeated uninstall was not idempotent.' }
    $result = Start-Process msiexec.exe -ArgumentList "/i `"$package`" /qn /norestart" -PassThru -Wait
    if ($result.ExitCode -ne 0) { throw 'Reinstallation failed.' }
    $installed = $true
    Set-Content -LiteralPath (Join-Path $install 'preferences.ini') -Value '[presence]'
    Remove-Item -LiteralPath (Join-Path $install 'LauncherManager.exe') -Force
    $result = Start-Process $uninstaller -ArgumentList '--quiet' -PassThru -Wait
    if ($result.ExitCode -ne 0 -or (Test-Path -LiteralPath (Join-Path $install 'preferences.ini'))) { throw 'Cleanup without installed manager failed.' }
    $installed = $false
}
finally {
    if ($installed) {
        $result = Start-Process msiexec.exe -ArgumentList "/x `"$package`" /qn /norestart" -PassThru -Wait
        if ($result.ExitCode -ne 0) { throw "MSI removal failed: $($result.ExitCode)" }
        if ((Test-Path -LiteralPath (Join-Path $mods 'DiscordPresenceData.asi')) -or
            !(Test-Path -LiteralPath (Join-Path $mods 'unrelated.asi')) -or
            (Test-Path -LiteralPath $desktop)) { throw 'MSI removal did not preserve unrelated files or remove owned components.' }
    }
}

