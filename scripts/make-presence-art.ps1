param([string]$Output = (Join-Path (Split-Path -Parent $PSScriptRoot) 'art'))
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force $Output | Out-Null
function ColorFromHex([string]$Hex) {
    [Drawing.ColorTranslator]::FromHtml('#' + $Hex)
}
function FillPolygon([Drawing.Graphics]$Graphics, [string]$Color, [int[]]$Coordinates) {
    $points = [Drawing.PointF[]]::new($Coordinates.Length / 2)
    for ($i=0; $i -lt $points.Length; $i++) {
        $points[$i] = [Drawing.PointF]::new($Coordinates[2*$i], $Coordinates[2*$i+1])
    }
    $brush = [Drawing.SolidBrush]::new((ColorFromHex $Color))
    $Graphics.FillPolygon($brush, $points)
    $brush.Dispose()
}
function FillOval([Drawing.Graphics]$Graphics, [string]$Color, [int]$X, [int]$Y, [int]$W, [int]$H) {
    $brush = [Drawing.SolidBrush]::new((ColorFromHex $Color))
    $Graphics.FillEllipse($brush, $X, $Y, $W, $H)
    $brush.Dispose()
}
foreach ($person in @('jason','lucia')) {
    $bmp = [Drawing.Bitmap]::new(512,512)
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $isJason = $person -eq 'jason'
    $base = if ($isJason) { '24556D' } else { '804C79' }
    $light = if ($isJason) { '75DCC8' } else { 'F9A78C' }
    $gradient = [Drawing.Drawing2D.LinearGradientBrush]::new(
        [Drawing.Rectangle]::new(0,0,512,512), (ColorFromHex $base), (ColorFromHex $light), 45)
    $g.FillRectangle($gradient,0,0,512,512)
    $ring = [Drawing.Pen]::new([Drawing.Color]::FromArgb(55,255,255,255),3)
    for ($i=0; $i -lt 6; $i++) { $g.DrawEllipse($ring, 25+17*$i, 25+17*$i, 462-34*$i, 462-34*$i) }
    FillPolygon $g '20283E' @(38,512, 61,420, 157,371, 220,351, 296,351, 387,379, 455,432, 483,512)
    FillPolygon $g '35465D' @(62,512, 91,424, 169,389, 210,421, 229,512)
    FillPolygon $g '4D6174' @(483,512, 450,426, 376,389, 316,416, 288,512)
    FillPolygon $g 'B96F51' @(209,322, 304,319, 316,384, 261,426, 201,384)
    FillPolygon $g 'E6A17A' @(221,324, 302,328, 299,371, 262,403, 220,375)
    if (!$isJason) {
        FillOval $g '292335' 125 82 264 296
        FillPolygon $g '292335' @(131,191, 157,292, 125,403, 186,386, 224,338, 312,333, 366,401, 389,365, 369,166)
    }
    FillOval $g 'B86B51' 145 207 49 75
    FillOval $g 'B86B51' 320 207 48 75
    FillPolygon $g 'D78D68' @(165,169, 191,120, 285,106, 339,153, 344,237, 326,305, 290,349, 255,365, 214,345, 181,305, 162,234)
    FillPolygon $g 'F0AE83' @(184,173, 211,137, 286,128, 322,160, 317,243, 296,306, 260,341, 215,318, 191,265)
    FillPolygon $g 'BE7257' @(316,179, 340,169, 343,235, 324,299, 288,343, 302,287, 310,232)
    if ($isJason) {
        FillPolygon $g '3B2C32' @(154,205, 145,154, 168,110, 211,84, 279,81, 326,106, 354,151, 343,209, 328,178, 307,153, 277,161, 236,152, 190,169, 174,210)
        FillPolygon $g '614147' @(160,157, 181,119, 222,97, 277,93, 316,112, 274,113, 226,120, 186,147)
    } else {
        FillPolygon $g '332538' @(146,217, 143,151, 167,111, 208,90, 260,84, 315,102, 351,141, 358,223, 333,197, 309,150, 265,132, 218,146, 181,181, 170,232)
        FillPolygon $g '66404A' @(156,167, 180,119, 220,100, 261,96, 296,107, 241,111, 198,134, 174,171)
    }
    FillPolygon $g '52333A' @(191,209, 213,199, 236,204, 236,211, 210,209, 193,216)
    FillPolygon $g '52333A' @(269,204, 297,197, 316,206, 315,213, 294,207, 270,211)
    FillOval $g '3B313A' 208 216 15 9
    FillOval $g '3B313A' 284 215 15 9
    FillPolygon $g 'C77B5C' @(251,217, 244,263, 256,271, 269,265, 256,261)
    FillPolygon $g '8D4850' @(229,291, 249,286, 263,289, 281,286, 269,298, 248,302)
    FillPolygon $g '7D8B9D' @(169,389, 210,376, 260,421, 226,452)
    FillPolygon $g '586C83' @(316,377, 376,391, 303,451, 260,421)
    $bmp.Save((Join-Path $Output ($person + '.png')), [Drawing.Imaging.ImageFormat]::Png)
    $ring.Dispose(); $gradient.Dispose(); $g.Dispose(); $bmp.Dispose()
}
$bmp = [Drawing.Bitmap]::new(1024,512)
$g = [Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
$sky = [Drawing.Drawing2D.LinearGradientBrush]::new(
    [Drawing.Rectangle]::new(0,0,1024,512), (ColorFromHex '352D69'), (ColorFromHex 'F5A07D'), 90)
$g.FillRectangle($sky,0,0,1024,512)
FillOval $g 'FFD79C' 664 53 130 130
FillPolygon $g '65557D' @(0,255, 0,209, 94,160, 170,198, 250,135, 332,199, 426,156, 520,211, 620,172, 700,209, 810,162, 920,199, 1024,163, 1024,280)
FillPolygon $g '3D425F' @(0,286, 0,241, 130,208, 242,235, 350,198, 450,238, 550,211, 660,239, 780,204, 910,228, 1024,195, 1024,310)
for ($i=0; $i -lt 34; $i++) {
    $x = 180 + $i*22
    $height = 24 + (($i*37 + 19) % 93)
    $brush = [Drawing.SolidBrush]::new((ColorFromHex '30384F'))
    $g.FillRectangle($brush,$x,270-$height,17,$height)
    $brush.Dispose()
    $window = [Drawing.Pen]::new((ColorFromHex 'F8B187'),2)
    for ($y=275-$height; $y -lt 258; $y+=10) { $g.DrawLine($window,$x+4,$y,$x+11,$y) }
    $window.Dispose()
}
FillPolygon $g '29485D' @(0,268, 1024,268, 1024,512, 0,512)
$water = [Drawing.Pen]::new([Drawing.Color]::FromArgb(100,136,208,205),2)
for ($i=0; $i -lt 30; $i++) {
    $x = ($i*137) % 970; $y = 290 + (($i*47) % 205)
    $g.DrawLine($water,$x,$y,$x+25+($i%4)*7,$y)
}
FillPolygon $g '202B43' @(0,381, 172,343, 304,359, 456,411, 602,512, 0,512)
FillPolygon $g '4E5470' @(0,402, 171,358, 305,375, 439,426, 547,512, 0,512)
FillPolygon $g '29374D' @(0,432, 166,382, 294,396, 412,446, 489,512, 0,512)
$road = [Drawing.Pen]::new((ColorFromHex 'F7B98F'),4)
$g.DrawLine($road,0,450,169,402); $g.DrawLine($road,169,402,288,414)
$g.DrawLine($road,288,414,401,465); $g.DrawLine($road,401,465,470,512)
$bmp.Save((Join-Path $Output 'leonida.png'), [Drawing.Imaging.ImageFormat]::Png)
$road.Dispose(); $water.Dispose(); $sky.Dispose(); $g.Dispose(); $bmp.Dispose()
