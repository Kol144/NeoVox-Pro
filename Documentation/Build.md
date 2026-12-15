# Construir y comprobar NeoVox Pro 0.9.2

El árbol de fuentes contiene el SDK reducido, las matrices, los dos juegos de coeficientes y los datos de pruebas con sus avisos. Descomprime en una carpeta nueva. Ejecuta las órdenes desde su raíz. Para compilar el VST3 bastan el compilador C++20, CMake 3.25 o posterior, los recursos de Windows y un generador compatible. CMake valida los hashes del SDK y de los modelos antes de compilar. El plugin usa solo las bibliotecas del sistema en ejecución.

## Windows x64 con Visual Studio 2022

Ruta prevista para un equipo nativo con herramientas C++ y Windows SDK. El binario entregado se construyó con la ruta cruzada de la sección siguiente. El flujo manual de GitHub Actions se mantiene en `.github/workflows/windows.yml`. No se ha ejecutado en un runner externo.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
cmake --build build --config Release --target NeoVoxSetup
$test = Start-Process -FilePath 'build/Installer/NeoVox-Pro-Setup-x64.exe' -ArgumentList '--self-test' -Wait -PassThru
if ($test.ExitCode -ne 0) { throw 'Setup self-test failed' }
& build/tools/Release/validator.exe 'build/NeoVox Pro.vst3'
```

El validador de Steinberg se genera en el mismo árbol. CTest invoca también `moduleinfotool` para leer la clase del binario, generar el descriptor VST3 y validarlo, y exporta los 16 presets. Es necesario seguir ese orden antes de construir el instalador. La autoprueba del instalador usa un directorio temporal independiente. Revisa la salida de cada comando antes de continuar.

Con una copia externa verificada de pluginval 1.0.4, en PowerShell y desde una sesión gráfica, ejecuta `& .\pluginval.exe --strictness-level 10 --validate (Resolve-Path 'build/NeoVox Pro.vst3').Path`. Comprueba el código de salida y la línea SUCCESS. El archivo de validación no forma parte del producto.

## Compilación cruzada reproducida en Debian 13

CMake 3.31.6, Ninja 1.11.1, MinGW-w64 con GCC 14.2 POSIX, binutils para x86_64-w64-mingw32 y Wine 10 x64. Configura Wine con una sesión gráfica y un prefijo de pruebas aislado. Usa las rutas completas a wine64 y pluginval en las variables indicadas.

```bash
export WINELOADER="$(command -v wine64)"
export WINE_D3D_CONFIG=renderer=gdi
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/Scripts/mingw-x64.cmake" \
  -DCMAKE_CROSSCOMPILING_EMULATOR="$WINELOADER"
cmake --build build-release -j2
ctest --test-dir build-release -V
cmake --build build-release --target NeoVoxSetup -j2
"$WINELOADER" build-release/Installer/NeoVox-Pro-Setup-x64.exe --self-test
bundle="$(winepath -w "$PWD/build-release/NeoVox Pro.vst3")"
"$WINELOADER" build-release/tools/validator.exe "$bundle"
"$WINELOADER" "$PLUGINVAL_EXE" --strictness-level 10 --validate "$bundle"
```

Si la distribución instala `wine64` fuera de PATH, especifica su ruta en `WINELOADER`. En esta máquina se usó una pantalla virtual Xvfb a 2500 × 1800 con profundidad de 24 bits. La opción de Wine usa GDI para evitar un problema de creación de superficie DXGI al abrir pluginval. Los casos con editor siguen habilitados.

El SDK oficial se extrae de `ThirdParty/vst3sdk-3.8.1.tar.gz` una vez por directorio de compilación. MinGW excluye la unidad opcional `dataexchange.cpp`, que requiere `std::aligned_alloc` y no participa en el transporte de audio de NeoVox Pro. Los enlaces son estáticos para las bibliotecas de ejecución C++ y MinGW. La versión de MSVC utiliza /MT y un recurso RCDATA para el modelo grande. GCC usa una sección de solo lectura y `.incbin`. El compilador no requiere modelos externos ni descargar bibliotecas.

## Pruebas independientes y sanitizadores en Linux

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
build/realtime_tests 3000
cmake -S . -B build-san -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DNEOVOX_VST3=OFF -DNEOVOX_SANITIZE=ON
cmake --build build-san -j2
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir build-san --output-on-failure
```

