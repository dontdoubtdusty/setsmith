<#
.SYNOPSIS
  Adds one card to a running Setsmith set and renders it to PNG. Used by the /card Claude skill.

.DESCRIPTION
  -CardFile holds the card's fields as plain "key: value" lines, with no "card:" line and no indent.
  A multi-line value goes on the following lines, each indented with one tab:
      name: Ember Scout
      rule text:
      	Haste
      	When this enters, draw a card.

  The card goes into "<Documents>\Setsmith Cards\Claude Magic.mse-set" or "Claude UVS.mse-set"
  (created on first use). A card with the same name is replaced, so a redo updates the card
  instead of adding a copy. The old set is kept as .bak.
  -Variant N (alt arts) works on the Nth card with that name instead, adding it if there are fewer,
  and names the PNG "<name> (N).png".

  -Art crops the image to the art box's shape (center crop) and stores it in the set.
  -Art2 does the same for the second image (the back face of a double-faced card).
  Without them, a replaced card keeps its old art, cutout, popout art and artist credit; a new card has none.
  A new -Art drops the old cutout and popout art, because they were cut to fit the old picture.

  Runs card-check.ps1 first, which prints "check:" lines about stats and wording. They never stop the card.

  Prints "png: <path>" and "set: <path>". Exit 1 on errors or if Setsmith printed messages.
