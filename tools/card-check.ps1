<#
.SYNOPSIS
  Warns about unusual stats, missing fields and outdated wording in /card card files. It never blocks a card.

.DESCRIPTION
  Prints one "check:" line per finding, or "check: nothing unusual". card.ps1 runs it before drawing.
  Real cards break these patterns too, so every line is a question to answer, not an error. What the user spelled out stays.
  The numbers come from counts of real cards; the reasons are in .claude/skills/card/reference/<game>.md.
  It cannot judge how strong an ability is.

  -CardFile takes several files; the file name is then printed before each finding (used to test many cards at once).
#>
param(
  [Parameter(Mandatory)][ValidateSet("magic", "uvs")][string]$Game,
  [Parameter(Mandatory)][string[]]$CardFile
)

$ErrorActionPreference = "Stop"

# Reads a card file into a table: key (with spaces) -> text, lines joined with a line break.
function Read-Card([string]$path) {
  $card = @{}; $key = $null
  foreach ($l in [IO.File]::ReadAllLines((Resolve-Path -LiteralPath $path))) {
    if ($l -match '^([a-z][a-z0-9_ ]*):\s?(.*)$') { $key = $Matches[1] -replace "_", " "; $card[$key] = $Matches[2].Trim() }
    elseif ($key -and $l -match '^\t(.*)$') { $card[$key] = ($card[$key] + "`n" + $Matches[1].Trim()).Trim() }
  }
  return $card
}

# Words in a text, without reminder text in parentheses.
function Get-WordCount([string]$text) { return [regex]::Matches(($text -replace '\([^)]*\)', ''), "[^\s]*\w[^\s]*").Count }

# Tests a list of (pattern, advice) pairs against a text. Case matters only in patterns that start with (?-i).
function Test-Wording([string]$text, $pairs) {
  foreach ($p in $pairs) { if ($text -match $p[0]) { "'$($Matches[0].Trim())': $($p[1])" } }
}

# ---------------------------------------------------------------- UniVersus

$uvsWording = @(
  @('\b(your )?opponents?\b', 'write "your rival"'),
  @('\bstaging area\b', 'write "stage"'),
  @('\bvitality\b', 'write "health"'),
  @('\bnext [^.]*attack this turn gets\b', 'drop "this turn": "Your next attack gets"'),
  @('\bdiscard \d+ momentum\b', 'write "Spend N momentum"'),
  @('\bplayable while committed\b', 'write [Tenacious] after the label'),
  @('\bdraw (a|one|two|three) cards?\b', 'write digits: "Draw 1 card"'),
  @("\b(can|don|doesn)('|\u2019)t\b", 'write "cannot" / "does not"'),
  @('\bwhenever\b', 'write "Response: After ..."'),
  @('\btarget\b', 'UVS has no targets: "1 rival foundation"'),
  @('\buntil end of turn\b', 'drop it: effects end with the turn'),
  @('\b(graveyard|library|exile|untap|tap)\b', 'a Magic word: discard pile, deck, remove, ready, commit'),
  @('\bface-?down\b', 'write "face down"'),
  @('\(maximum \+?\d', 'write "(max. +N)"'),
  @('\bdiscard the top \d+ cards? of your deck\b', 'write "Mill N"')
)
$uvsAttackKeywords = 'EX|Powerful|Stun|Throw|Echo|Tension|Frenzy|Flash|Quest'

