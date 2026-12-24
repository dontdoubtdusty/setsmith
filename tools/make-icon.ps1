# Builds Setsmith's icons into resource\icon: app.ico (the exe and window icon) and set.ico (set files),
# and the logo resource\about.png (the app icon and the name, 38 px high; the About window doubles it).
#   app.ico: three fanned cards, the front one white with a gold diamond, like an old Windows icon.
#   set.ico: a page with a folded corner and the same cards on it.
# The drawings are pixel art in icon-pixels.txt: edit the letters there and run this again.
# Sizes 16 to 48 have their own drawing. 64 and 256 enlarge the 32 px one in whole steps, so pixels stay sharp.
# Small sizes are stored as 32-bit DIBs (readable by wx's ICO loader), 256 as PNG.
param(
  [string]$OutDir = (Join-Path $PSScriptRoot "..\resource\icon"),
  [string]$Preview
)
Add-Type -AssemblyName System.Drawing

# Reads icon-pixels.txt into $art["app 32"] = bitmap.
function Read-Art([string]$path) {
  $colors = New-Object 'Collections.Generic.Dictionary[char,Drawing.Color]'  # case-sensitive keys
  $rows = @{}; $section = ""
  foreach ($line in Get-Content $path) {
    if ($line -eq "" -or $line[0] -eq "#") { continue }
    if ($line -match '^\[(.+)\]$') { $section = $Matches[1]; $rows[$section] = @(); continue }
    if ($section -eq "colors") { $colors[$line[0]] = [Drawing.ColorTranslator]::FromHtml("#" + $line.Substring(2)) }
    else { $rows[$section] += $line }
  }
  $art = @{}
  foreach ($name in $rows.Keys) {
    if ($name -eq "colors") { continue }
    $size = [int]($name -split " ")[1]
    if ($rows[$name].Count -ne $size) { throw "[$name] has $($rows[$name].Count) rows" }
    $bmp = New-Object Drawing.Bitmap $size, $size, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    for ($y = 0; $y -lt $size; $y++) {
      $row = $rows[$name][$y]
      if ($row.Length -ne $size) { throw "[$name] row $($y + 1) has $($row.Length) letters" }
      for ($x = 0; $x -lt $size; $x++) { if ($row[$x] -ne ".") { $bmp.SetPixel($x, $y, $colors[$row[$x]]) } }
    }
    $art[$name] = $bmp
  }
  return $art
}

# The drawing for one size: its own, or the 32 px one enlarged.
function Get-Size($art, [string]$icon, [int]$size) {
  if ($art["$icon $size"]) { return $art["$icon $size"] }
  $small = $art["$icon 32"]; $n = $size / 32
  $bmp = New-Object Drawing.Bitmap $size, $size, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
  for ($y = 0; $y -lt $size; $y++) { for ($x = 0; $x -lt $size; $x++) {
    $bmp.SetPixel($x, $y, $small.GetPixel([Math]::Floor($x / $n), [Math]::Floor($y / $n))) } }
  return $bmp
}

function Dib-Bytes([Drawing.Bitmap]$bmp) {
  $s = $bmp.Width
  $ms = New-Object IO.MemoryStream; $w = New-Object IO.BinaryWriter $ms
  # BITMAPINFOHEADER; height is doubled (color + AND mask)
  $w.Write([int]40); $w.Write([int]$s); $w.Write([int]($s*2)); $w.Write([int16]1); $w.Write([int16]32)
  $w.Write([int]0); $w.Write([int]0); $w.Write([int]0); $w.Write([int]0); $w.Write([int]0); $w.Write([int]0)
  for ($y = $s - 1; $y -ge 0; $y--) { for ($x = 0; $x -lt $s; $x++) {
    $p = $bmp.GetPixel($x, $y); $w.Write([byte]$p.B); $w.Write([byte]$p.G); $w.Write([byte]$p.R); $w.Write([byte]$p.A) } }
  # AND mask: 1 bit per pixel, rows padded to 4 bytes; set where fully transparent
  $rowBytes = [int]([Math]::Ceiling($s / 32.0) * 4)
  for ($y = $s - 1; $y -ge 0; $y--) {
    $row = New-Object byte[] $rowBytes
    for ($x = 0; $x -lt $s; $x++) { if ($bmp.GetPixel($x, $y).A -eq 0) { $row[[int][Math]::Floor($x/8)] = $row[[int][Math]::Floor($x/8)] -bor (0x80 -shr ($x % 8)) } }
    $w.Write($row)
  }
  $w.Flush(); return ,$ms.ToArray()
}

