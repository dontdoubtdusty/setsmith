<#
.SYNOPSIS
  Tests the /card tools: drawing one card of a set, alt arts, art kept on a redo, Saga chapters, and the checker's warnings.

.DESCRIPTION
  Works on small sets in a temp folder, never on the owner's sets. Takes about half a minute; needs build\setsmith.com.
  -CardScript tests another copy of card.ps1 (it must sit in a tools folder next to a build).
  Ends with "CARD TOOLS OK" or "CARD TOOLS FAILED".
#>
param([string]$CardScript = (Join-Path $PSScriptRoot "card.ps1"))

$ErrorActionPreference = "Stop"
$root = Join-Path ([IO.Path]::GetTempPath()) ("setsmith-card-test-" + [guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory $root | Out-Null

# Older builds rewrite the settings on every run: work with a copy, and check at the end that the real file is whole.
$settings = Join-Path $env:APPDATA "Setsmith\setsmith.config"
if (Test-Path $settings) { Copy-Item $settings (Join-Path $root "setsmith.config") }
$oldUserDir = $env:SETSMITH_USER_DIR
$env:SETSMITH_USER_DIR = Join-Path $root "settings"
New-Item -ItemType Directory $env:SETSMITH_USER_DIR | Out-Null
if (Test-Path $settings) { Copy-Item $settings $env:SETSMITH_USER_DIR }

# Shared by the four groups, which run at the same time.
$common = {
  param($CardScript, $dir)
  $ErrorActionPreference = "Stop"
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  Add-Type -AssemblyName System.Drawing
  New-Item -ItemType Directory $dir -Force | Out-Null
  $exe = Join-Path (Split-Path (Split-Path $CardScript)) "build\setsmith.com"
  $utf8 = New-Object Text.UTF8Encoding $true

  function Test-That([string]$what, [bool]$ok, $extra) { if ($ok) { "ok      $what" } else { "FAILED  $what $extra" } }
  # Writes a card file and runs card.ps1 on it; returns what it printed.
  function New-Card([string]$game, [string]$set, [string]$text, [hashtable]$more = @{}) {
    $file = Join-Path $dir "card.txt"; [IO.File]::WriteAllText($file, $text, $utf8)
    $extra = @(foreach ($k in $more.Keys) { "-$k"; $more[$k] })
    return @(& powershell -NoProfile -ExecutionPolicy Bypass -File $CardScript -Game $game -CardFile $file -Set $set @extra)
  }
  function Get-Png($out) { return ($out -match "^png: ") -replace "^png: ", "" }
  function Read-Set([string]$set) {
    $zip = [IO.Compression.ZipFile]::OpenRead($set)
    try { $r = New-Object IO.StreamReader $zip.GetEntry("set").Open(); try { return $r.ReadToEnd() } finally { $r.Dispose() } } finally { $zip.Dispose() }
  }
  # Replaces the set's text, as Setsmith does when it saves, and can add a picture.
  function Edit-Set([string]$set, [scriptblock]$change, [string]$picture, [string]$as) {
    $text = & $change (Read-Set $set)
    $zip = [IO.Compression.ZipFile]::Open($set, "Update")
    try {
      $zip.GetEntry("set").Delete(); $w = New-Object IO.StreamWriter $zip.CreateEntry("set").Open(), $utf8
      try { $w.Write($text) } finally { $w.Dispose() }
      if ($picture) { [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $picture, $as) }
    } finally { $zip.Dispose() }
  }
  function New-Picture([string]$name, [string]$color) {
    $path = Join-Path $dir $name; $b = New-Object Drawing.Bitmap 400, 400; $g = [Drawing.Graphics]::FromImage($b)
    $g.Clear([Drawing.Color]::FromName($color)); $g.Dispose(); $b.Save($path); $b.Dispose(); return $path
  }
  # Exports with the same lock as card.ps1, so no two Setsmiths run at once.
  function Export-Set([string[]]$options) {
    $lock = New-Object Threading.Mutex $false, "setsmith-command-line"; try { [void]$lock.WaitOne() } catch [Threading.AbandonedMutexException] { }
    Push-Location (Split-Path $exe); try { return @(& $exe --export-images @options 2>&1) } finally { Pop-Location; $lock.ReleaseMutex(); $lock.Dispose() }
  }
  function Get-Hash([string]$path) { return (Get-FileHash $path).Hash }
}

$magic = {
  $set = Join-Path $dir "magic.mse-set"
  $bird = "name: Test Bird {0}`ncasting cost: 1U`nsuper type: Creature`nsub type: Bird`nrarity: common`npower: 1`ntoughness: 1"
  $a = New-Card magic $set ($bird -f "A"); $null = New-Card magic $set ($bird -f "B"); $c = New-Card magic $set ($bird -f "C")
  # The middle card must look exactly as it does in an export of the whole set, collector number included.
  $b = New-Card magic $set ($bird -f "B")
  $null = Export-Set $set, (Join-Path $dir "all\{card.name}.png"), "--zoom", "4"
  $bad = Export-Set $set, (Join-Path $dir "bad\x.png"), "--card", "9"
  Test-That "a redo of the middle card keeps three cards" (([regex]::Matches((Read-Set $set), "(?m)^card:")).Count -eq 3)
  Test-That "one card alone looks the same as in the whole set" ((Get-Hash (Get-Png $b)) -eq (Get-Hash (Join-Path $dir "all\Test Bird B.png")))
  Test-That "--card past the end is refused" ("$bad" -match "1 to 3" -and -not (Test-Path (Join-Path $dir "bad\x.png"))) "$bad"
  # Alt arts: same name, own number each.
  $red = New-Picture "red.png" "Red"; $blue = New-Picture "blue.png" "Blue"
  $v1 = New-Card magic $set ($bird -f "V") @{ Variant = 1; Art = $red }; $v2 = New-Card magic $set ($bird -f "V") @{ Variant = 2; Art = $blue }
  $h1 = Get-Hash (Get-Png $v1); $h2 = Get-Hash (Get-Png $v2)
  $v1 = New-Card magic $set ($bird -f "V") @{ Variant = 1 }
  Test-That "-Variant draws the asked version" ($h1 -ne $h2 -and (Get-Hash (Get-Png $v1)) -eq $h1 -and (Get-Png $v1) -like "*V (1).png")
  Test-That "-Variant redo adds no card" (([regex]::Matches((Read-Set $set), "(?m)^card:")).Count -eq 5)
}

$dfc = {
  $set = Join-Path $dir "dfc.mse-set"
  $card = "name: Test's Moon`ncasting cost: 1G`nstylesheet: m15-mainframe-dfc`nsuper type: Creature`nsub type: Wolf`nrarity: rare`npower: 2`ntoughness: 2`nname 2: Back`nsuper type 2: Creature`nsub type 2: Wolf`npower 2: 4`ntoughness 2: 4`nindicator 2: green`ncard color 2: green"
  $one = New-Card magic $set ($card + "`nillustrator: Ada") @{ Art = (New-Picture "f.png" "Gold"); Art2 = (New-Picture "b.png" "Purple") }; $h = Get-Hash (Get-Png $one)
  # Setsmith saves keys with underscores...
  Edit-Set $set { param($t) $t -replace "(?m)^`timage 2:", "`timage_2:" }
  $two = New-Card magic $set $card; $text = Read-Set $set
  Test-That "a redo keeps the back art and the artist" ($text -match "image[ _]2: image2" -and $text -match "illustrator: Ada")
  Test-That "the double-faced picture is unchanged" ((Get-Hash (Get-Png $two)) -eq $h)
  # ...and turns a straight apostrophe into a curly one.
  Edit-Set $set { param($t) $t -replace "Test's", "Test$([char]0x2019)s" }
  $null = New-Card magic $set $card
  Test-That "a redo finds a name with an apostrophe" (([regex]::Matches((Read-Set $set), "(?m)^card:")).Count -eq 1)
}

# Sagas: a card file with only its chapters must look like one with the right styling lines written by hand.
$saga = {
  $set = Join-Path $dir "saga.mse-set"
  function New-Saga([int]$chapters, [string]$styling, [string]$sub = "Saga") {
    $text = "name: Test Tale`ncasting cost: 2U`nstylesheet: m15-saga`nsuper type: Enchantment`nsub type: $sub`nrarity: rare"
    foreach ($i in 1..$chapters) { $text += "`nlevel $i text:`n`tScry $i." }
    return New-Card magic $set ($text + $styling)
  }
  $by = "`nhas styling: true`nstyling data:`n`t"
  $reminder = "`n`talternate reminder: As this Saga enters and after your draw step, add a lore counter. Sacrifice after"
  foreach ($c in @(2, "two", "1,2,0,", "II"), @(4, "four", "1,2,3,4,", "IV")) {
    $auto = Get-Hash (Get-Png (New-Saga $c[0])); $text = Read-Set $set
    $hand = Get-Hash (Get-Png (New-Saga $c[0] "${by}chapter textboxes: $($c[1])`n`tsnap chapter to box: $($c[2])$reminder $($c[3])."))
    Test-That "a Saga with $($c[0]) chapters gets $($c[0]) boxes and Sacrifice after $($c[3])" ($auto -eq $hand -and $text -match "Sacrifice after $($c[3])\.")
  }
  $null = New-Saga 3
  Test-That "a Saga with three chapters gets no extra lines" ((Read-Set $set) -notmatch "styling data")
  $null = New-Saga 2 "${by}chapter textboxes: two"; $text = Read-Set $set
  Test-That "a Saga's own layout is left alone" ($text -notmatch "snap chapter" -and $text -notmatch "alternate reminder")
  $null = New-Saga 3 "${by}snap chapter to box: 1,1,2,3,"; $text = Read-Set $set
  Test-That "chapters that share a box count in the reminder" ($text -match "Sacrifice after IV\." -and $text -notmatch "chapter textboxes")
  $null = New-Saga 4 "${by}shrink name text: 1`n`talternate reminder: My own words."; $text = Read-Set $set
  Test-That "a Saga keeps its other styling and its own reminder" ($text -match "shrink name text: 1" -and $text -match "My own words" -and $text -notmatch "Sacrifice after" -and
    $text -match "chapter textboxes: four" -and ([regex]::Matches($text, "(?m)^`t(has styling|styling data):")).Count -eq 2)
  $null = New-Saga 2 "" "Class"
  Test-That "a Class on the Saga frame gets no Saga lines" ((Read-Set $set) -notmatch "styling data")
}

$uvs = {
  $set = Join-Path $dir "uvs.mse-set"
  $card = "card type: character`nname: Test Hero`nrule text:`n`tENHANCE {C}: Draw 1 card.`nhand size: 6`nhealth: 31`nsymbol 1: fire`nrarity: CH"
  $green = New-Picture "g.png" "Green"; $null = New-Card uvs $set $card @{ Art = $green }
  $b = New-Object Drawing.Bitmap 744, 1039; $g = [Drawing.Graphics]::FromImage($b); $g.FillRectangle([Drawing.Brushes]::White, 300, 200, 150, 300); $g.Dispose()
  $cut = Join-Path $dir "cut.png"; $b.Save($cut); $b.Dispose()
  Edit-Set $set { param($t) $t.TrimEnd() + "`n`tcutout: image9`n" } $cut "image9"
  $null = Export-Set $set, (Join-Path $dir "cut-all\x.png"), "--zoom", "1"
  $kept = New-Card uvs $set $card
  Test-That "a redo keeps the cutout" ((Read-Set $set) -match "cutout: image9" -and (Get-Hash (Get-Png $kept)) -eq (Get-Hash (Join-Path $dir "cut-all\x.png")))
  $new = New-Card uvs $set $card @{ Art = $green }
  Test-That "new art drops the cutout and says so" ((Read-Set $set) -notmatch "cutout:" -and "$new" -match "dropped: cutout")

  # The checker: what it must catch, and a card it must leave alone.
  $check = Join-Path (Split-Path $CardScript) "card-check.ps1"
  if (-not (Test-Path $check)) { "FAILED  there is no checker"; return }
  $attack = "card type: attack`nname: X`nkeywords: Stun: 1`nrule text:`n`t{0}`ndifficulty: 5`ncheck: 3`nblock: 1`nblock zone: mid`nspeed: {1}`ndamage: 5`nattack zone: mid`nsymbol 1: fire"
  $cases = @(
    @("uvs", "an attack on the line passes", ($attack -f "BLITZ: Your next attack gets +1 damage.", 4), "nothing unusual"),
    @("uvs", "ENHANCE on an attack", ($attack -f "ENHANCE: This attack gets +1 damage.", 4), "use BLITZ"),
    @("uvs", "2 points over the line", ($attack -f "BLITZ: Draw 1 card.", 6), "2 over the usual 9"),
    @("uvs", "opponent", ($attack -f "BLITZ: Your opponent discards 1 card.", 4), "your rival"),
    @("uvs", "a missing field", "card type: foundation`nname: X`ndifficulty: 1`ncheck: 5`nsymbol 1: fire", "missing for foundation: block"),
    @("uvs", "a character that cannot pay Flip", "card type: character`nname: X`nhand size: 6`nhealth: 31`nsymbol 1: fire`nrule text:`n`tENHANCE Flip: Draw 1 card.", "cannot pay a bare"),
    @("magic", "a normal common passes", "name: X Bird`ncasting cost: 1U`nsuper type: Creature`nsub type: Bird`nrarity: common`npower: 1`ntoughness: 2`nrule text:`n`tFlying`n`tWhen this creature enters, scry 1. (Look at the top card of your library. You may put that card on the bottom.)", "nothing unusual"),
    @("magic", "reminder text that would print twice", "name: X`ncasting cost: 1B`nsuper type: Instant`nrarity: common`nrule text:`n`tDraw a card.`n`tFlashback 2B (You may cast this card from your graveyard.)", "prints twice"),
    @("magic", "its own name", "name: Ember Scout`ncasting cost: 1R`nsuper type: Creature`nsub type: Goblin`nrarity: common`npower: 2`ntoughness: 1`nrule text:`n`tWhen Ember Scout enters the battlefield, draw a card.", "this creature"),
    @("magic", "too big for its cost", "name: X`ncasting cost: 1G`nsuper type: Creature`nsub type: Bear`nrarity: common`npower: 5`ntoughness: 5", "big for its cost"),
    @("magic", "a legend's full name", "name: Odessa, Keeper`ncasting cost: 2RW`nsuper type: Legendary Creature`nsub type: Human`nrarity: rare`npower: 3`ntoughness: 4`nrule text:`n`tWhenever Odessa, Keeper attacks, draw a card.", "short name")
  )
  foreach ($c in $cases) {
    $file = Join-Path $dir "check.txt"; [IO.File]::WriteAllText($file, $c[2], $utf8)
    $out = (& $check -Game $c[0] -CardFile $file) -join " / "
    Test-That "checker: $($c[1])" ($out.Contains($c[3])) "-> $out"
  }
}

$CardScript = (Resolve-Path $CardScript).Path
$jobs = @(foreach ($g in @{ magic = $magic; dfc = $dfc; saga = $saga; uvs = $uvs }.GetEnumerator()) {
  Start-Job -ScriptBlock ([scriptblock]::Create("$common`n$($g.Value)")) -ArgumentList $CardScript, (Join-Path $root $g.Key)
})
$null = Wait-Job $jobs
$out = @(foreach ($j in $jobs) { try { Receive-Job $j -ErrorAction Stop } catch { "FAILED  a test group stopped: $_" } })
Remove-Job $jobs
$env:SETSMITH_USER_DIR = $oldUserDir
$copy = Join-Path $root "setsmith.config"
if (Test-Path $copy) {
  $same = [Math]::Abs(@(Get-Content $settings).Count - @(Get-Content $copy).Count) -le 20
  $out += if ($same) { "ok      Setsmith's settings file is whole" } else { "FAILED  Setsmith's settings file changed size; the copy from before is $copy" }
}
$out
if ($out -match "^FAILED" -or -not $out) { "pictures and sets: $root"; "CARD TOOLS FAILED"; exit 1 }
Remove-Item $root -Recurse -Force
"CARD TOOLS OK ($($out.Count) tests)"; exit 0