# Findings for one UniVersus card.
function Test-UvsCard($c) {
  $type = $c["card type"]; $text = "$($c['rule text'])"; $kw = "$($c['keywords'])"
  if (-not $type) { "no card type"; return }

  # Fields
  $need = switch ($type) {
    "character" { "hand size", "health", "symbol 1" }
    "attack"    { "difficulty", "check", "block", "block zone", "speed", "damage", "attack zone", "symbol 1" }
    "backup"    { "difficulty", "check", "block", "block zone", "stamina", "symbol 1" }
    default     { "difficulty", "check", "block", "block zone", "symbol 1" }
  }
  $not = switch ($type) {
    "character" { "difficulty", "check", "block", "speed", "damage", "stamina" }
    "attack"    { "stamina", "hand size", "health" }
    "backup"    { "speed", "damage", "hand size", "health" }
    default     { "speed", "damage", "stamina", "hand size", "health" }
  }
  if ($c["face"] -eq "B side") { $need = @() }
  $missing = @($need | Where-Object { "$($c[$_])" -eq "" }); if ($missing) { "missing for ${type}: $($missing -join ', ')" }
  $extra = @($not | Where-Object { "$($c[$_])" -ne "" }); if ($extra) { "not printed on ${type}: $($extra -join ', ')" }

  # Stats
  $n = @{}; foreach ($k in "difficulty", "check", "block", "speed", "damage", "hand size", "health", "stamina") { $v = 0; if ([int]::TryParse("$($c[$k])", [ref]$v)) { $n[$k] = $v } }
  if ($type -eq "attack") {
    if ($n.ContainsKey("check") -and $n.check -ne 3) { "check $($n.check): 95% of attacks check 3$(if ($n.check -gt 3) { ', and a good check removes the main cost of an attack' })" }
    if ($n.ContainsKey("difficulty") -and $n.ContainsKey("speed") -and $n.ContainsKey("damage")) {
      $d = $n.difficulty; $sum = $n.speed + $n.damage
      if ($d -ge 3 -and $d -le 6) {
        $par = 2 * $d; $why = "2 x difficulty"
        if ($kw -match '\bThrow\b') { $par -= 2; $why += ", -2 Throw" }
        if ($kw -match '\bStun:? ?(\d)') { $par -= [int]$Matches[1]; $why += ", -$($Matches[1]) Stun" }
        if ($kw -match '\bEcho\b') { $par -= 1; $why += ", -1 Echo" }
        if ($kw -match '\bTension\b') { $par -= 1; $why += ", -1 Tension" }
        $off = $sum - $par
        $reason = if ($text -match 'difficulty|for each|\+X|only playable|cannot be (blocked|used)|Deadlock') { "the text may explain it" } else { "no reason found in the text" }
        if ($off -ge 2) { "speed + damage is $sum, $off over the usual $par ($why); $reason" }
        elseif ($off -eq 1) { "speed + damage is $sum, 1 over the usual $par ($why): the high end, give it a reason" }
        elseif ($off -le -3) { "speed + damage is $sum, $(-$off) under the usual $par ($why); $reason" }
      } else { "difficulty $($d): too few real attacks for a rule; compare the $sum speed + damage by hand (about 12-14 at 7, 12-16 at 8)" }
      if ($n.speed -gt $d + 1) { "speed $($n.speed) is rare at difficulty $d; past 4, each point costs the blocker a whole foundation" }
    }
    if ($n.ContainsKey("block") -and ($n.block -gt 3)) { "block +$($n.block): attacks have +1 or +2 (lower is better for the owner)" }
  }
  if ($type -in "foundation", "asset", "backup" -and $n.ContainsKey("check") -and $n.check -ne 5) { "check $($n.check): ${type}s nearly always check 5" }
  if ($type -eq "foundation") {
    if ($n.ContainsKey("difficulty") -and $n.difficulty -gt 3) { "difficulty $($n.difficulty): 98% of foundations are 0 to 3" }
    if ($n.ContainsKey("block") -and ($n.block -lt 2 -or $n.block -gt 3)) { "block +$($n.block): foundations have +2 or +3 (lower is better for the owner)" }
  }
  if ($type -eq "character" -and $n.ContainsKey("hand size") -and $n.ContainsKey("health")) {
    $band = @{ 4 = 38, 42; 5 = 30, 37; 6 = 28, 34; 7 = 20, 24; 8 = 19, 22 }[$n["hand size"]]
    if (-not $band) { "hand size $($n['hand size']): real characters have 5, 6 or 7" }
    elseif ($n.health -lt $band[0] -or $n.health -gt $band[1]) { "health $($n.health) with hand size $($n['hand size']): the usual range is $($band -join '-')" }
  }

  # Labels and costs that do nothing on this card type
  $labels = @([regex]::Matches($text, '(?im)^(?:first |deadlock )?(blitz|enhance|response|form)\b([^:]*):(.*)$'))
  foreach ($l in $labels) {
    $label = $l.Groups[1].Value.ToUpper(); $cost = $l.Groups[2].Value; $effect = $l.Groups[3].Value.Trim()
    if ($label -eq "BLITZ" -and $type -ne "attack") { "BLITZ never works on a $($type): use ENHANCE" }
    if ($label -eq "ENHANCE" -and $type -eq "attack" -and $cost -notmatch '\[') { "ENHANCE on an attack is the old wording: use BLITZ" }
    if ($label -eq "FORM" -and $type -eq "attack" -and $cost -notmatch '\[') { "FORM on an attack does nothing without a zone, such as [Discard Pile]" }
    if ($label -eq "FORM" -and $effect -match '\b(this|your) attack gets\b') { "FORM is played when no attack is going on: write ""Your next attack gets""" }
    if ($label -eq "RESPONSE" -and $effect -notmatch '^(After|Before|At)\b' -and $cost -notmatch '\b(After|Before)\b') { "RESPONSE should start with After, Before or At the start of" }
    if ($type -eq "character" -and $cost -match '\b(Flip|Sacrifice|Remove)\s*(,|$)') { "a character cannot pay a bare ""$($Matches[1]):"" cost" }
    if ($cost -match 'Tenacious' -and $cost -match '(\bCommit\b(?! \d)|\{C\})') { "[Tenacious] with a Commit cost: a committed card cannot commit again" }
    if ($cost -match 'Once per turn' -and $cost -match '\bFlip\s*(,|$)') { "[Once per turn] is not needed with Flip: a flipped card has no text" }
    if ($cost -match '(?-i)\bCommit\s*(,|$)') { "write the commit cost as {C}: real cards print the icon" }
  }
  if ($type -eq "action" -and -not $labels) { "an action needs an ENHANCE, RESPONSE or FORM, or it can only block" }
  if ($type -ne "attack" -and $kw -match "\b($uvsAttackKeywords)\b") { "$($Matches[1]) is an attack keyword and does nothing on a $type" }
  if ($type -ne "backup" -and $kw -match '\bElusive\b') { "Elusive works only on backups" }
  if ($kw -match '\bFlash\b' -and ("$kw $text" -match '\b(BLITZ|EX|Powerful|Stun|Frenzy|Tension)\b')) { "Flash skips the step where $($Matches[1]) is used" }

  Test-Wording $text $uvsWording

  # Lines that got real cards banned or reworded
  if ($text -match 'progressive difficulty') { "it avoids progressive difficulty, like several banned cards: keep the rest of the card modest" }
  if ($text -match 'cannot be blocked') { "it cannot be blocked: blocking is how the rival answers" }
  if ($text -match '(return|add) this card[^.]*\bhand\b' -and $text -notmatch 'once per game') { "it comes back to hand: limit it (once per game) or remove it after use" }
  if ($text -match 'gets? \+(\d+ [^.]*for each|X)' -and $text -notmatch '\(max\.') { "a growing bonus with no cap: add ""(max. +N)"" or say why it cannot run away" }
  if ($text -match '\bready this (card|character)\b' -and $text -notmatch 'per turn|per game|Combat Phase') { "it readies itself with no limit: add [Once per turn]" }

  $max = @{ attack = 212; foundation = 181; character = 319 }[$type]
  if ($max -and $text.Length -gt $max) { "$($text.Length) characters of text: 9 in 10 real ${type}s have $max or fewer" }
}

