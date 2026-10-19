@echo off
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" (
    echo Project Python environment is missing. See docs\SETUP.md.
    pause
    exit /b 1
)
if not exist ".env" (
    echo Run setup.cmd first to configure the database.
    pause
    exit /b 1
)
".venv\Scripts\python.exe" -X utf8 scripts\prepare_dashboard.py
if errorlevel 1 (
    echo Database preparation failed. Check MySQL and .env settings.
    pause
    exit /b 1
)
".venv\Scripts\python.exe" -X utf8 run.py
pause
