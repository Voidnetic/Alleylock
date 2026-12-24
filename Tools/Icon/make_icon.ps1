# Draws the game's icon (neon keyhole in a dark badge, same colours as the title screen) and writes
# Build/Windows/Application.ico, which Unreal puts on the exported Alleylock.exe, and Tools/Icon/AlleylockIcon.png.
# Run: powershell -ExecutionPolicy Bypass -File Tools/Icon/make_icon.ps1, then export the game again.
Add-Type -AssemblyName System.Drawing
$Root = (Resolve-Path "$PSScriptRoot\..\..").Path
$Cyan = [Drawing.Color]::FromArgb(70, 225, 255)
$Violet = [Drawing.Color]::FromArgb(200, 85, 255)

function New-Brush([int]$A) {
	New-Object Drawing.Drawing2D.LinearGradientBrush (New-Object Drawing.PointF 0, 0), (New-Object Drawing.PointF 1024, 1024), `
		([Drawing.Color]::FromArgb($A, $Cyan)), ([Drawing.Color]::FromArgb($A, $Violet))
}
function Add-Neon($G, $Path, [float]$Width, [float]$Glow) {
	for ($i = 10; $i -ge 1; $i--) {
		$Pen = New-Object Drawing.Pen (New-Brush 16), ($Width + $Glow * $i / 10); $Pen.LineJoin = 'Round'
		$G.DrawPath($Pen, $Path)
	}
	$Pen = New-Object Drawing.Pen (New-Brush 255), $Width; $Pen.LineJoin = 'Round'; $G.DrawPath($Pen, $Path)
}

# Everything is drawn on 1024 x 1024 and scaled down. Small sizes get no rings and a bigger keyhole.
function New-Picture([int]$Size) {
	$Small = $Size -le 48
	$Big = New-Object Drawing.Bitmap 1024, 1024
	$G = [Drawing.Graphics]::FromImage($Big); $G.SmoothingMode = 'AntiAlias'

	# Badge with two cut corners, like the menu panels.
	$M = 44; $X = 1024 - $M; $C = 190
	$Badge = New-Object Drawing.Drawing2D.GraphicsPath
	$Badge.AddPolygon([Drawing.PointF[]]@("$M,$M", "$($X-$C),$M", "$X,$($M+$C)", "$X,$X", "$($M+$C),$X", "$M,$($X-$C)" | ForEach-Object { $P = $_.Split(','); New-Object Drawing.PointF $P[0], $P[1] }))
	$Fill = New-Object Drawing.Drawing2D.LinearGradientBrush (New-Object Drawing.PointF 0, 0), (New-Object Drawing.PointF 0, 1024), ([Drawing.Color]::FromArgb(34, 30, 78)), ([Drawing.Color]::FromArgb(9, 7, 26))
	$G.FillPath($Fill, $Badge)
	$G.SetClip($Badge)

	if (-not $Small) {
		foreach ($Arc in @(@(372, 150, 105), @(372, 285, 95), @(372, 40, 80), @(312, 200, 70), @(312, 300, 110), @(312, 75, 75))) {
			$Ring = New-Object Drawing.Drawing2D.GraphicsPath
			$Ring.AddArc(512 - $Arc[0], 512 - $Arc[0], 2 * $Arc[0], 2 * $Arc[0], $Arc[1], $Arc[2])
			Add-Neon $G $Ring 13 44
		}
	}

	# Keyhole: a circle running into a widening foot.
	$S = if ($Small) { 1.55 } else { 1.0 }
	$R = 118 * $S; $Cy = 512 - 72 * $S; $Foot = $Cy + 272 * $S
	$Hole = New-Object Drawing.Drawing2D.GraphicsPath
	$Hole.AddArc([float](512 - $R), [float]($Cy - $R), [float](2 * $R), [float](2 * $R), 120, 300)
	$Hole.AddLine([float](512 + 112 * $S), [float]$Foot, [float](512 - 112 * $S), [float]$Foot)
	$Hole.CloseFigure()
	Add-Neon $G $Hole 30 130
	$G.FillPath((New-Object Drawing.Drawing2D.LinearGradientBrush (New-Object Drawing.PointF 0, ($Cy - $R - 5)), (New-Object Drawing.PointF 0, ($Foot + 5)), ([Drawing.Color]::FromArgb(235, 253, 255)), ([Drawing.Color]::FromArgb(240, 205, 255))), $Hole)
	$G.ResetClip()
	Add-Neon $G $Badge $(if ($Small) { 60 } else { 24 }) $(if ($Small) { 0 } else { 44 })
	$G.Dispose()

	# Halve step by step, so small sizes stay smooth.
	$Now = $Big
	while ($Now.Width -gt $Size) {
		$W = [Math]::Max($Size, [int]($Now.Width / 2))
		$Next = New-Object Drawing.Bitmap $W, $W
		$G = [Drawing.Graphics]::FromImage($Next); $G.InterpolationMode = 'HighQualityBicubic'; $G.PixelOffsetMode = 'HighQuality'
		$G.DrawImage($Now, 0, 0, $W, $W); $G.Dispose(); $Now = $Next
	}
	$Now
}

# 256 is stored as PNG, smaller ones as 32-bit bitmaps (what Windows' resource compiler accepts).
function Get-IconBytes($Picture) {
	$Stream = New-Object IO.MemoryStream
	$N = $Picture.Width
	if ($N -ge 256) { $Picture.Save($Stream, [Drawing.Imaging.ImageFormat]::Png); return , $Stream.ToArray() }
	$W = New-Object IO.BinaryWriter $Stream
	$W.Write([int]40); $W.Write([int]$N); $W.Write([int](2 * $N)); $W.Write([int16]1); $W.Write([int16]32)
	1..6 | ForEach-Object { $W.Write([int]0) }
	for ($Y = $N - 1; $Y -ge 0; $Y--) { for ($X = 0; $X -lt $N; $X++) { $W.Write([int]$Picture.GetPixel($X, $Y).ToArgb()) } }
	$W.Write((New-Object byte[] ([int]([Math]::Ceiling($N / 32.0) * 4) * $N)))
	, $Stream.ToArray()
}

$Sizes = 256, 128, 64, 48, 32, 24, 16
$Images = @{}
foreach ($Size in $Sizes) { $Images[$Size] = Get-IconBytes (New-Picture $Size) }
(New-Picture 512).Save("$PSScriptRoot\AlleylockIcon.png")

[void](New-Item -ItemType Directory -Force "$Root\Build\Windows")
$W = New-Object IO.BinaryWriter ([IO.File]::Create("$Root\Build\Windows\Application.ico"))
$W.Write([int16]0); $W.Write([int16]1); $W.Write([int16]$Sizes.Count)
$Offset = 6 + 16 * $Sizes.Count
foreach ($Size in $Sizes) {
	$W.Write([byte]($Size % 256)); $W.Write([byte]($Size % 256)); $W.Write([int16]0); $W.Write([int16]1); $W.Write([int16]32)
	$W.Write([int]$Images[$Size].Length); $W.Write([int]$Offset); $Offset += $Images[$Size].Length
}
foreach ($Size in $Sizes) { $W.Write([byte[]]$Images[$Size]) }
$W.Close()
