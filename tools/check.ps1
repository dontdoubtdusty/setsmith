<#
.SYNOPSIS
  Build Setsmith, then check that nothing broke.

.DESCRIPTION
  1. Builds with MSYS2 (UCRT64) and Ninja.
  2. Renders the test sets and compares each image with its reference hashes:
     - tools/slim-test.mse-set: M15 cards; hashes of Setsmith's accepted output (matched MSE 2.5.6 + the full
       M15 pack until 2026-11-15, when enlarged images became smooth instead of blocky).
     - tools/frames-test.mse-set: saga, DFC, adventure, borderless, etched foil and station (with alias) Magic frames; Setsmith's own accepted output.
     - tools/uvs-test.mse-set: UniVersus cards; hashes of Setsmith's own accepted output
       (regenerate them on purpose when the UVS frame changes, and say so in the commit).
     - tools/hyphen-test.mse-set: a UniVersus name with a word too long for one line, split with a hyphen.
  3. Launches the GUI for a few seconds outside MSYS2 and fails if it prints any error.
  4. Runs tools/settings-test.ps1 (the settings file stays whole), next to the render test.
  Exits 0 only if all four pass. All runs use a copy of the settings, never the real ones.

  The reference hashes depend on the fonts installed on this PC, so they're only valid here.
#>
param(
  [string]$Msys = "D:\msys64",
  [int]$GuiSeconds = 6
)

$ErrorActionPreference = "Stop"
$repo  = Resolve-Path (Join-Path $PSScriptRoot "..")
$build = Join-Path $repo "build"
$fail  = $false

# 1. Build
"== build"
$env:MSYSTEM = "UCRT64"; $env:CHERE_INVOKING = "1"
Push-Location $repo
# Reconfigure first: sources are found with file(GLOB), which only rescans on configure,
# so added or deleted .cpp files are missed otherwise.
$buildLog = & "$Msys\usr\bin\bash.exe" -lc "cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release > /dev/null 2>&1 && cmake --build build -j 8 2>&1; echo EXIT=`$?"
Pop-Location
$buildLog | Where-Object { $_ -match 'error|FAILED|undefined reference' } | Select-Object -First 30
if (($buildLog | Select-Object -Last 1) -ne "EXIT=0") { "BUILD FAILED"; exit 1 }
"build ok"

# Run the next steps the way a user would: no MSYS2 folders on PATH.
$env:PATH = "C:\Windows\system32;C:\Windows"

# 4. Settings test, started here so it runs while the cards are drawn. It must end before the GUI check, which looks
# for a running Setsmith.
$settingsTest = Start-Job { param($script) & "$PSHOME\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File $script } -ArgumentList (Join-Path $PSScriptRoot "settings-test.ps1")

# 2. Render test
"== render test"
$out = Join-Path ([IO.Path]::GetTempPath()) ("mse-slim-check-" + [guid]::NewGuid().ToString("N").Substring(0,8))
New-Item -ItemType Directory $out | Out-Null
# Work with a copy of the settings, so the real ones are never touched.
$env:SETSMITH_USER_DIR = Join-Path $out "settings"
New-Item -ItemType Directory $env:SETSMITH_USER_DIR | Out-Null
$settings = Join-Path $env:APPDATA "Setsmith\setsmith.config"
if (Test-Path $settings) { Copy-Item $settings $env:SETSMITH_USER_DIR }
# Each test set has a <name>.reference.txt with the expected image hashes.
foreach ($test in "slim-test", "frames-test", "uvs-test", "hyphen-test") {
  Push-Location $build
  $msgs = & .\setsmith.com --export-images (Join-Path $PSScriptRoot "$test.mse-set") (Join-Path $out "$test - {card.name}.png") 2>&1
  Pop-Location
  if ($msgs) { "render printed messages ($test):"; $msgs | Select-Object -First 10; $fail = $true }
  foreach ($line in Get-Content (Join-Path $PSScriptRoot "$test.reference.txt")) {
    $hash, $name = $line -split '  ', 2
    $file = Join-Path $out "$test - $name"
    if (-not (Test-Path $file)) { "MISSING  $test - $name"; $fail = $true; continue }
    if ((Get-FileHash $file).Hash -eq $hash) { "same     $test - $name" } else { "CHANGED  $test - $name"; $fail = $true }
  }
}
"rendered images: $out"

"== settings test"
$null = Wait-Job $settingsTest -Timeout 120
$lines = @(Receive-Job $settingsTest); $lines; Remove-Job $settingsTest -Force
if (-not ($lines -match "^SETTINGS OK")) { "SETTINGS TEST FAILED"; $fail = $true }

# 3. GUI start, with a copy of the test set open so every tab of the set window gets built
"== gui start (test set open)"
$log = Join-Path $out "gui.txt"
$setCopy = Join-Path $out "gui-test.mse-set"
Copy-Item (Join-Path $PSScriptRoot "slim-test.mse-set") $setCopy
$p = Start-Process (Join-Path $build "setsmith.com") -ArgumentList "`"$setCopy`"" -WorkingDirectory $build `
  -RedirectStandardOutput $log -RedirectStandardError "$log.err" -PassThru -WindowStyle Hidden
Start-Sleep -Seconds $GuiSeconds
$gui = Get-Process setsmith -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq (Join-Path $build "setsmith.exe") }
if ($gui) { "gui running: '$($gui.MainWindowTitle)'"; $gui | Stop-Process -Force } else { "GUI NOT RUNNING"; $fail = $true }
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
$guiOut = @(Get-Content $log -ErrorAction SilentlyContinue) + @(Get-Content "$log.err" -ErrorAction SilentlyContinue) | Where-Object { $_ }
if ($guiOut) { "gui printed:"; $guiOut | Select-Object -First 15; $fail = $true } else { "gui: no errors" }

if ($fail) { "== CHECK FAILED"; exit 1 } else { "== ALL CHECKS PASSED"; exit 0 }
