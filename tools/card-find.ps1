<#
.SYNOPSIS
  Finds a few real cards that resemble a planned card, to compare numbers and wording. Used by the /card skill.

.DESCRIPTION
  Reads card text that exists only on the owner's PC (study\, never committed). Without it, it says so and stops.

  -Text takes one or more phrases (regular expressions) from the planned rules text, separated by ";". Cards that match
  more of them come first, then the ones closest in cost, then the newest. A card must match at least one phrase.
  UniVersus cards with the current wording always come before older ones.
  -Type is part of the type line: creature, instant, "creature bird" (Magic), or attack, foundation, character (UniVersus).
  -Cost is mana value (Magic) or difficulty (UniVersus).
  -Name looks a card up by its exact name instead, to see whether a name is taken.

.EXAMPLE
  tools\card-find.ps1 -Game magic -Type creature -Cost 2 -Text "flying; enters, scry"
.EXAMPLE
  tools\card-find.ps1 -Game uvs -Type attack -Cost 5 -Text "Commit 1 foundation; \+\d damage"
#>
param(
  [Parameter(Mandatory)][ValidateSet("magic", "uvs")][string]$Game,
  [string]$Text,
  [string]$Type,
  [int]$Cost = -1,
  [string]$Name,
  [int]$Top = 5
)

$ErrorActionPreference = "Stop"
try { [Console]::OutputEncoding = [Text.Encoding]::UTF8 } catch { }
$phrases = @($Text -split '\s*;\s*' | Where-Object { $_ })
if (-not $phrases -and -not $Name) { throw "Give -Text or -Name." }
$study = Join-Path (Split-Path $PSScriptRoot) "study"
$file = Join-Path $study $(if ($Game -eq "magic") { "card-skill/magic-cards.tsv" } else { "uvs-cards/cards.json" })
if (-not (Test-Path $file)) { "no card data on this computer: skip the comparison"; exit 0 }

# UniVersus sets with the current frame and wording; older cards teach outdated text.
$current = "ft01", "sf62x", "tk802", "mha09", "gdz01", "kf0x", "ggs01", "tmnt01", "sf60x", "bl01", "promo2026"

# One entry per card: name, type, cost, age (0 = newest), search text and the line to print.
$hits = New-Object Collections.Generic.List[object]
$typeWords = @($Type -split '\s+' | Where-Object { $_ })

# Adds a card when it fits the type and matches a phrase (or the name).
function Add-Hit($cardName, $cardType, [double]$cardCost, [int]$age, $rules, $line) {
  if ($Name) { if ($cardName -ne $Name) { return }; $score = 1 }
  else {
    foreach ($w in $typeWords) { if ($cardType -notmatch "\b$([regex]::Escape($w))\b") { return } }
    $score = 0; foreach ($t in $phrases) { if ($rules -match $t) { $score++ } }
    if (-not $score) { return }
  }
  $far = if ($Cost -ge 0) { [Math]::Abs($cardCost - $Cost) } else { 0 }
  $hits.Add([pscustomobject]@{ score = $score; far = $far; age = $age; line = $line })
}

if ($Game -eq "magic") {
  $pattern = if ($phrases) { New-Object regex(($phrases -join "|"), "IgnoreCase") } else { $null }
  foreach ($l in [IO.File]::ReadLines($file)) {
    # Quick test on the whole line first: splitting 33,000 lines is the slow part.
    if ($Name) { if (-not $l.StartsWith("$Name`t", "OrdinalIgnoreCase")) { continue } } elseif (-not $pattern.IsMatch($l)) { continue }
    $f = $l.Split("`t")
    # Cards that exist only in the online game use words paper cards do not.
    if ($f[7] -match '\bconjure|\bperpetual|\bseeks? ') { continue }
    $size = if ($f[6] -match '\d|\*') { " $($f[6])" } else { "" }
    Add-Hit $f[0] $f[3] ([double]$f[2]) (2030 - [int]$f[5]) $f[7] "$($f[0])  $($f[1])  $($f[3])$size  ($($f[4]), $($f[5]))`n    $($f[7])"
  }
} else {
  foreach ($c in ([IO.File]::ReadAllText($file) | ConvertFrom-Json)) {
    $d = 0; [void][int]::TryParse("$($c.stats.Difficulty)", [ref]$d)
    $rules = ($c.text -replace '(?<=[\w:])\*\*(?=[\w\[])', ' ' -replace '\*\*', '' -replace '\s*\n\s*', ' | ')
    $stats = @(foreach ($p in $c.stats.PSObject.Properties) { if ($p.Value -and $p.Value -ne "-") { "$($p.Name -replace 'Control', 'Check' -replace 'Attack', 'Speed / damage' -replace 'Vitality', 'Health') $($p.Value)" } }) -join ", "
    $age = if ($c.code -in $current) { 0 } else { 5 }
    Add-Hit $c.name $c.type $d $age $rules "$($c.name)  $($c.type)  $stats  ($($c.code)-$($c.number),$($c.rarity))`n    $rules"
  }
}
if (-not $hits.Count) { if ($Name) { "no real card is called '$Name'" } else { "no match: try fewer or shorter phrases" }; exit 0 }
# Current UniVersus cards first: the older ones teach outdated wording.
$hits | Sort-Object @{ e = { if ($Game -eq "uvs") { $_.age } else { 0 } } }, @{ e = "score"; Descending = $true }, far, age | Select-Object -First $Top | ForEach-Object { $_.line }
if ($hits.Count -gt $Top) { "($($hits.Count) cards matched)" }
