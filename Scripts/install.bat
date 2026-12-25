@echo off
setlocal
rem Copia el plugin compilado (o el que se indique) a la carpeta VST3.
rem Uso: install.bat ["carpeta destino"] ["ruta a DragonStringFastFire.vst3"]
cd /d "%~dp0.."

set "DEST=%~1"
if "%DEST%"=="" set "DEST=%CommonProgramFiles%\VST3"
set "SRC=%~2"
if "%SRC%"=="" set "SRC=%CD%\Build\DragonStringFastFire_artefacts\Release\VST3\DragonStringFastFire.vst3"

if not exist "%SRC%\Contents\x86_64-win\DragonStringFastFire.vst3" goto :missing

echo Origen : %SRC%
echo Destino: %DEST%\DragonStringFastFire.vst3
robocopy "%SRC%" "%DEST%\DragonStringFastFire.vst3" /E /NFL /NDL /NJH /NJS >nul
if errorlevel 8 goto :failed
if not exist "%DEST%\DragonStringFastFire.vst3\Contents\x86_64-win\DragonStringFastFire.vst3" goto :failed
echo INSTALADO. Abre FL Studio y busca plugins nuevos.
exit /b 0

:missing
echo ERROR: no existe el plugin compilado en "%SRC%". Ejecuta antes Scripts\build.bat
exit /b 1
:failed
echo ERROR: no se pudo copiar. Ejecuta como administrador y cierra FL Studio.
exit /b 1
