<#
.SYNOPSIS
  Builds Setsmith and copies a runnable copy to "Setsmith App" next to this repo, with Start menu and Desktop shortcuts.

.DESCRIPTION
  1. Rebuilds the slim template data (make-slim-data.ps1), so template changes are included.
  2. Builds the Release exe with MSYS2 (UCRT64) and Ninja.
  3. Copies the exe, its DLLs, resource\ and data\ to ..\Setsmith App. The folder is not named "Setsmith",
     because that is this repo's folder (Windows ignores case).
  4. Puts a "Setsmith" shortcut on the Desktop and in the Start menu, with the exe's own icon.
  Settings live in %APPDATA%\Setsmith, so a new copy never touches them.
#>
param(
  [string]$Msys = "D:\msys64",
  # Build Setsmith.bat passes this, so the folder is written in the bat too (Dusty's Imaginarium reads it there).
  [string]$App
)

$ErrorActionPreference = "Stop"
$repo  = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$build = Join-Path $repo "build"
if (-not $App) { $App = Join-Path (Split-Path $repo -Parent) "Setsmith App" }

# 1. Template data
"== template data"
& (Join-Path $PSScriptRoot "make-slim-data.ps1") | Select-Object -Last 1

# 2. Build
"== build"
$env:MSYSTEM = "UCRT64"; $env:CHERE_INVOKING = "1"
Push-Location $repo
$log = & "$Msys\usr\bin\bash.exe" -lc "cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release > /dev/null 2>&1 && cmake --build build -j 8 2>&1; echo EXIT=`$?"
Pop-Location
if (($log | Select-Object -Last 1) -ne "EXIT=0") {
  $log | Where-Object { $_ -match 'error|FAILED|undefined reference' } | Select-Object -First 30
  throw "Build failed."
}
"build ok"

# 3. Copy to the app folder. Fails if Setsmith is running, because Windows locks the exe.
"== copy to $app"
New-Item -ItemType Directory -Force $app | Out-Null
Get-ChildItem $build -File | Where-Object { $_.Extension -eq ".dll" -or $_.Name -in "setsmith.exe", "setsmith.com" } |
  Copy-Item -Destination $app -Force
foreach ($dir in "resource", "data") {
  robocopy (Join-Path $build $dir) (Join-Path $app $dir) /MIR /NFL /NDL /NJH /NJS /NP | Out-Null
  if ($LASTEXITCODE -ge 8) { throw "Copying $dir failed (robocopy code $LASTEXITCODE)." }
}
$global:LASTEXITCODE = 0

# 4. Shortcuts
$exe = Join-Path $app "setsmith.exe"
$shell = New-Object -ComObject WScript.Shell
foreach ($folder in [Environment]::GetFolderPath("Desktop"), [Environment]::GetFolderPath("Programs")) {
  $link = $shell.CreateShortcut((Join-Path $folder "Setsmith.lnk"))
  $link.TargetPath = $exe; $link.WorkingDirectory = $app; $link.IconLocation = "$exe,0"; $link.Save()
}
"Done. Start Setsmith from the Desktop or the Start menu."
