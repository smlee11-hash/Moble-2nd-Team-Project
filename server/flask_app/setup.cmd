@echo off
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" (
    echo Project Python environment is missing. See docs\SETUP.md.
    pause
    exit /b 1
)
".venv\Scripts\python.exe" -X utf8 scripts\setup_database.py
pause
