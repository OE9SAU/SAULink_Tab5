@echo off
cls
title SAULink Tab5 - Firmware Flash

cd /d "%~dp0"

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0SAULink-Flash.ps1"

pause