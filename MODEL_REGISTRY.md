# Registro de modelos y pesos

## Selección

* [DeepFilterNet 3](https://github.com/Rikorose/DeepFilterNet/tree/7b14b895fe7fc42cab72b4a4c1e49c982bd6404b), Hendrik Schröter et al. Archivo models/DeepFilterNet3_onnx.tar.gz SHA-256 `c94d91f70911001c946e0fabb4aa9adc37045f45a03b56008cb0c8244cb63616`. La sección License del README atribuye expresamente licencia dual MIT o Apache-2.0 al código **y los pesos** del repositorio. Se elige MIT y se conserva la nota original. 48 kHz, FFT 960, salto 480, dos saltos de anticipación. Las etapas ERB y DF tienen aproximadamente 2,1 millones de parámetros de precisión simple. El paquete ONNX original contiene 3 grafos y configuración. No se redistribuyen grabaciones de entrenamiento. El proyecto describe datos de voz, ruido y respuestas de sala, sin inventario por ejemplo para este checkpoint. La autorización expresa para los pesos no constituye certificación individual de esos corpus.
* Las mediciones iniciales están en Documentation/ModelComparison.csv. No se usará la máscara ERB aislada como sustituto del modelo completo. La identificación de voz individual queda fuera del alcance de este modelo.

## Evaluados, excluidos de la distribución

| Proyecto | Código, pesos y datos | CPU, memoria, latencia y aptitud |
|---|---|---|
| [RNNoise 0.1](https://github.com/xiph/rnnoise/tree/cdf196b1e9de2f8ff1003328ebf9a4316477429d) | BSD-3-Clause. src/rnn_data.c incluido en el árbol, SHA-256 `f0cdb52b30501aab489f90fedbc7a023c719d91b337db2da7f26fc3036556b95`. Sin declaración específica de pesos y datos de esa revisión. La versión posterior 70f1d25 descarga otros pesos al construir. | 48 kHz, tramas de 480 muestras, streaming. La API entrega un salto previo. Buen coste en la comparativa, menos mejora de habla. RAM de proceso sin aislar. |
| [GTCRN](https://github.com/Xiaobin-Rong/gtcrn/tree/502ebfab64da7c4a9af78dcb9c6ceef1ebb01c73) | MIT para el árbol, checkpoints DNS3 y VCTK-DEMAND. Se probó stream/onnx_models/gtcrn_simple.onnx SHA-256 `b4718df6228e7bdf1a8a435cf98f838636eb2fd331acabf86ba87c5192ebcb87`. Falta aclaración específica de pesos y cadena de derechos de corpus. | Streaming 16 kHz, 512/256, 48,2 k parámetros, 33 MMAC/s según autores. Limita la banda de música. RTF medido en CSV. RAM y retardo integral sin medir. |
| [DPDFNet](https://github.com/ceva-ip/DPDFNet/tree/9bd9844a227bb6aa57e55588d8d0e961fcff1c46) | Repositorio Apache-2.0, catálogo de pesos descargables independientes. Falta confirmar alcance específico de licencias de cada peso y corpus. | Opciones 8/16/48 kHz con streaming y API ONNX. 48 kHz con bloques de 10 ms. Sin mediciones locales de calidad, RAM, CPU ni latencia total. |
| [Demucs](https://github.com/facebookresearch/demucs/tree/e976d93ecc3865e5757426930257e200846a520a) | Código MIT. Pesos externos de separación, MUSDB y corpus adicional según variante. Sin autorización verificada para cada distribución. | 44,1 kHz estéreo por segmentos, 1,5 veces la duración en CPU según README, sin medición local. Orientado a música, latencia y memoria incompatibles con el objetivo LIVE sin rediseño. |
| DeReverb | nara_wpe como referencia algorítmica sin pesos. No se ha acreditado un checkpoint neuronal de sala con ventaja medida sobre la predicción. | Se elige estimación espectral causal de colas, que no requiere remuestrear la señal. |

No hay afirmaciones de rendimiento en i5-10400 ni de escucha humana. Ningún archivo de terceros se ejecuta como código al importar modelos.
