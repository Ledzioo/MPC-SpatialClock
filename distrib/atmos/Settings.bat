@echo off
cd /d "%~dp0"
powershell -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0SpatialClockSettings.ps1"
if errorlevel 1 pause
