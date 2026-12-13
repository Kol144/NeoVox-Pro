# Pruebas

Inicio de proyecto. Pendientes las pruebas de audio, VST3, estado y editor. Las conclusiones se basarán en resultados guardados por plataforma.

2026-12-13. El validador oficial 3.8.1 pasó su batería interna de 51 pruebas en Linux y en Windows x64 bajo Wine 10. Comparación de inferencia externa en Documentation/ModelComparison.csv y metodología en Documentation/Technology.md. Aún no es evidencia del plugin.

Hito de host. El componente x64 de desarrollo y la compilación Linux pasaron 47 de 47 pruebas del validador 3.8.1. Se corrigieron la conversión de texto de opciones y los rangos de frecuencia de la primera pasada. En ambas plataformas core_tests prueba 362880 órdenes, ida y vuelta de estado y rechazo de corrupción, 11 FFT, 192 combinaciones sin procesamiento y cuatro tonos de red. Esta versión solo contenía DeHum activo como algoritmo. Se repetirán las pruebas tras integrar el resto de la cadena.

Hito neuronal. La salida de cinco GRU y los dos decodificadores se contrastó con ONNX Runtime en x64 Linux y Windows bajo Wine. Error máximo de máscara ≤1,4e-6, de coeficiente complejo ≤2,3e-7 y de SNR local ≤1,1e-5. El ensayo Tests/denoise.py emplea dos lecturas CC BY de ocho segundos, ruido de banda ancha a 0 dB de SNR, intensidad y mezcla al 100 %, preservación y suavizado en cero, bloques variables. SI-SDR obtenida en la primera lectura para Eco, Balanced, Ultra y Live de 5,47, 8,86, 8,84 y 4,94 dB. En la segunda, 5,34, 9,63, 9,71 y 5,32 dB. Las cuatro pruebas CTest pasan en Linux. Resultados de este hito guardados en Documentation/Denoise-initial.txt.

Hito 4. Tests/scenes.py y Documentation/Scenes-initial.txt. Seis convoluciones de dos voces con respuestas sintéticas de sala de 0,32 a 1,05 s redujeron la energía de las colas entre 4,48 y 8,73 dB. La mejora relativa de SI-SDR fue modesta, 0,6–1,1 dB, con valores absolutos aún negativos. El ensayo de aislamiento empleó voz sobre jazz y cuerdas, una señal sintética con formantes y vibrato, y mezclas estéreo deliberadamente favorables al centro. La mejora en habla mono fue de 4,4 a 7,1 dB de SI-SDR. No demuestra separación de hablantes ni separación general de canciones.
