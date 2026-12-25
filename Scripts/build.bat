@echo off
setlocal
rem Compila DragonStringFastFire.vst3 (Release, x64).
rem Opcional: set JUCE_DIR=C:\ruta\a\JUCE  para no descargarlo.
cd /d "%~dp0.."

set "CMAKE_EXE=cmake"
where cmake >nul 2>nul
if not errorlevel 1 goto :have_cmake

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :no_cmake
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -prerelease -property installationPath`) do set "VSDIR=%%i"
set "CMAKE_EXE=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not exist "%CMAKE_EXE%" goto :no_cmake

:have_cmake
if not "%JUCE_DIR%"=="" goto :configure
where git >nul 2>nul
if errorlevel 1 goto :no_git

:configure
set JUCE_ARG=
if not "%JUCE_DIR%"=="" set JUCE_ARG=-DJUCE_DIR="%JUCE_DIR%"
"%CMAKE_EXE%" -S . -B Build -G "Visual Studio 18 2026" -A x64 %JUCE_ARG%
if errorlevel 1 goto :failed
"%CMAKE_EXE%" --build Build --config Release --target DragonStringFastFire_VST3 --parallel
if errorlevel 1 goto :failed

set "OUT=Build\DragonStringFastFire_artefacts\Release\VST3\DragonStringFastFire.vst3"
if not exist "%OUT%" goto :failed
echo.
echo COMPILACION CORRECTA: %CD%\%OUT%
echo Siguiente paso: Scripts\install.bat (como administrador)
exit /b 0

:no_cmake
echo ERROR: no se encontro CMake. Instala la carga "Desarrollo para el escritorio con C++"
echo de Visual Studio 2026, o CMake 4.2 o superior.
exit /b 1
:no_git
echo ERROR: se necesita Git para descargar JUCE. Instalalo o define JUCE_DIR.
exit /b 1
:failed
echo.
echo ERROR: la compilacion fallo. Revisa los mensajes de arriba.
exit /b 1
