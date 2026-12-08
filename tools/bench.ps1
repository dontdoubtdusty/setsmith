<#
.SYNOPSIS
  Speed check for Setsmith: start-up and card export times, averaged over several runs, worst included.

.DESCRIPTION
  Runs build\setsmith.com (built by check.ps1) the way a user would, with no MSYS2 folders on PATH:
  - start-up: "--version", which loads the program and its DLLs but no templates.
  - each test set: "--export-images", which opens the set, loads its game and stylesheets and renders every card.
  For each it prints the average, the 90th percentile and the worst time, and the peak memory of the slowest run.
  The first run of each is a warm-up and is not counted, so the disk cache is the same for every run.
  Close other heavy programs first; numbers are only comparable on the same PC.

.EXAMPLE
  .\tools\bench.ps1
  .\tools\bench.ps1 -Runs 10
#>
param(
  [int]$Runs = 5
)

$ErrorActionPreference = "Stop"
$build = Join-Path $PSScriptRoot "..\build"
$com   = Join-Path $build "setsmith.com"
if (-not (Test-Path $com)) { throw "No build\setsmith.com: run tools\check.ps1 first." }
$env:PATH = "C:\Windows\system32;C:\Windows"
$out = Join-Path ([IO.Path]::GetTempPath()) "setsmith-bench"

# Runs the program once with the given arguments; returns seconds and peak memory in MB.
function Measure-Run([string[]]$argList) {
  if (Test-Path $out) { Remove-Item $out -Recurse -Force }
  New-Item -ItemType Directory $out | Out-Null
  $p = New-Object Diagnostics.Process
  $p.StartInfo.FileName = $com
  $p.StartInfo.Arguments = ($argList | ForEach-Object { '"' + $_ + '"' }) -join " "
  $p.StartInfo.WorkingDirectory = $build
  $p.StartInfo.UseShellExecute = $false
  $p.StartInfo.RedirectStandardOutput = $true
  $p.StartInfo.RedirectStandardError = $true
  $sw = [Diagnostics.Stopwatch]::StartNew()
  $p.Start() | Out-Null
  $peak = 0
  # setsmith.com starts setsmith.exe; follow the exe's memory while it runs.
  while (-not $p.HasExited) {
    Get-Process setsmith -ErrorAction SilentlyContinue | ForEach-Object { try { $peak = [Math]::Max($peak, $_.PeakWorkingSet64) } catch {} }
    Start-Sleep -Milliseconds 20
  }
  $sw.Stop()
  return [pscustomobject]@{ Seconds = $sw.Elapsed.TotalSeconds; MB = [Math]::Round($peak / 1MB) }
}

# Prints one line: average, 90th percentile, worst, and the slowest run's memory.
function Report([string]$name, [string[]]$argList) {
  Measure-Run $argList | Out-Null   # warm-up
  $r = 1..$Runs | ForEach-Object { Measure-Run $argList }
  $t = $r.Seconds | Sort-Object
  $p90 = $t[[Math]::Min($t.Count - 1, [Math]::Ceiling($t.Count * 0.9) - 1)]
  $worst = $r | Sort-Object Seconds | Select-Object -Last 1
  "{0,-18} avg {1,5:n2} s   p90 {2,5:n2} s   worst {3,5:n2} s   peak {4} MB" -f $name, ($t | Measure-Object -Average).Average, $p90, $worst.Seconds, $worst.MB
}

"Setsmith bench, $Runs runs each (first run not counted)"
Report "start-up" @("--version")
foreach ($test in "slim-test", "frames-test", "uvs-test") {
  $set = Join-Path $PSScriptRoot "$test.mse-set"
  Report "export $test" @("--export-images", $set, (Join-Path $out "{card.name}.png"))
}
Remove-Item $out -Recurse -Force -ErrorAction SilentlyContinue