# ---------------------------------------------------------------- Magic

$magicWording = @(
  @('\benters? the battlefield\b', 'write "enters"'),
  @('\bcomes? into play\b', 'write "enters"'),
  @('\bconverted mana cost\b', 'write "mana value"'),
  @('\btarget creature or player\b', 'write "any target"'),
  @('\bany time you could cast a sorcery\b', 'write "Activate only as a sorcery."'),
  @('\bactivate this ability only\b', 'write "Activate only ..."'),
  @('\b(he or she|his or her)\b', 'write "they" / "their"'),
  @('\bhighest\b', 'write "greatest"'),
  @('\b(pre|post)combat main phase\b', 'write "first" / "second main phase"'),
  @('\bput an? [^.]*token[^.]* onto the battlefield\b', 'write "create"'),
  @('\bto your mana pool\b', 'write "Add R."'),
  @('\bremove[sd]? [^.]*from the game\b', 'write "exile"'),
  @("\bcan('|\u2019)t be regenerated\b", 'leave it out'),
  @('\bcan(''|\u2019)t be blocked until end of turn\b', 'write "can''t be blocked this turn"'),
  @('(?<!when(ever)? (a|an|each|target)? ?)\b(player|opponent|controller) sacrifices (a|an|two) (?![^.]*of their choice)[^.,]*', 'add "of their choice"'),
  @('\{(\d+|[WUBRGCTXSE])(/[WUBRGP])?\}', 'no braces: Setsmith turns plain letters into symbols'),
  @('(?-i)\b(First strike|Vigilance|Menace|Trample|Lifelink|Haste|Deathtouch), ([a-z ]+, )*reach\b', 'reach now goes first: "Reach, trample"'),
  @('(?-i)[^\n]\. [Aa]dd (one|two|three) mana of any color to', 'write "Add one mana of any color."')
)
# Points of power + toughness each keyword costs (creatures of 2018-2026).
$keywordPoints = [ordered]@{ 'double strike' = 2.7; 'flying' = 1.5; 'hexproof' = 1.5; 'deathtouch' = 1.0; 'prowess' = 0.9; 'haste' = 0.8; 'lifelink' = 0.8; 'menace' = 0.8; 'first strike' = 0.75; 'flash' = 0.5; 'defender' = -1.2 }

