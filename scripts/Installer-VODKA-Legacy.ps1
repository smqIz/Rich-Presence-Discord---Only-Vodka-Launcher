param([string]$ModsDirectory)
$ErrorActionPreference = 'Stop'
if (-not $ModsDirectory) {
    $ModsDirectory = Read-Host 'Chemin du dossier mods de VODKA'
}
$destination = (Resolve-Path -LiteralPath $ModsDirectory).Path
if ((Split-Path -Leaf $destination) -ine 'mods') {
    throw 'Indique le dossier mods existant de VODKA.'
}
$source = Join-Path $PSScriptRoot 'gta6_rpc.dll'
if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
    throw 'DLL de mise à jour absente.'
}
$target = Join-Path $destination 'gta6_rpc.dll'
if (Test-Path -LiteralPath $target) {
    $backup = $target + '.backup-' + [guid]::NewGuid().ToString('N')
    Copy-Item -LiteralPath $target -Destination $backup
    Write-Host "Sauvegarde créée : $backup"
}
Copy-Item -LiteralPath $source -Destination $target -Force
$ini = Join-Path $destination 'gta6_rpc.ini'
if (-not (Test-Path -LiteralPath $ini)) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'gta6_rpc.ini') -Destination $ini
} else {
    Write-Host 'Configuration existante conservée.'
}
Write-Host 'Mise à jour de la présence Discord terminée.'
