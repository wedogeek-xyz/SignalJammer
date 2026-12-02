param([string]$Dir)
# Vignettes GM (400x300) des objets posables de SignalJammer, meme style qu'ArtySupport.
# Usage : powershell -File thumbs.ps1 -Dir <addon>/UI/Textures/JAM
Add-Type -AssemblyName System.Drawing

function New-Canvas {
  $b = New-Object System.Drawing.Bitmap 400,300
  $g = [System.Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAliasGridFit'
  $r = New-Object System.Drawing.Rectangle 0,0,400,300
  $g.FillRectangle((New-Object System.Drawing.Drawing2D.LinearGradientBrush $r,([System.Drawing.Color]::FromArgb(255,46,54,38)),([System.Drawing.Color]::FromArgb(255,18,21,16)),90),$r)
  $p = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(35,200,210,180)),1
  for($x=0;$x -le 400;$x+=25){$g.DrawLine($p,$x,0,$x,300)}; for($y=0;$y -le 300;$y+=25){$g.DrawLine($p,0,$y,400,$y)}
  return @($b,$g)
}

$orange = [System.Drawing.Color]::FromArgb(255,235,140,40)
$light  = [System.Drawing.Color]::FromArgb(255,225,225,210)
$olive  = [System.Drawing.Color]::FromArgb(255,96,104,72)
$dark   = [System.Drawing.Color]::FromArgb(255,28,30,26)
$red    = [System.Drawing.Color]::FromArgb(255,220,60,50)
$font = New-Object System.Drawing.Font "Arial",26,([System.Drawing.FontStyle]::Bold),([System.Drawing.GraphicsUnit]::Pixel)
$fmt = New-Object System.Drawing.StringFormat; $fmt.Alignment='Center'

# Ondes radio (arcs) de part et d'autre d'un point, barrees d'un eclair rouge (brouillage)
function Draw-JammedWaves($g, [float]$cx, [float]$cy, [int]$count) {
  $wave = New-Object System.Drawing.Pen $orange,5; $wave.StartCap='Round'; $wave.EndCap='Round'
  for($i=1;$i -le $count;$i++){
    $rad = 22 * $i
    $g.DrawArc($wave, $cx-$rad, $cy-$rad, 2*$rad, 2*$rad, -40, 80)
    $g.DrawArc($wave, $cx-$rad, $cy-$rad, 2*$rad, 2*$rad, 140, 80)
  }
  $zig = New-Object System.Drawing.Pen $red,6; $zig.LineJoin='Round'; $zig.StartCap='Round'; $zig.EndCap='Round'
  $span = 22 * $count + 12
  $pts = [System.Drawing.PointF[]]@(
    (New-Object System.Drawing.PointF ($cx-$span),($cy+18)),
    (New-Object System.Drawing.PointF ($cx-$span*0.5),($cy-14)),
    (New-Object System.Drawing.PointF ($cx-$span*0.1),($cy+14)),
    (New-Object System.Drawing.PointF ($cx+$span*0.3),($cy-14)),
    (New-Object System.Drawing.PointF ($cx+$span*0.65),($cy+14)),
    (New-Object System.Drawing.PointF ($cx+$span),($cy-18)))
  $g.DrawLines($zig, $pts)
}

$title = New-Object System.Drawing.SolidBrush $light
$outline = New-Object System.Drawing.Pen $light,3

# --- Boite de brouillage : caisse durcie, poignee, antenne fouet ---
$c = New-Canvas; $b=$c[0]; $g=$c[1]
$g.FillRectangle((New-Object System.Drawing.SolidBrush $olive),110,170,180,90)
$g.DrawRectangle($outline,110,170,180,90)
$g.DrawRectangle($outline,170,158,60,12)                       # poignee
$g.FillRectangle((New-Object System.Drawing.SolidBrush $dark),130,190,80,50)   # panneau
foreach($x in 230,255){ $g.FillEllipse((New-Object System.Drawing.SolidBrush $orange),$x-7,208,14,14) }   # boutons
$g.FillEllipse((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,90,200,90))),140,200,10,10)
$g.DrawLine((New-Object System.Drawing.Pen $light,4),270,170,270,95)   # antenne
Draw-JammedWaves $g 270 95 3
$g.DrawString("BO$([char]0x00CE)TE DE BROUILLAGE",$font,$title,(New-Object System.Drawing.RectangleF 0,14,400,40),$fmt)
$b.Save((Join-Path $Dir "JAM_JammerBox_Preview.png"),[System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $b.Dispose()

# --- Mat de brouillage : mat haubane, station au pied ---
$c = New-Canvas; $b=$c[0]; $g=$c[1]
$g.DrawLine((New-Object System.Drawing.Pen $light,6),200,270,200,125)          # mat
$guy = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(160,225,225,210)),2
$g.DrawLine($guy,200,150,120,270); $g.DrawLine($guy,200,150,280,270); $g.DrawLine($guy,200,200,150,270); $g.DrawLine($guy,200,200,250,270)
foreach($y in 165,205,245){ $g.DrawLine((New-Object System.Drawing.Pen $light,3),190,$y,210,$y) }
$g.FillRectangle((New-Object System.Drawing.SolidBrush $olive),225,235,70,35)   # station au pied
$g.DrawRectangle($outline,225,235,70,35)
$g.FillEllipse((New-Object System.Drawing.SolidBrush $orange),193,118,14,14)
Draw-JammedWaves $g 200 125 4
$g.DrawString("M$([char]0x00C2)T DE BROUILLAGE",$font,$title,(New-Object System.Drawing.RectangleF 0,14,400,40),$fmt)
$b.Save((Join-Path $Dir "JAM_JammerMast_Preview.png"),[System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $b.Dispose()
