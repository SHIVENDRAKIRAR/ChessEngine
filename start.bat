@echo off
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0ui\serve.ps1" -OpenBrowser
if errorlevel 1 pause
