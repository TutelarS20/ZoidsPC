@echo off
setlocal
rem Edit this path if your extracted VS III data is elsewhere.
set "DATOS=%~dp0data-vs3"
if not exist "%DATOS%\." if exist "%~dp0..\..\data-vs3\." set "DATOS=%~dp0..\..\data-vs3"
set "MISSION="
if /I "%~1"=="coop" set "MISSION=--coop-story"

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
if defined MISSION echo Mission Mode cooperativo para dos jugadores. El anfitrion elige la historia.
echo.
if not defined MISSION echo Iniciando duelo 1v1 como anfitrion...
if defined MISSION echo Al conectar, entra en MISSION MODE y elige Nueva partida o Cargar.
zoids_bl.exe --direct --game vs3 --windowed --host --disc "%DATOS%" --save .\save-lan %MISSION%
endlocal
