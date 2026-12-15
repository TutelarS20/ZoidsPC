@echo off
setlocal
rem Edit this path if your extracted VS III data is elsewhere.
set "DATOS=%~dp0data-vs3"
set "MISSION="
if /I "%~1"=="coop" set "MISSION=--coop-mission 21"

if not exist "%DATOS%\." (
    echo No se encuentra la carpeta de datos:
    echo %DATOS%
    echo Ejecuta primero zoids_launcher.exe para extraer los datos
    echo de tu propio disco de VS III.
    pause
    exit /b 1
)

cd /d "%~dp0"
if not exist "zoids_bl.exe" (
    echo No se encuentra zoids_bl.exe en esta carpeta.
    pause
    exit /b 1
)

echo.
echo IPs para ZeroTier y otras redes privadas:
ipconfig /all | findstr /I /R /C:"ZeroTier" /C:"10\." /C:"172\." /C:"192\.168\."
echo.
echo Pasa a tu amigo la IPv4 del adaptador ZeroTier (si aparece).
echo El amigo debe usar esa IP para unirse.
if defined MISSION echo AVISO: coop M021 es experimental.
echo.
echo Iniciando duelo 1v1 como anfitrion...
zoids_bl.exe --game vs3 --windowed --host --disc "%DATOS%" --save .\save-lan %MISSION%
endlocal