El objetivo Linux permite analizar el motor, la adaptación al host y el procesamiento sin editor. La interfaz se compila en Windows. Las pruebas sanitizadas se limitan al núcleo. LeakSanitizer necesita poder inspeccionar los procesos de prueba.

## Mediciones y distribución

Las herramientas de ingeniería usan Python 3.12 con NumPy 2.3.5, SciPy 1.17.0, SoundFile 0.13.1 y pystoi 0.4.1. En Windows, instala las ruedas fijadas en un entorno de desarrollo aislado con `python -m pip install --only-binary=:all: --require-hashes -r Tests/windows-py312.txt`. Los hashes de ese fichero son específicos de Windows x64. En los ensayos siguientes no actives la opción de Python que elimina las aserciones.

```bash
export OPENBLAS_NUM_THREADS=1
for t in denoise scenes repairs recordings stereo spatial bleed
do
    python3 "Tests/$t.py" build/neovox_render || exit 1
done
python3 Tests/evaluation.py --factory build-release/Factory --out Results/Audio --wav \
  --program "$WINELOADER" build-release/neovox_vst_render.exe \
  'build-release/NeoVox Pro.vst3/Contents/x86_64-win/NeoVox Pro.vst3'
python3 Scripts/package.py --build build-release --audio Results/Audio --out dist
python3 Scripts/audit_release.py dist
(cd dist && sha256sum --check SHA256SUMS.txt)
```

En Windows sustituye el programa de render por `build/Release/neovox_vst_render.exe`, usa `build` y `build/Factory` en lugar de las rutas a build-release y omite Wine. Consulta el workflow para ver las invocaciones exactas en PowerShell. El renderizador trabaja con muestras float32 little-endian intercaladas, opcionalmente con referencia al final de cada cuadro. Acepta bloque cero para tamaños variables, compensa la latencia y devuelve el número original de cuadros.

El empaquetado usa la lista de fuentes registradas en Git o `SOURCE_FILES.txt` al extraer el ZIP de código. Conserva saltos de línea y ficheros binarios. Los archivos ZIP usan orden y fecha internos fijos. Distintas herramientas o versiones de zlib pueden cambiar los hashes de archivo. El inventario `Build.json` identifica los ejecutables concretos. Los ensayos de una compilación diferente deben conservarse por separado.

Los manuales PDF se incluyen ya generados. Para regenerarlos a partir de los Markdown y las capturas, ejecuta `python3 Scripts/manual.py` en desarrollo con ReportLab 4.4.9 y Pillow. No se requiere para compilar ni para usar el plugin.

La [evaluación de respiraciones naturales](SpeechEvaluation.md) utiliza un corpus independiente y optativo. Solo la preparación con `--fetch` obtiene esos archivos de investigación. CTest cubre las escenas sintéticas sin descargas.

## Validación de una copia extraída

El directorio externo se llama `NeoVox Pro.vst3`. Valida esa carpeta con las herramientas del SDK y pluginval. Las pruebas internas de host usan el archivo PE dentro de la carpeta. En Windows invoca `build\Release\host_tests.exe "RUTA\NeoVox Pro.vst3\Contents\x86_64-win\NeoVox Pro.vst3"`. Para medir rendimiento consulta [PERFORMANCE.md](../PERFORMANCE.md). No ejecutes las pruebas de edición de biblioteca con la opción `--disposable-profile` sobre un perfil personal.
El ZIP de Windows incluye `Check-VST3.cmd` y cuatro ejecutables x64 en `Verification`. Con `Check-VST3.cmd --no-pause` se omite únicamente la pausa final del terminal. El script debe ejecutarse en una extracción completa y escribible. Comprueba el descriptor VST3, la integración del host, la referencia estéreo y el validador del SDK. El informe local puede contener rutas de la máquina. Los dos últimos programas oficiales del inventario de herramientas, moduleinfotool y validator, se construyen desde la instantánea MIT de Steinberg. Se incluyen sus avisos. pluginval se mantiene como dependencia externa de desarrollo.
