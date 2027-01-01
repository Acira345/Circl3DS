@echo off
title Circl3DS Online Relay Server
cd /d "%~dp0"
echo Iniciando Circl3DS Master ^& Relay Server...
where py >nul 2>&1
if %errorlevel%==0 (
    py -3 server.py %*
) else (
    python server.py %*
)
if errorlevel 1 (
    echo.
    echo Ocurrio un error al ejecutar Python. Asegurate de tener Python 3 instalado en PATH.
    pause
)
pause
