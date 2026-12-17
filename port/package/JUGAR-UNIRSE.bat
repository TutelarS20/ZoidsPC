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

echo Introduce la IPv4 ZeroTier del anfitrion.
set /p "IP=IP del anfitrion: "
if not defined IP (
    echo No se ha indicado ninguna IP.
    pause
    exit /b 1
)
if defined MISSION echo Mission Mode cooperativo para dos jugadores. El anfitrion elige la historia.
echo.
echo Uniendose al anfitrion...
zoids_bl.exe --direct --game vs3 --windowed --join "%IP%" --disc "%DATOS%" --save .\save-lan %MISSION%
endlocal
