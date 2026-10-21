@echo off
chcp 65001 >nul
cd /d "%~dp0"
inspect_images.exe --retry-uploads
pause
