@echo off
title PSN Mock Server
cd /d "%~dp0"

echo.
echo ==========================================
echo  PSN Mock Server Launcher
echo ==========================================
echo.

:: Check if Python is available
python --version >nul 2>&1
if %errorlevel% neq 0 (
    echo Error: Python is not installed or not in PATH.
    pause
    exit /b 1
)

:: Optional: serve HTTPS too. The server generates its own certificate with
:: the cryptography module or openssl when one of them is available.
python -c "import cryptography" >nul 2>&1
if %errorlevel% neq 0 (
    echo Note: Python 'cryptography' module not found - HTTPS will be disabled
    echo       unless openssl is on PATH. Install it with: pip install cryptography
    echo.
)

echo Starting PSN Mock Server...
echo.

:: Start the server
python server.py

echo.
echo Server stopped.
pause
