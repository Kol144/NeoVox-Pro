# Selección técnica de NeoVox Pro

Investigación local el 13 de diciembre de 2026. Las referencias enlazan a los proyectos oficiales. Se conservan revisiones concretas para no confundir una versión futura con lo evaluado. La autorización de publicación del código en GitHub no establece una licencia pública para el código propio.

## API y entorno

| Alternativa | Fuente y licencia consultada | Decisión |
|---|---|---|
| Steinberg VST SDK 3.8.1 | [SDK](https://github.com/steinbergmedia/vst3sdk/tree/3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96), MIT | C++20 directo. Procesador y controlador comparten proceso y canal de análisis por medio de SingleComponentEffect. El flag de distribución entre procesos de VST3 permanece desactivado. El host puede automatizar y guardar el componente. |
| JUCE | [JUCE](https://github.com/juce-framework/JUCE/tree/70ab2dbca5af5768dea1c1c2de71cff9f74e7c85), AGPLv3 o términos comerciales | Puede requerir licencia comercial según distribución. No se incorpora. |
| iPlug2 | [iPlug2](https://github.com/iPlug2/iPlug2/tree/dd735688cfc1b839582db32f128de287b5d81815), tipo zlib, dependencias con condiciones propias | Viable. Vista Win32 con rasterizado propio, texto GDI y API directa reducen los componentes que hay que auditar para un único formato. |
| ONNX Runtime | [Microsoft](https://github.com/microsoft/onnxruntime/tree/b416cef17b4ee8f43ecc933c69fbd001a74a6ac1), MIT | ORT CPU 1.23.2 para contrastar modelos en desarrollo. Una ejecución directa de grafos de secuencia no garantiza estados persistentes ni ausencia de asignaciones. |
| RTNeural | [RTNeural](https://github.com/jatinchowdhury18/RTNeural/tree/c74c295cf3701df121fe940e6d5071248fe2bb92), BSD-3-Clause | Apto para capas estáticas. Los agrupamientos, filtros complejos y convoluciones especiales de DFN3 motivan núcleos propios. |
| libDF | [Rust](https://github.com/Rikorose/DeepFilterNet/tree/7b14b895fe7fc42cab72b4a4c1e49c982bd6404b/libDF), MIT o Apache-2.0 | Referencia para la normalización. La vía tract genera tensores y copias por trama. Se evita un segundo toolchain y FFI. |
| WPE | [Referencia de Paderborn](https://github.com/fgnt/nara_wpe/tree/5fbfc3639274e5a70dffcf08e20615a38c372ebb), MIT | Predicción espectral retardada en línea en C++ propio. Evitar inversión matricial en cada bloque. |

CMake y Ninja compilan la base con GCC y MinGW sin bajar dependencias. También se configuró la ruta de compilación con MSVC, pendiente de ejecutar en Windows. Se eligió C++20 por span, bit_cast y acceso directo a la ABI VST3. Los modelos no exigen GPU ni Python en el DAW.

## Comparativa reproducible de ruido

Véanse [ModelComparison.csv](ModelComparison.csv), [registro](../MODEL_REGISTRY.md) y `Benchmarks/compare_models.py` del ZIP de fuentes. Ocho segundos por caso, mono a 48 kHz, ruido gaussiano filtrado con polo 0,82, misma semilla 907 y potencia de ruido igual a la señal. SI-SDR en dB y STOI para las dos lecturas de LibriSpeech. La tercera fuente es una canción mezclada con instrumentos. Su referencia es la mezcla completa, por lo que eliminar el acompañamiento cuenta como error y STOI no mide su calidad musical. La comparación de tiempo incluye el preprocesado Python pero excluye la carga. No es un benchmark de callback.

| Candidato | SI-SDR lectura 1 / 2 | STOI 1 / 2 | SI-SDR canción |
|---|---:|---:|---:|
| Entrada | −0,04 / 0,09 | 0,684 / 0,749 | −0,02 |
| RNNoise 0.1 | 5,64 / 6,80 | 0,756 / 0,830 | −0,22 |
| GTCRN | 7,35 / 7,95 | 0,772 / 0,838 | −1,58 |
| DFN3 solo máscara ERB | −0,40 / 0,01 | 0,677 / 0,729 | 0,01 |
| DFN3 completo | 8,83 / 9,71 | 0,836 / 0,878 | −1,65 |

Se selecciona el DFN3 completo para la voz hablada. Los coeficientes complejos de los primeros 96 bins son esenciales. En la canción los modelos degradaron la métrica de referencia, de modo que conviene moderar la mezcla y evitar extrapolar resultados de habla al canto. Esta prueba no determina un ganador universal. Hace falta verificar la implementación incremental, preservar el canal lateral y escuchar el resultado en contexto.

## Herramientas de referencia

Para la comparativa externa preparar un directorio con las copias indicadas en MODEL_REGISTRY.md. Descomprimir DeepFilterNet3_onnx.tar.gz en dmodel, mantener gt/stream/onnx_models/gtcrn_simple.onnx y compilar RNNoise 0.1 en el subdirectorio rn con el comando siguiente desde el directorio de trabajo de la comparativa.

```bash
cc -O3 -fPIC -shared -I rn/include rn/src/{denoise,kiss_fft,pitch,celt_lpc,rnn,rnn_data}.c -o rn.so -lm
OPENBLAS_NUM_THREADS=1 python3 /ruta/a/NeoVox/Benchmarks/compare_models.py .
```

La comparación utiliza NumPy 2.3.5, SciPy 1.17.0, soundfile 0.13.1, pystoi 0.4.1 y onnxruntime 1.23.2. Estos componentes son opcionales para desarrollo. Las licencias de los modelos externos no seleccionados no se trasladan al programa distribuido.
