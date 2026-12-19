$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$locales = [IO.File]::ReadAllText((Join-Path $root 'locales/interface.json')) | ConvertFrom-Json
$codes = @('fr','en','de','es','it','pt','pl','ru','uk','ja','ko','zh-CN','zh-TW','tr','nl','sv','da','fi','cs','hu','ro','vi','ar','hi','es-MX')
$reference = @($locales.fr.PSObject.Properties.Name)
if ($reference.Count -lt 100) { throw 'Incomplete interface translations.' }
foreach ($code in $codes) {
    $map = $locales.$code
    if (!$map) { throw "Missing language $code" }
    foreach ($key in $reference) {
        $property = $map.PSObject.Properties[$key]
        if (!$property -or [string]::IsNullOrWhiteSpace([string]$property.Value)) {
            throw "Missing interface translation in $code"
        }
    }
}
$html = [IO.File]::ReadAllText((Join-Path $root 'ui/index.html'))
if (($html.Split('__UI_LOCALES__').Count -lt 2) -or $html.Contains('id="preview"')) {
    throw 'Interface localization or automatic mode is missing.'
}
Write-Host 'PASS: 25 interface languages'