# Total mana value and the number of colored symbols in a cost such as 2UR, X1G or 1{W/U}.
function Get-Mana([string]$cost) {
  $mv = 0; $pips = 0
  foreach ($m in [regex]::Matches(($cost.ToUpper() -replace '[{}]', ''), '(\d+|[WUBRGCS2H])/([WUBRGPH])|\d+|[WUBRGCSX]')) {
    if ($m.Value -eq "X") { continue }
    if ($m.Value -match '^\d+$') { $mv += [int]$m.Value } else { $mv++; if ($m.Value -match '[WUBRG]') { $pips++ } }
  }
  return @{ value = $mv; pips = $pips }
}

# Findings for one Magic card.
function Test-MagicCard($c) {
  $super = "$($c['super type'])"; $text = "$($c['rule text'])"; $rarity = "$($c['rarity'])"; $name = "$($c['name'])"
  $style = "$($c['stylesheet'])"; $legend = $super -match 'Legendary'; $creature = $super -match 'Creature'; $token = $super -match 'Token'
  $plain = $text -replace '\([^)]*\)', ''

  # Fields
  if (-not $super) { "no super type" }
  if (-not $c["casting cost"] -and $super -notmatch 'Land|Token') { "no casting cost" }
  if ($creature -and ("$($c['power'])" -eq "" -or "$($c['toughness'])" -eq "")) { "a creature needs power and toughness" }
  if (-not $creature -and "$($c['power'])" -ne "" -and "$($c['sub type'])" -notmatch 'Vehicle|Spacecraft') { "power and toughness on something that is not a creature" }
  if ($creature -and -not $c["sub type"]) { "a creature needs a creature type" }
  if (-not $rarity -and -not $token) { "no rarity" }
  elseif ($rarity -and $rarity -notin "common", "uncommon", "rare", "mythic rare", "special", "basic land") { "rarity '$rarity': use common, uncommon, rare or mythic rare" }
  if ($super -match 'Planeswalker' -and -not $c["loyalty"]) { "a planeswalker needs loyalty" }

  # Names a card may use for itself
  if ($name -and $text) {
    $permanent = $super -match 'Creature|Artifact|Enchantment|Land'
    if (-not $legend -and $permanent -and $super -notmatch 'Instant|Sorcery' -and $plain -match ("(?-i)(^|[^\w])" + [regex]::Escape($name) + "(?!\w|('|\u2019)s (power|toughness))")) {
      $self = if ($creature) { "this creature" } elseif ("$($c['sub type'])" -match 'Equipment|Aura|Vehicle') { "this $($Matches[0] -replace '.*', $c['sub type'].Split(' ')[0])" } elseif ($super -match '(Artifact|Enchantment|Land)') { "this $($Matches[1].ToLower())" } else { "this card" }
      "it uses its own name: a card that is not legendary says ""$self"""
    }
    if ($legend -and $name -match '^(.+?),' -and $plain.Contains($name)) { "a legend uses its short name, even the first time: ""$($Matches[1])""" }
  }

  Test-Wording $plain $magicWording
  if ($text -match '(?im)^[^\n(]*\b(ward|surveil|flashback|kicker|convoke|crew|cycling)\b[^\n(]*\(') { "Setsmith adds the reminder text of $($Matches[1].ToLower()) by itself: leave yours out, or it prints twice" }
  if ($rarity -in "common", "uncommon" -and $text -match '\bscry \d(?![^\n]*\()') { "a $rarity with scry prints its reminder text, and Setsmith does not add that one" }
  if ($text -match '(?m)(\bgets? [+-]\d+/[+-]\d+[^.]*\.)' -and $Matches[1] -notmatch 'until|this turn|as long as|for each|and has|and have' -and
      $super -match 'Instant|Sorcery') { "a boost on a spell with no end: add ""until end of turn""" }

  # Text budget per rarity
  $words = Get-WordCount $text; $max = @{ "common" = 29; "uncommon" = 40; "rare" = 51; "mythic rare" = 55 }[$rarity]
  if ($max -and $words -gt $max -and $super -notmatch 'Planeswalker|Saga') { "$words words of rules text: 9 in 10 real $rarity cards have $max or fewer" }

  # Creature size against the printed budget
  $p = 0; $t = 0
  if ($creature -and -not $token -and [int]::TryParse("$($c['power'])", [ref]$p) -and [int]::TryParse("$($c['toughness'])", [ref]$t) -and $c["casting cost"] -and $c["casting cost"] -notmatch 'X') {
    $mana = Get-Mana $c["casting cost"]
    $budget = 1.75 + 1.45 * $mana.value + 0.6 * [Math]::Max(0, $mana.pips - 1)
    $budget += @{ "uncommon" = 0.3; "rare" = 1.0; "mythic rare" = 1.5 }[$rarity]
    $why = @()
    $first = @($plain -split "`n" | Where-Object { $_ -match '^[A-Z][a-z ]+(, [a-z ]+)*\.?$' -and $_ -notmatch '\b(this|you|when)\b' }) -join ", "
    foreach ($k in $keywordPoints.Keys) { if ($first -match "\b$k\b") { $budget -= $keywordPoints[$k]; $why += $k } }
    $enters = [regex]::Match($plain, '(?im)^when[^\n]* enters[^\n]*').Value
    $cost = if (-not $enters) { 0 } elseif ($enters -match 'discards') { 1.55 } elseif ($enters -match 'search your library|return') { 1.5 } elseif ($enters -match '\bdraw') { 1.4 } `
            elseif ($enters -match 'counter|gets') { 1.3 } elseif ($enters -match 'create') { 1.1 } elseif ($enters -match 'destroy|exile|damage') { 1.1 } elseif ($enters -match 'scry|surveil|mill') { 0.5 } else { 0.5 }
    if ($cost) { $budget -= $cost; $why += "enters ability" }
    # The model misses by about 1 point, so only a clear distance is worth a line.
    $off = $p + $t - $budget; $note = "$p/$t at mana value $($mana.value)"
    $detail = "the usual total is about $([Math]::Round($budget, 1))$(if ($why) { ' after ' + ($why -join ', ') })"
    $drawback = $plain -match "can('|\u2019)t (attack|block)|enters tapped|sacrifice (it|this)|you lose|discard a card|doesn('|\u2019)t untap|at the beginning of your upkeep"
    if ($off -ge 1.75) { "${note}: big for its cost, $detail; $(if ($drawback) { 'the drawback may explain it (most are worth under 1 point)' } else { 'no drawback found' })" }
    elseif ($off -le -4) { "${note}: small for its cost, $detail; fine if the text is the point" }
  }

  # Lines that got real cards banned
  if ($plain -match "without paying (its|their) mana cost" -and $plain -notmatch 'mana value') { "free casting with no mana value limit" }
  if ($plain -match "rather than pay this spell('|\u2019)s mana cost") { "it can skip its own cost: keep the rest modest" }
  if ($plain -match 'whenever [^.]*becomes the target|whenever [^.]*becomes? untapped|whenever [^.]*counters? (is|are) put' -and $plain -notmatch 'once each turn') { "a trigger that is easy to repeat: add ""This ability triggers only once each turn.""" }
  if ($plain -match '(?m)^0:' ) { "an ability that costs nothing: check for loops" }
}

# ---------------------------------------------------------------- Run

foreach ($file in $CardFile) {
  $card = Read-Card $file
  $found = @(if ($Game -eq "uvs") { Test-UvsCard $card } else { Test-MagicCard $card })
  $label = if ($CardFile.Count -gt 1) { "check: $(Split-Path $file -Leaf): " } else { "check: " }
  if ($found) { $found | Select-Object -Unique | ForEach-Object { "$label$_" } } else { "${label}nothing unusual" }
}