function Write-Ico($art, [string]$icon, [string]$path) {
  $sizes = 16, 24, 32, 48, 64, 256
  $images = foreach ($s in $sizes) {
    $bmp = Get-Size $art $icon $s
    if ($s -eq 256) { $ms = New-Object IO.MemoryStream; $bmp.Save($ms, [Drawing.Imaging.ImageFormat]::Png); $data = $ms.ToArray() }
    else { $data = Dib-Bytes $bmp }
    ,@($s, $data)
  }
  $fs = [IO.File]::Create($path); $w = New-Object IO.BinaryWriter $fs
  $w.Write([int16]0); $w.Write([int16]1); $w.Write([int16]$images.Count)
  $offset = 6 + 16 * $images.Count
  foreach ($im in $images) {
    $s = $im[0]; $len = $im[1].Length; $d = if ($s -ge 256) { 0 } else { $s }
    $w.Write([byte]$d); $w.Write([byte]$d); $w.Write([byte]0); $w.Write([byte]0)
    $w.Write([int16]1); $w.Write([int16]32); $w.Write([int]$len); $w.Write([int]$offset); $offset += $len
  }
  foreach ($im in $images) { $w.Write([byte[]]$im[1]) }
  $w.Close()
  "wrote $path ($((Get-Item $path).Length) bytes)"
}

# The 32 px app icon with "Setsmith" beside it, in unsmoothed Tahoma Bold: white with a gold edge.
function Write-Logo($art, [string]$path) {
  $bmp = New-Object Drawing.Bitmap 152, 38, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $g = [Drawing.Graphics]::FromImage($bmp)
  $g.TextRenderingHint = 'SingleBitPerPixelGridFit'
  $font = New-Object Drawing.Font "Tahoma", 24, ([Drawing.FontStyle]::Bold), ([Drawing.GraphicsUnit]::Pixel)
  $format = [Drawing.StringFormat]::GenericTypographic
  $y = [int]((38 - $font.GetHeight($g)) / 2)
  $edge = New-Object Drawing.SolidBrush ([Drawing.ColorTranslator]::FromHtml("#b06008"))
  $g.DrawString("Setsmith", $font, $edge, [single]43, [single]($y + 1), $format)
  $g.DrawString("Setsmith", $font, [Drawing.Brushes]::White, [single]42, [single]$y, $format)
  $g.DrawImage($art["app 32"], 2, 3, 32, 32)
  $g.Dispose(); $bmp.Save($path, [Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  "wrote $path"
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
$art = Read-Art (Join-Path $PSScriptRoot "icon-pixels.txt")
Write-Ico $art "app" (Join-Path $OutDir "app.ico")
Write-Ico $art "set" (Join-Path $OutDir "set.ico")
Write-Logo $art (Join-Path $OutDir "..\about.png")

if ($Preview) {
  # Preview sheet: both icons at 64, 48, 32, 24 and 16 px on a dark and a light background.
  $sheet = New-Object Drawing.Bitmap 700, 340
  $g = [Drawing.Graphics]::FromImage($sheet)
  foreach ($row in 0, 1) {
    $bg = if ($row -eq 0) { [Drawing.Color]::FromArgb(32, 34, 38) } else { [Drawing.Color]::FromArgb(240, 240, 240) }
    $g.FillRectangle((New-Object Drawing.SolidBrush $bg), 0, $row * 170, 700, 170)
    $x = 15
    foreach ($m in "app", "set") {
      foreach ($px in 64, 48, 32, 24, 16) {
        $g.DrawImage((Get-Size $art $m $px), $x, $row * 170 + 20, $px, $px); $x += $px + 14
      }
      $x += 30
    }
  }
  $g.Dispose(); $sheet.Save($Preview); $sheet.Dispose()
}
