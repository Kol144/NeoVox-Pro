# Pruebas

Inicio de proyecto. Pendientes las pruebas de audio, VST3, estado y editor. Las conclusiones se basarán en resultados guardados por plataforma.

2026-12-13. El validador oficial 3.8.1 pasó su batería interna de 51 pruebas en Linux y en Windows x64 bajo Wine 10. Comparación de inferencia externa en Documentation/ModelComparison.csv y metodología en Documentation/Technology.md. Aún no es evidencia del plugin.

Hito de host. El componente x64 de desarrollo y la compilación Linux pasaron 47 de 47 pruebas del validador 3.8.1. Se corrigieron la conversión de texto de opciones y los rangos de frecuencia de la primera pasada. En ambas plataformas core_tests prueba 362880 órdenes, ida y vuelta de estado y rechazo de corrupción, 11 FFT, 192 combinaciones sin procesamiento y cuatro tonos de red. Esta versión solo contenía DeHum activo como algoritmo. Se repetirán las pruebas tras integrar el resto de la cadena.
