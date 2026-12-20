param([string]$Application = "", [string]$BuildDirectory = "", [Parameter(Mandatory=$true)][string]$ViceHookRelease, [Parameter(Mandatory=$true)][string]$ViceHookLoader)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = if ($BuildDirectory) { [IO.Path]::GetFullPath($BuildDirectory) } else { Join-Path $root '.build' }
if (-not $Application) { $Application = Join-Path $build 'DiscordPresence.exe' }
if (-not (Test-Path -LiteralPath $Application -PathType Leaf)) { throw 'Build DiscordPresence.exe first.' }
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $compiler)) { throw '.NET Framework 4 x64 est nécessaire pour compiler le setup.' }
$applicationPath = (Resolve-Path -LiteralPath $Application).Path
$source = Join-Path $root 'setup\Setup.cs'
$output = Join-Path $build 'DiscordPresence-Setup.exe'
$release = (Resolve-Path -LiteralPath $ViceHookRelease).Path
$loader = (Resolve-Path -LiteralPath (Join-Path $ViceHookLoader 'xinput1_4.dll')).Path
if ((Get-FileHash $loader -Algorithm SHA256).Hash -ne 'E0C957F516BEA32BD6DDB811F2CF81D5678DC4EF9A07F939FDAF84A8EAD09C6A') { throw 'Unexpected ViceHook loader' }
$payloads = @{
    'DiscordPresence.exe' = $applicationPath
    'DiscordPresenceData.asi' = (Join-Path $build 'DiscordPresenceData.asi')
    'ViceHook.dll' = (Join-Path $release 'bin/ViceHook.dll')
    'ViceHook-LICENSE.txt' = (Join-Path $release 'LICENSE')
    'ViceHook-NOTICE.md' = (Join-Path $release 'NOTICE.md')
    'ViceHookLoader.dll' = $loader
}
$resources = @()
foreach ($name in $payloads.Keys) {
    $compressed = Join-Path $build ($name + '.gz')
    $input = [IO.File]::OpenRead($payloads[$name])
    try {
        $outputStream = [IO.File]::Create($compressed)
        try {
            $gzip = New-Object IO.Compression.GZipStream($outputStream, [IO.Compression.CompressionMode]::Compress)
            try { $input.CopyTo($gzip) } finally { $gzip.Dispose() }
        } finally { $outputStream.Dispose() }
    } finally { $input.Dispose() }
    $resources += "/resource:$compressed,$name.gz"
}
& $compiler /nologo /target:winexe /platform:anycpu /optimize+ /utf8output /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:Microsoft.CSharp.dll /reference:System.dll /reference:System.Core.dll /reference:System.Web.Extensions.dll @resources "/out:$output" $source (Join-Path $root 'setup\InteriorCatalog.cs') (Join-Path $root 'setup\Languages.cs') (Join-Path $build 'BuildVersion.cs')
if ($LASTEXITCODE -ne 0) { throw 'Compilation du setup impossible.' }
if (-not (Test-Path -LiteralPath $output -PathType Leaf)) { throw 'Setup missing after compilation. Check security protection history.' }
$test = Start-Process -FilePath $output -ArgumentList '--self-test' -Wait -PassThru
if ($test.ExitCode -ne 0) { throw 'Setup resource test failed.' }
Write-Host "Setup créé : $output"
