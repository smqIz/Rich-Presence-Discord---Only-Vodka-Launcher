param([Parameter(Mandatory=$true)][string]$SourceDirectory)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Split-Path -Parent $PSScriptRoot
$items = @(
    @{Name='jason'; File='jason-full.jpg'; X=420; Y=0; Size=600},
    @{Name='lucia'; File='lucia-full.jpg'; X=660; Y=0; Size=600}
)
foreach ($item in $items) {
    $image = [Drawing.Image]::FromFile((Join-Path $SourceDirectory $item.File))
    $bitmap = [Drawing.Bitmap]::new(256,256)
    $graphics = [Drawing.Graphics]::FromImage($bitmap)
    try {
        $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $source = [Drawing.Rectangle]::new($item.X,$item.Y,$item.Size,$item.Size)
        $target = [Drawing.Rectangle]::new(0,0,256,256)
        $graphics.DrawImage($image,$target,$source,[Drawing.GraphicsUnit]::Pixel)
        $bitmap.Save((Join-Path $root ('art\' + $item.Name + '.png')),[Drawing.Imaging.ImageFormat]::Png)
    } finally { $graphics.Dispose(); $bitmap.Dispose(); $image.Dispose() }
}
