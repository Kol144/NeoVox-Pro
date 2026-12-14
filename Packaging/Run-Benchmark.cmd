@echo off
setlocal
title NeoVox Pro - Offline DSP benchmark
set "OUT=%USERPROFILE%\NeoVox-Pro-Benchmark-%RANDOM%-%RANDOM%.csv"
if exist "%OUT%" goto fail
echo Close other applications before measuring. No data will be sent.
echo Cierra las demas aplicaciones antes de medir. Los datos se quedan en tu PC.
echo.
echo Running 56 tests / Ejecutando 56 pruebas...
"%~dp0neovox_benchmark.exe" --seconds 10 > "%OUT%"
if errorlevel 1 goto fail
echo.
echo Results / Resultados
echo "%OUT%"
echo.
echo Open as comma-separated values with a decimal point.
echo Importa el CSV con separador de coma y punto decimal.
pause
exit /b 0
:fail
echo Benchmark failed. Check free disk space and permissions.
echo No se pudo medir. Revisa los permisos y el espacio en disco.
pause
exit /b 1
