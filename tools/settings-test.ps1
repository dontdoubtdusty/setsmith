<#
.SYNOPSIS
  Tests that Setsmith's settings file stays whole, also when several Setsmiths close at the same moment.

.DESCRIPTION
  Works in a temp folder (SETSMITH_USER_DIR), never on the real settings. Takes a few seconds.
  1. One run keeps every auto-replace entry of a made-up settings file.
  2. Many runs at once, while the file is read all the time: it must be whole at every look and at the end.
  3. The file is held open by another program: a short hold is waited out, a long one leaves the old file alone.
  4. The file cannot be read at start: its contents must not be replaced by default settings.
  5. Command-line runs (version, picture export) leave the file alone.
  Command-line runs do not save settings, so tests 1 to 4 turn saving on with SETSMITH_TEST_SAVE.
  -Exe tests another build. Ends with "SETTINGS OK" or "SETTINGS FAILED".
#>
param(
  [string]$Exe = (Join-Path $PSScriptRoot "..\build\setsmith.com"),
  [int]$AtOnce = 8,
  [int]$Rounds = 15
)

$ErrorActionPreference = "Stop"
$Exe = (Resolve-Path $Exe).Path
$gui = Join-Path (Split-Path $Exe) "setsmith.exe"
$dir = Join-Path ([IO.Path]::GetTempPath()) ("setsmith-settings-test-" + [guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory $dir | Out-Null
$file = Join-Path $dir "setsmith.config"
$oldDir = $env:SETSMITH_USER_DIR; $oldPath = $env:PATH
$env:SETSMITH_USER_DIR = $dir
$env:SETSMITH_TEST_SAVE = "1"
$env:PATH = "C:\Windows\system32;C:\Windows"
$script:failed = 0
$script:tests = 0

function Test-That([string]$what, [bool]$ok, $extra) {
  $script:tests++
  if ($ok) { "ok      $what" } else { $script:failed++; "FAILED  $what ($extra)" }
}
# Starts Setsmith for a run that only loads the settings and saves them again at exit.
# The output goes to a pipe: without one, Setsmith shows its version in a window and waits for a click.
function Start-Run {
  $i = New-Object Diagnostics.ProcessStartInfo $gui, "--version"
  $i.WorkingDirectory = Split-Path $gui; $i.UseShellExecute = $false; $i.CreateNoWindow = $true
  $i.RedirectStandardOutput = $true; $i.RedirectStandardError = $true
  return [Diagnostics.Process]::Start($i)
}
function Wait-Run($p) { if (-not $p.WaitForExit(15000)) { $p.Kill(); Test-That "Setsmith closes by itself" $false "stopped after 15 seconds" } }
# Reads the file without getting in the way of a program that writes or replaces it.
function Read-Shared {
  try { $s = New-Object IO.FileStream $file, "Open", "Read", "ReadWrite, Delete" } catch { return $null }
  try { return (New-Object IO.StreamReader $s).ReadToEnd() } finally { $s.Dispose() }
}
function Get-Left { return @(Get-ChildItem $dir -File | Where-Object { $_.Name -ne "setsmith.config" }).Count }

try {
  # A made-up settings file about as large as a real one.
  $text = New-Object Text.StringBuilder
  [void]$text.Append("mse_version: 2.5.6`nlocale: en`ngame_settings:`n`tmagic:`n`t`tuse_auto_replace: true`n")
  foreach ($i in 1..800) { [void]$text.Append("`t`tauto_replace:`n`t`t`tenabled: true`n`t`t`twhole_word: true`n`t`t`tmatch: word$i`n`t`t`treplace: other$i`n") }
  [IO.File]::WriteAllText($file, $text.ToString(), (New-Object Text.UTF8Encoding $true))

  # 1. One run
  Wait-Run (Start-Run)
  $whole = Read-Shared
  $count = ([regex]::Matches($whole, "match: word")).Count
  Test-That "one run keeps all entries" ($count -eq 800) "$count of 800"

  # 2. Many at once
  $looks = 0; $short = 0; $least = $whole.Length
  foreach ($round in 1..$Rounds) {
    $runs = @(foreach ($i in 1..$AtOnce) { Start-Run })
    $until = (Get-Date).AddSeconds(15)
    while (@($runs | Where-Object { -not $_.HasExited }).Count) {
      if ((Get-Date) -gt $until) { $runs | Where-Object { -not $_.HasExited } | ForEach-Object { $_.Kill() }; throw "Setsmith did not close within 15 seconds" }
      $now = Read-Shared
      if ($null -ne $now) { $looks++; if ($now -ne $whole) { $short++; $least = [Math]::Min($least, $now.Length) } }
    }
  }
  Test-That "the file is whole at every look" ($short -eq 0 -and $looks -gt 0) "$short of $looks looks saw a changed file, the shortest $least of $($whole.Length) characters"
  $end = Read-Shared
  Test-That "the file is whole after $($Rounds * $AtOnce) runs" ($end -eq $whole) "$($end.Length) of $($whole.Length) characters"
  Test-That "no temporary files are left" ((Get-Left) -eq 0) "$(Get-Left) left"

  # 3. Held open by another program that lets others read and write, but not replace it
  [IO.File]::WriteAllText($file, $whole, (New-Object Text.UTF8Encoding $true))
  # An extra default line at the end is dropped by a save, so a save can be told from no save.
  [IO.File]::AppendAllText($file, "locale: en`n")
  $marked = Read-Shared
  $hold = New-Object IO.FileStream $file, "Open", "Read", "ReadWrite"
  $p = Start-Run; Start-Sleep -Milliseconds 700; $hold.Dispose(); Wait-Run $p
  Test-That "a short hold is waited out and the settings are saved" ((Read-Shared) -eq $whole) "not saved, or cut short"
  [IO.File]::WriteAllText($file, $marked, (New-Object Text.UTF8Encoding $true))
  $hold = New-Object IO.FileStream $file, "Open", "Read", "Read"
  $p = Start-Run; Wait-Run $p; $hold.Dispose()
  Test-That "a long hold leaves the old file alone" ((Read-Shared) -eq $marked) "the file changed"
  Test-That "a failed save leaves no temporary file" ((Get-Left) -eq 0) "$(Get-Left) left"

  # 4. Locked while Setsmith starts, free again before it saves (the read gives up after about a second)
  $hold = New-Object IO.FileStream $file, "Open", "Read", "None"
  $p = Start-Run; Wait-Run $p; $hold.Dispose()
  Test-That "an unreadable file is not replaced by defaults" ((Read-Shared) -eq $marked) "the file changed"

  # 5. Command-line runs as they really are, without the switch
  $env:SETSMITH_TEST_SAVE = $null
  Wait-Run (Start-Run)
  Test-That "--version leaves the settings file alone" ((Read-Shared) -eq $marked) "the file changed"
  [IO.File]::WriteAllText($file, $marked, (New-Object Text.UTF8Encoding $true))
  $pictures = Join-Path $dir "pictures"
  Push-Location (Split-Path $Exe)
  try { $said = & $Exe --export-images (Join-Path $PSScriptRoot "hyphen-test.mse-set") (Join-Path $pictures "x.png") 2>&1 } finally { Pop-Location }
  Test-That "a picture export works and leaves the settings file alone" ((Read-Shared) -eq $marked -and (Test-Path (Join-Path $pictures "x.png"))) "the file changed, or no picture: $said"
} finally {
  $env:SETSMITH_TEST_SAVE = $null
  $env:SETSMITH_USER_DIR = $oldDir; $env:PATH = $oldPath
}
if ($script:failed) { "the files: $dir"; "SETTINGS FAILED ($script:failed of $script:tests tests)"; exit 1 }
Remove-Item $dir -Recurse -Force
"SETTINGS OK ($script:tests tests)"; exit 0
