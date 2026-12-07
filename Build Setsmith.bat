@echo off
rem Builds Setsmith and puts a runnable copy in the "Setsmith App" folder next to this repo (outside it),
rem with a "Setsmith" shortcut on the Desktop and in the Start menu.
rem Run it again after changing the code. Close Setsmith first, or the old copy can't be replaced.
rem The output folder is set here, not only in the script, so Dusty's Imaginarium can read it from this file.

set "HERE=%~dp0"
for %%I in ("%HERE%..") do set "APP=%%~fI\Setsmith App"

powershell -NoProfile -ExecutionPolicy Bypass -File "%HERE%tools\build-app.ps1" -App "%APP%"
if errorlevel 1 (
    echo.
    echo Build failed. See the errors above.
)
pause
