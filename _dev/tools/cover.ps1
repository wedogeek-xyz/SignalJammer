param([string]$JammerOut, [string]$CoreOut)
# Couvertures Workshop 1920x1080 de SignalJammer et SignalCore (meme style que les vignettes GM).
Add-Type -AssemblyName System.Drawing
$W = 1920; $H = 1080
$orange = [System.Drawing.Color]::FromArgb(255,235,140,40)
$light  = [System.Drawing.Color]::FromArgb(255,225,225,210)
$muted  = [System.Drawing.Color]::FromArgb(255,160,165,145)
$red    = [System.Drawing.Color]::FromArgb(255,220,60,50)
$olive  = [System.Drawing.Color]::FromArgb(255,96,104,72)

function New-Cover {
  $b = New-Object System.Drawing.Bitmap $W,$H
  $g = [System.Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAliasGridFit'
  $r = New-Object System.Drawing.Rectangle 0,0,$W,$H
  $g.FillRectangle((New-Object System.Drawing.Drawing2D.LinearGradientBrush $r,([System.Drawing.Color]::FromArgb(255,40,48,34)),([System.Drawing.Color]::FromArgb(255,14,16,12)),60),$r)
  $p = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(35,200,210,180)),1
  for($x=0;$x -le $W;$x+=96){$g.DrawLine($p,$x,0,$x,$H)}; for($y=0;$y -le $H;$y+=96){$g.DrawLine($p,0,$y,$W,$y)}
  $g.FillRectangle((New-Object System.Drawing.SolidBrush $orange),0,0,$W,14)
  return @($b,$g)
}

# Ondes concentriques barrees d'un eclair rouge
function Draw-Jam($g, [float]$cx, [float]$cy, [int]$count, [float]$step) {
  $wave = New-Object System.Drawing.Pen $orange,14; $wave.StartCap='Round'; $wave.EndCap='Round'
  for($i=1;$i -le $count;$i++){
    $rad = $step * $i
    $g.DrawArc($wave,$cx-$rad,$cy-$rad,2*$rad,2*$rad,-40,80)
    $g.DrawArc($wave,$cx-$rad,$cy-$rad,2*$rad,2*$rad,140,80)
  }
  $zig = New-Object System.Drawing.Pen $red,18; $zig.LineJoin='Round'; $zig.StartCap='Round'; $zig.EndCap='Round'
  $s = $step * $count + 40
  $pts = [System.Drawing.PointF[]]@(
    (New-Object System.Drawing.PointF ($cx-$s),($cy+50)), (New-Object System.Drawing.PointF ($cx-$s*0.5),($cy-40)),
    (New-Object System.Drawing.PointF ($cx-$s*0.1),($cy+40)), (New-Object System.Drawing.PointF ($cx+$s*0.3),($cy-40)),
    (New-Object System.Drawing.PointF ($cx+$s*0.65),($cy+40)), (New-Object System.Drawing.PointF ($cx+$s),($cy-50)))
  $g.DrawLines($zig,$pts)
}

$titleFont = New-Object System.Drawing.Font "Arial",120,([System.Drawing.FontStyle]::Bold),([System.Drawing.GraphicsUnit]::Pixel)
$subFont   = New-Object System.Drawing.Font "Arial",46,([System.Drawing.FontStyle]::Regular),([System.Drawing.GraphicsUnit]::Pixel)
$tagFont   = New-Object System.Drawing.Font "Arial",34,([System.Drawing.FontStyle]::Bold),([System.Drawing.GraphicsUnit]::Pixel)

# --- SignalJammer : mat haubane a droite, titre a gauche ---
$c = New-Cover; $b=$c[0]; $g=$c[1]
$mx = 1450
$g.DrawLine((New-Object System.Drawing.Pen $light,18),$mx,1000,$mx,420)
$guy = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(150,225,225,210)),5
$g.DrawLine($guy,$mx,500,$mx-300,1000); $g.DrawLine($guy,$mx,500,$mx+300,1000); $g.DrawLine($guy,$mx,700,$mx-180,1000); $g.DrawLine($guy,$mx,700,$mx+180,1000)
foreach($y in 560,700,840){ $g.DrawLine((New-Object System.Drawing.Pen $light,8),$mx-30,$y,$mx+30,$y) }
$g.FillRectangle((New-Object System.Drawing.SolidBrush $olive),$mx+70,880,240,120); $g.DrawRectangle((New-Object System.Drawing.Pen $light,6),$mx+70,880,240,120)
$g.FillEllipse((New-Object System.Drawing.SolidBrush $orange),$mx-22,398,44,44)
Draw-Jam $g $mx 420 4 75
$g.DrawString("SignalJammer",$titleFont,(New-Object System.Drawing.SolidBrush $light),110,330)
$g.DrawString("Brouilleurs radio / GPS / satellite",$subFont,(New-Object System.Drawing.SolidBrush $orange),118,490)
$g.DrawString("Radio, GPS & satellite jammers",$subFont,(New-Object System.Drawing.SolidBrush $muted),118,560)
$g.DrawString("GAME MASTER  -  VOIX RADIO  -  SIGNALCORE",$tagFont,(New-Object System.Drawing.SolidBrush $light),118,700)
$b.Save($JammerOut,[System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $b.Dispose()

# --- SignalCore : noeud central relie a 3 signaux ---
$c = New-Cover; $b=$c[0]; $g=$c[1]
$cx = 1430; $cy = 560
$link = New-Object System.Drawing.Pen $muted,6
$nodes = @(@(1180,330,"RADIO"),@(1700,380,"GPS"),@(1450,880,"SATELLITE"))
foreach($n in $nodes){ $g.DrawLine($link,$cx,$cy,$n[0],$n[1]) }
foreach($n in $nodes){
  $g.FillEllipse((New-Object System.Drawing.SolidBrush $olive),$n[0]-60,$n[1]-60,120,120); $g.DrawEllipse((New-Object System.Drawing.Pen $light,5),$n[0]-60,$n[1]-60,120,120)
  $fmt = New-Object System.Drawing.StringFormat; $fmt.Alignment='Center'
  $g.DrawString($n[2],$tagFont,(New-Object System.Drawing.SolidBrush $light),(New-Object System.Drawing.RectangleF ($n[0]-200),($n[1]+70),400,50),$fmt)
}
Draw-Jam $g $cx $cy 3 70
$g.FillEllipse((New-Object System.Drawing.SolidBrush $orange),$cx-45,$cy-45,90,90)
$g.DrawString("SignalCore",$titleFont,(New-Object System.Drawing.SolidBrush $light),110,330)
$g.DrawString("API commune de brouillage de signaux",$subFont,(New-Object System.Drawing.SolidBrush $orange),118,490)
$g.DrawString("Shared signal-jamming API",$subFont,(New-Object System.Drawing.SolidBrush $muted),118,560)
$g.DrawString("POUR MODDEURS  -  FOR MODDERS",$tagFont,(New-Object System.Drawing.SolidBrush $light),118,700)
$b.Save($CoreOut,[System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $b.Dispose()
