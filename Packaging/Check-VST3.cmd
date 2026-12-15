@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "quiet=0"
if /I "%~1"=="--no-pause" set "quiet=1"
pushd "%~dp0" || goto nofolder
set "report=NeoVox-Pro-Check-%RANDOM%-%RANDOM%.txt"
set "folder=%CD%\NeoVox Pro.vst3"
set "module=NeoVox Pro.vst3\Contents\x86_64-win\NeoVox Pro.vst3"
if exist "%report%" goto writeerror
> "%report%" echo NeoVox Pro - Offline VST3 checks / Pruebas VST3 locales
if not exist "%report%" goto writeerror
ver >> "%report%"
echo Only the unpacked copy is tested. No audio device or DAW is needed.
echo Se prueba solo la copia extraida. No necesitas el DAW ni un dispositivo de audio.
echo.
set "step=Files / Archivos"
if not exist "%module%" goto failed
if not exist "NeoVox Pro.vst3\Contents\Resources\moduleinfo.json" goto failed
if not exist "Verification\moduleinfotool.exe" goto failed
if not exist "Verification\host_tests.exe" goto failed
if not exist "Verification\reference_tests.exe" goto failed
if not exist "Verification\validator.exe" goto failed
set "step=1/4  VST3 metadata / Descriptor VST3"
echo %step%
echo %step% >> "%report%"
".\Verification\moduleinfotool.exe" -validate -path "%folder%" >> "%report%" 2>&1
if not "%ERRORLEVEL%"=="0" goto failed
set "step=2/4  Audio, automation and state / Audio, automatizacion y estado"
echo %step%
echo %step% >> "%report%"
".\Verification\host_tests.exe" "%module%" >> "%report%" 2>&1
if not "%ERRORLEVEL%"=="0" goto failed
set "step=3/4  Auxiliary inputs / Entradas auxiliares"
echo %step%
echo %step% >> "%report%"
".\Verification\reference_tests.exe" "%module%" >> "%report%" 2>&1
if not "%ERRORLEVEL%"=="0" goto failed
set "step=4/4  Steinberg VST3 validator / Validador VST3 de Steinberg"
echo %step%
echo %step% >> "%report%"
".\Verification\validator.exe" "%folder%" >> "%report%" 2>&1
if not "%ERRORLEVEL%"=="0" goto failed
echo.
echo PASS - 4/4 checks completed. / 4/4 pruebas completadas.
echo PASS 4/4 >> "%report%"
set "status=0"
goto finish
:failed
echo.
echo FAIL - %step%
echo FAIL - %step% >> "%report%"
set "status=1"
:finish
echo Report / Informe
echo "%CD%\%report%"
echo The report stays local. Review paths before sharing it.
echo El informe se queda en tu PC. Revisa las rutas antes de compartirlo.
popd
if "%quiet%"=="0" pause
exit /b %status%
:writeerror
popd
:nofolder
echo Extract the complete ZIP into a writable folder and try again.
echo Extrae el ZIP completo en una carpeta con permiso de escritura e intentalo de nuevo.
if "%quiet%"=="0" pause
exit /b 2