#>
param(
  [Parameter(Mandatory)][ValidateSet("magic", "uvs")][string]$Game,
  [Parameter(Mandatory)][string]$CardFile,
  [string]$Art,
  [string]$Art2,
  [string]$Set,
  [int]$Variant = 0
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing

$repo   = Resolve-Path (Join-Path $PSScriptRoot "..")
$exe    = Join-Path $repo "build\setsmith.com"
$label  = if ($Game -eq "magic") { "Claude Magic" } else { "Claude UVS" }
$folder = Join-Path ([Environment]::GetFolderPath("MyDocuments")) "Setsmith Cards"
if (-not $Set) { $Set = Join-Path $folder "$label.mse-set" }
$pngDir = Join-Path (Split-Path $Set) ([IO.Path]::GetFileNameWithoutExtension($Set))
$utf8   = New-Object Text.UTF8Encoding $true
if (-not (Test-Path $exe)) { throw "Setsmith is not built: $exe is missing. Run tools\check.ps1 first." }

# Header for a brand new set, per game.
$newHeader = @{
  # The copyright line is built from char codes (TM and copyright signs) so the script stays plain ASCII.
  magic = "mse version: 2.0.0`ngame: magic`nstylesheet: m15`nset info:`n`ttitle: Claude Magic`n`tcorner shape: none`n`tset code: CLD`n`tset language: EN`n`tcard language: EN`n" +
          "`tcopyright: $([char]0x2122) & $([char]0xA9) $((Get-Date).Year) Don't Doubt Dusty`n`tautomatic copyright: yes`n`tshorten types for rarity: yes`n"
  uvs   = "mse version: 2.0.0`ngame: uvs`nstylesheet: 2026-exact`nset info:`n`ttitle: Claude UVS`n`tset code: CL01`n"
}

# Splits a set file into header lines, card blocks and trailing lines (top-level keys after the cards).
function Split-SetText([string]$text) {
  $head = New-Object Collections.Generic.List[string]
  $cards = New-Object Collections.Generic.List[object]
  $tail = New-Object Collections.Generic.List[string]
  $cur = $null
  foreach ($line in ($text -replace "`r", "" -replace "^\uFEFF", "") -split "`n") {
    if ($line -eq "card:") { $cur = New-Object Collections.Generic.List[string]; $cur.Add($line); $cards.Add($cur); continue }
    if ($cur -and $line.StartsWith("`t")) { $cur.Add($line); continue }
    if ($line -eq "") { continue }
    $cur = $null
    if ($cards.Count -eq 0) { $head.Add($line) } else { $tail.Add($line) }
  }
  return @{ head = $head; cards = $cards; tail = $tail }
}

# Reads a top-level field ("<tab>key: value") from a card block, or "" if missing.
# Setsmith itself saves "image 2" as "image_2", so both spellings count.
function Get-Field($block, [string]$key) {
  $pattern = "^`t$([regex]::Escape($key) -replace '\\ ', '[ _]'):\s*(.*)$"
  foreach ($l in $block) { if ($l -match $pattern) { return $Matches[1].Trim() } }
  return ""
}

# Name in a form that can be compared: Setsmith saves a straight apostrophe as a curly one.
function Get-PlainName($block) { return (Get-Field $block "name") -replace "[$([char]0x2018)$([char]0x2019)]", "'" }

# Finds the line of a styling field ("<tab><tab>key: value") in a card block and returns its value, or "" if missing.
function Get-Styling($block, [string]$key) {
  $pattern = "^`t`t$($key -replace ' ', '[ _]'):\s*(.*)$"
  foreach ($l in $block) { if ($l -match $pattern) { return $Matches[1].Trim() } }
  return ""
}

# Highest chapter of a Saga that has text ("level N text"), on its own line or on the lines below it.
function Get-LastChapter($block) {
  $last = 0; $level = 0
  foreach ($l in $block) {
    if ($l -match "^`t(?!`t)") { $level = if ($l -match "^`tlevel[ _](\d+)[ _]text:(.*)$") { [int]$Matches[1] } else { 0 }; $text = "$($Matches[2])" } else { $text = $l }
    if ($level -gt $last -and $text.Trim()) { $last = $level }
  }
  return $last
}

# Adds the styling lines a Saga needs when it does not have three chapters, because the template always assumes three.
# Layout lines already in the card file win: then only the reminder's numeral follows them.
function Add-SagaStyling($block) {
  $boxes = Get-LastChapter $block
  $snap = Get-Styling $block "snap chapter to box"
  $add = @()
  if ($snap) { $chapters = @($snap -split "," | Where-Object { $_.Trim() -match "^[1-9]" }).Count }
  elseif ((Get-Styling $block "chapter textboxes") -or (Get-Styling $block "chapter divider coordinates") -or (Get-Styling $block "chapter number coordinates")) { return }
  else {
    $chapters = $boxes
    if ($boxes -lt 1 -or $boxes -gt 4 -or $boxes -eq 3) { return }
    # Box of each chapter; 0 hides the numeral of a chapter the card does not have.
    $add += "`t`tchapter textboxes: $(('one', 'two', 'four')[[Math]::Min($boxes, 3) - 1])"
    $add += "`t`tsnap chapter to box: $((1..[Math]::Max($boxes, 3) | ForEach-Object { if ($_ -le $boxes) { $_ } else { 0 } }) -join ','),"
  }
  if ($chapters -ge 1 -and $chapters -le 6 -and $chapters -ne 3 -and -not (Get-Styling $block "alternate reminder")) {
    $add += "`t`talternate reminder: As this Saga enters and after your draw step, add a lore counter. Sacrifice after $(('I', 'II', 'III', 'IV', 'V', 'VI')[$chapters - 1])."
  }
  if (-not $add) { return }
  [void]$block.RemoveAll([Predicate[string]]{ param($l) $l -match "^`thas[ _]styling:" })
  $at = $block.FindIndex([Predicate[string]]{ param($l) $l -match "^`tstyling[ _]data:" })
  if ($at -lt 0) { $block.Add("`tstyling data:"); $at = $block.Count - 1 }
  $block.InsertRange($at + 1, [string[]]$add)
  $block.Insert($at, "`thas styling: true")
}

# Shape (width / height) of the art box for this card, from the stylesheet and card type.
function Get-ArtAspect($block, [string]$setStyle) {
  $style = Get-Field $block "stylesheet"; if (-not $style) { $style = $setStyle }
  if ($Game -eq "uvs") {
    if ((Get-Field $block "card type") -ne "character") { return 1.0 }
    switch ($style) { "2026-exact" { return 744 / 1039 } "2026-mpc" { return 822 / 1122 } default { return 819 / 1114 } }
  }
  # Borderless art (frame option of m15-altered) covers the whole card.
  if ($block -match "^`t`tframes:.*(borderless|frameless) art") { return 375 / 523 }
  # Modern (M20 and later) tokens: art behind the whole frame.
  if ($block -match "^`t`tframes:.*M20") { return 375 / 523 }
  switch ($style) {
    "m15-saga"                   { return 157 / 379 }
    "m15-mainframe-planeswalker" { return 324 / 427.5 }
    "m15-mainframe-tokens"       { return 317 / 289 }
    default                      { return 316 / 231 }
  }
}

# Center-crops an image to the given aspect, caps it at 1500 px wide, saves it as PNG.
function Save-CroppedArt([string]$src, [double]$aspect, [string]$dest) {
  $img = [Drawing.Image]::FromFile((Resolve-Path $src))
  try {
    $w = $img.Width; $h = [int]($w / $aspect)
    if ($h -gt $img.Height) { $h = $img.Height; $w = [int]($h * $aspect) }
    $x = [int](($img.Width - $w) / 2); $y = [int](($img.Height - $h) / 2)
    $ow = [Math]::Min($w, 1500); $oh = [int]($ow / $aspect)
    $bmp = New-Object Drawing.Bitmap $ow, $oh
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.DrawImage($img, (New-Object Drawing.Rectangle 0, 0, $ow, $oh), (New-Object Drawing.Rectangle $x, $y, $w, $h), [Drawing.GraphicsUnit]::Pixel)
    $g.Dispose(); $bmp.Save($dest, [Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
  } finally { $img.Dispose() }
}

# 1. Unpack the running set (or start a new one) into a work folder.
$work = Join-Path ([IO.Path]::GetTempPath()) ("setsmith-card-" + [guid]::NewGuid().ToString("N").Substring(0, 8))
$setDir = Join-Path $work "set"
New-Item -ItemType Directory $setDir -Force | Out-Null
if (Test-Path $Set) { [IO.Compression.ZipFile]::ExtractToDirectory($Set, $setDir) }
else { New-Item -ItemType Directory (Split-Path $Set) -Force | Out-Null; [IO.File]::WriteAllText((Join-Path $setDir "set"), $newHeader[$Game], $utf8) }
$parts = Split-SetText ([IO.File]::ReadAllText((Join-Path $setDir "set")))
if (-not ($parts.head -match "^game: $Game$")) { throw "$Set is not a $Game set." }
$setStyle = (($parts.head | Where-Object { $_ -match "^stylesheet:" }) -replace "^stylesheet:\s*", "")

# 2. Turn the card file into a card block.
$block = New-Object Collections.Generic.List[string]
$block.Add("card:")
foreach ($l in ([IO.File]::ReadAllText((Resolve-Path $CardFile)) -replace "`r", "" -replace "^\uFEFF", "") -split "`n") {
  if ($l.Trim() -ne "") { $block.Add("`t" + $l) }
}
$name = Get-Field $block "name"
if (-not $name) { throw "The card file has no 'name:' line." }
try { & (Join-Path $PSScriptRoot "card-check.ps1") -Game $Game -CardFile $CardFile } catch { "check: the checker failed: $_" }

# Gold cards (two or more colors in the cost, hybrid pairs not counted) on the default frame get the
# Spock look: M15 Altered, plus the smooth borderless crown when legendary.
if ($Game -eq "magic" -and -not (Get-Field $block "stylesheet")) {
  $cost = (Get-Field $block "casting cost").ToUpper() -replace "[WUBRG]/[WUBRG]", ""
  $colors = @([regex]::Matches($cost, "[WUBRG]") | ForEach-Object { $_.Value } | Select-Object -Unique)
  if ($colors.Count -ge 2) {
    $block.Add("`tstylesheet: m15-altered")
    if ((Get-Field $block "super type") -match "Legendary" -and -not (Get-Field $block "has styling")) {
      $block.Add("`thas styling: true"); $block.Add("`tstyling data:"); $block.Add("`t`tlegend crown: borderless")
    }
  }
}

# Sagas get as many chapter boxes and numerals as they have chapters. Classes and Cases share the frame but not the chapters.
$style = Get-Field $block "stylesheet"; if (-not $style) { $style = $setStyle }
if ($Game -eq "magic" -and $style -eq "m15-saga" -and (Get-Field $block "sub type") -notmatch "\b(Class|Case)\b" -and
    (Get-Styling $block "other options") -notmatch "\b(class|case)\b") { Add-SagaStyling $block }

# 3. Find a card with the same name to replace.
#    With -Variant N, the Nth card with that name (none yet means a new card).
$index = -1
$same = @(for ($i = 0; $i -lt $parts.cards.Count; $i++) { if ((Get-PlainName $parts.cards[$i]) -eq (Get-PlainName $block)) { $i } })
if ($Variant -gt 0) { if ($same.Count -ge $Variant) { $index = $same[$Variant - 1] } }
elseif ($same.Count -gt 0) { $index = $same[-1] }

# 4. Art: crop a new image into the set, or keep what the replaced card had. "image 2" is the back face.
$old = if ($index -ge 0) { $parts.cards[$index] } else { @() }
$block = [Collections.Generic.List[string]]($block | Where-Object { $_ -notmatch "^`t(image|image[ _]2|cutout|mainframe[ _]image|mainframe[ _]image[ _]2):" })
$aspect = Get-ArtAspect $block $setStyle
# Each picture with the fields that belong to it: layers cut from the same picture, and its artist.
foreach ($pic in @(
    @{ field = "image";   src = $Art;  layers = "cutout", "mainframe image"; credit = "illustrator", "credit" },
    @{ field = "image 2"; src = $Art2; layers = @("mainframe image 2");      credit = @("illustrator 2") })) {
  if ($pic.src) {
    $n = 1; while (Test-Path (Join-Path $setDir "image$n")) { $n++ }
    Save-CroppedArt $pic.src $aspect (Join-Path $setDir "image$n")
    $block.Add("`t$($pic.field): image$n")
    foreach ($f in $pic.layers) { if (Get-Field $old $f) { "dropped: $f (it was cut to fit the old art)" } }
  } else {
    foreach ($f in @($pic.field) + $pic.layers + $pic.credit) {
      $value = Get-Field $old $f
      if ($value -and -not (Get-Field $block $f)) { $block.Add("`t${f}: $value") }
    }
  }
}
if ($index -ge 0) { $parts.cards[$index] = $block; "replaced: $name" }
else { $parts.cards.Add($block); $index = $parts.cards.Count - 1; "added: $name" }

# 5. Write the set and draw only this card. The whole set is loaded, so its collector number counts the other cards.
$all = @($parts.head) + @($parts.cards | ForEach-Object { $_ }) + @($parts.tail)
[IO.File]::WriteAllText((Join-Path $setDir "set"), ($all -join "`n") + "`n", $utf8)
$outDir = Join-Path $work "out"
# Magic layouts are 375 units wide: zoom 4 is 1500 px, which keeps thin lines in the art whole.
$zoom = if ($Game -eq "magic") { "4" } else { "1" }
$rendered = Join-Path $outDir "card.png"
$oldPath = $env:PATH
$env:PATH = "C:\Windows\system32;C:\Windows"
Push-Location (Split-Path $exe)
# One Setsmith at a time. Older builds rewrite the settings file when they end, and two at once can cut it short.
$lock = New-Object Threading.Mutex $false, "setsmith-command-line"
try { [void]$lock.WaitOne() } catch [Threading.AbandonedMutexException] { }
try { $msgs = & $exe --export-images $setDir $rendered --zoom $zoom --card ($index + 1) 2>&1 } finally { $lock.ReleaseMutex(); $lock.Dispose() }
Pop-Location
$env:PATH = $oldPath
if (-not (Test-Path $rendered)) { $msgs; throw "Setsmith did not produce an image." }
# A build from before --card draws every card, and the first one would pass for this one.
if (@(Get-ChildItem $outDir).Count -ne 1) { throw "Setsmith's build is too old for card.ps1. Run tools\check.ps1 (on Linux tools/linux/setup.sh)." }

# 6. Save the set (old copy as .bak) and the PNG.
$newZip = Join-Path $work "new.mse-set"
[IO.Compression.ZipFile]::CreateFromDirectory($setDir, $newZip)
if (Test-Path $Set) { Copy-Item $Set "$Set.bak" -Force }
Copy-Item $newZip $Set -Force
New-Item -ItemType Directory $pngDir -Force | Out-Null
$safe = ($name -replace '[\\/:*?"<>|]', "").Trim()
if ($Variant -gt 0) { $safe = "$safe ($Variant)" }
$png = Join-Path $pngDir "$safe.png"
Copy-Item $rendered $png -Force
Remove-Item $work -Recurse -Force

"png: $png"
"set: $Set"
if ($msgs) { "setsmith printed:"; $msgs | Select-Object -First 15; exit 1 }
exit 0
