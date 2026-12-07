@echo off
rem Builds Setsmith and puts a runnable copy in the "Setsmith App" folder next to this repo (outside it),
rem with a "Setsmith" shortcut on the Desktop and in the Start menu.
rem Run it again after changing the code. Close Setsmith first, or the old copy can't be replaced.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\build-app.ps1"
if errorlevel 1 (
    echo.
    echo Build failed. See the errors above.
)
pause
