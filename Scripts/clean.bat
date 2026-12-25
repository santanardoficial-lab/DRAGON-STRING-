@echo off
cd /d "%~dp0.."
if exist "Build\CMakeCache.txt" del /q "Build\CMakeCache.txt"
if exist "Build" rmdir /s /q "Build"
mkdir "Build"
echo Carpeta Build vaciada.
