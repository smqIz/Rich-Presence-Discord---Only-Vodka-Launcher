param([string]$Output = (Join-Path (Split-Path -Parent $PSScriptRoot) '.build/assets'))
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force $Output | Out-Null
foreach ($item in @(
    @{Name='jason'; Letter='J'; Light='76E2CC'; Dark='24556D'},
    @{Name='lucia'; Letter='L'; Light='F7BB79'; Dark='974F62'}
)) {
    $bitmap = [Drawing.Bitmap]::new(512,512)
    $g = [Drawing.Graphics]::FromImage($bitmap)
    $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $light = [Drawing.ColorTranslator]::FromHtml('#' + $item.Light)
    $dark = [Drawing.ColorTranslator]::FromHtml('#' + $item.Dark)
    $rect = [Drawing.Rectangle]::new(0,0,512,512)
    $brush = [Drawing.Drawing2D.LinearGradientBrush]::new($rect,$dark,$light,45)
    $g.FillRectangle($brush,$rect)
    $pen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(65,255,255,255),3)
    for ($i=0; $i -lt 7; $i++) {
        $inset = 27 + 17*$i
        $g.DrawEllipse($pen,$inset,$inset,512-2*$inset,512-2*$inset)
    }
    $font = [Drawing.Font]::new('Segoe UI',230,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
    $format = [Drawing.StringFormat]::new()
    $format.Alignment = [Drawing.StringAlignment]::Center
    $format.LineAlignment = [Drawing.StringAlignment]::Center
    $g.DrawString($item.Letter,$font,[Drawing.Brushes]::White,[Drawing.RectangleF]::new(0,0,512,512),$format)
    $bitmap.Save((Join-Path $Output ($item.Name + '.png')),[Drawing.Imaging.ImageFormat]::Png)
    $format.Dispose(); $font.Dispose(); $pen.Dispose(); $brush.Dispose(); $g.Dispose(); $bitmap.Dispose()
}
