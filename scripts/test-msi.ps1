param([Parameter(Mandatory=$true)][string]$Msi)
$ErrorActionPreference = 'Stop'
$package = (Resolve-Path -LiteralPath $Msi).Path
$install = Join-Path $env:LOCALAPPDATA 'DiscordPresence'
$desktop = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'GTA VI Discord Presence.lnk'
if ((Test-Path -LiteralPath (Join-Path $install 'DiscordPresence.exe')) -or
    (Test-Path -LiteralPath (Join-Path $install 'LauncherManager.exe'))) {
    throw 'MSI smoke test requires a runner without an existing installation.'
}

$mods = Join-Path $env:RUNNER_TEMP 'presence-smoke/mods'
New-Item -ItemType Directory -Force $mods | Out-Null
$installed = $false
try {
    $result = Start-Process msiexec.exe -ArgumentList "/i `"$package`" /qn /norestart" -PassThru -Wait
    if ($result.ExitCode -ne 0) { throw "Fresh installation failed: $($result.ExitCode)" }
    $installed = $true
    foreach ($path in @('DiscordPresence.exe', 'LauncherManager.exe', 'payload/DiscordPresenceData.asi', 'payload/ViceHook.dll')) {
        if (!(Test-Path -LiteralPath (Join-Path $install $path))) { throw "Missing installed file: $path" }
    }
    if (!(Test-Path -LiteralPath $desktop)) { throw 'Desktop shortcut missing.' }
    foreach ($exe in @('DiscordPresence.exe', 'LauncherManager.exe')) {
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
    $catalogue = Join-Path $install 'interior-names-v2.tsv'
    if (!(Test-Path -LiteralPath $catalogue) -or (Get-Content -LiteralPath $catalogue).Count -ne 1225) {
        throw 'Verified interior catalogue was not populated.'
    }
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
