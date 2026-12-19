param([switch]$SansLancer, [switch]$SansRaccourci, [string]$Dossier)
$ErrorActionPreference = 'Stop'
$source = Join-Path $PSScriptRoot 'DiscordPresence.exe'
if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
    throw 'Placez ce script à côté de DiscordPresence.exe, dans le dossier extrait.'
}
$destination = if ($Dossier) { [IO.Path]::GetFullPath($Dossier) } else { Join-Path $env:LOCALAPPDATA 'DiscordPresence' }
New-Item -ItemType Directory -Path $destination -Force | Out-Null
$target = Join-Path $destination 'DiscordPresence.exe'
if ([IO.Path]::GetFullPath($source) -ne [IO.Path]::GetFullPath($target)) {
    if (Test-Path -LiteralPath $target -PathType Leaf) {
        $backup = Join-Path $destination ('DiscordPresence-' + [guid]::NewGuid().ToString() + '.backup')
        Copy-Item -LiteralPath $target -Destination $backup
    }
    Copy-Item -LiteralPath $source -Destination $target -Force
}
if (-not $SansRaccourci) {
    $programs = [Environment]::GetFolderPath('Programs')
    $shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $programs 'Discord Presence.lnk'))
    $shortcut.TargetPath = $target
    $shortcut.WorkingDirectory = $destination
    $shortcut.Save()
}
Write-Host 'Discord Presence est installé pour votre session Windows.'
if (-not $SansLancer) { Start-Process -FilePath $target -WorkingDirectory $destination }
