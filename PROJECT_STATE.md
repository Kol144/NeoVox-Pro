# NeoVox Pro · estado de continuidad

Fase 2. Se terminó la comparativa técnica, el SDK fijado compila y los validadores pasan su autoprueba en Linux y bajo Wine. Siguiente paso, componente VST3 y motor. Estado individual en TASKS.md. Sin plugin estable todavía. No hay acceso a Windows nativo, FL Studio ni el i5-10400. La comparación de modelos externos se encuentra en Documentation/ModelComparison.csv.

En esta sesión cargar `. /workspace/scratch/env.sh`. Ejecutar `cmake -S . -B build -G Ninja`, `cmake --build build -j2` o `cmake -S . -B build-win -G Ninja -DCMAKE_TOOLCHAIN_FILE=Scripts/mingw-x64.cmake` y `cmake --build build-win -j2`. Ver `git log -3 --oneline` y TEST_RESULTS.md.

Hito 2 completado. El plugin Windows x64 y Linux de desarrollo compila con DeHum y supera el validador. Siguiente paso, integrar la red completa y contrastarla con sus grafos. Ejecutar ctest --test-dir build --output-on-failure. El commit de SDK es ef2219a. No distribuir esta etapa.

Hito 3 completado. Referencia anterior de host b9e2c93. Última compilación Linux y Windows cruzada con matrices integradas. Próxima tarea, DeReverb y aislamiento con pruebas independientes. En la sesión ejecutar OPENBLAS_NUM_THREADS=1 python3 Tests/denoise.py build/neovox_render.

Hito 4. DeReverb y aislamiento integrados y probados sobre referencias separadas. Siguiente paso, reparaciones temporales, viento, respiración y filtraciones y pruebas de regresión. Última base neuronal 3d26a1c. Ejecutar python3 Tests/scenes.py build/neovox_render.

Hito 5 completado. Nueve algoritmos conectados. Última base de aislamiento 85ad1b2. Revisar Tests/repairs.py y TEST_RESULTS.md. Fase 6, pruebas de reconstrucción, mezcla, bandas, orden y tiempo real.

Hito 6. Último commit de los nueve algoritmos 837c636. Pruebas de mezcla, solos y orden superadas. Próxima tarea, análisis automático y espectrograma desacoplados del audio.

Hitos 7–8. Núcleo de análisis y espectrograma verificado sin abrir el editor. Compila en ambas plataformas. Seis pruebas CTest correctas en Linux, base previa d682922. Próximo hito, enlazar las preferencias, historial y presets con el editor Win32.

Subfase de 9–10. Lógica de presets e historial ya probada. Base previa cc1aeeb. Falta integrar los menús, controles gráficos y validar el host con editor.
Hito de editor Win32. La compilación Windows incluye los controles y abre un editor HWND. Tests/Editor.cpp carga el módulo desde el disco y captura las dos vistas y la comparación sincronizada bajo Wine. Última base 6d67187. Pendiente optimizar el coste del dibujo, ampliar pruebas de interacción y completar pluginval. En Wine utilizar WINE_D3D_CONFIG=renderer=gdi para JUCE 8. Ver TEST_RESULTS.md antes de continuar.
Hitos 9–10. Último commit base 576860d. Vista Win32 optimizada y pruebas integradas en Windows bajo Wine. Última compilación cruzada build-win y nativa build, 7/7 pruebas de Linux. Próxima fase, medición, pruebas multinstancia y comprobación de latencia/estado en el VST3. Se mantiene pendiente Windows nativo y FL Studio.
Fase 11. Base de editor 5dcfe51. Comprobados suspensión, asignaciones y oráculo de inferencia en Linux. Nuevo benchmark build/neovox_benchmark --help. Continuar con optimización de FFT y pruebas del adaptador, estabilidad y sanitizadores.
FFT optimizada después de e5f7b93. 9/9 pruebas nativas y ensayos Python correctos. En curso sanitizadores y prueba de carga multiplataforma del VST3.
Fase 12, 14 de diciembre. Base 41c081b. Pruebas contra el archivo VST3 real incluidas en CTest, 11/11 Linux y 12/12 Windows x64 bajo Wine. neovox_vst_render carga un módulo indicado en la línea de comandos. Próximos cambios, probar concurrencia entre automatización y presets, ampliar las referencias de audio y preparar la entrega.
12, estabilidad de automatización. Revisiones por parámetro publicadas atómicamente. Última base 6a38ad1. Windows con Wine 13/13, Linux 12/12. Corregir el transitorio al volver a activar la red de contexto futuro.
Fase 12, tras 120bd3d. Corregida la reanudación neuronal con contexto. Últimas compilaciones build y build-win. CTest Linux 12/12 y Windows bajo Wine 13/13, cuatro ensayos Python correctos. Siguiente punto, entrada de referencia estéreo y detectores de canal derecho.
Fase 12, base 574ec35. Motor, adaptador y renderizador ampliados a referencia auxiliar de hasta dos canales. 13/13 Linux y 14/14 Windows en Wine. Próxima evidencia, presets medidos y muestras WAV.
Fase 12, base 228e3a5. Tests/evaluation.py y Tests/material.py verifican los 16 presets exportados, nueve módulos, 18 escenas de ruido y 12 órdenes/lecturas. Windows x64 bajo Wine y Linux 55/55. WAV en Results/windows-audio1/WAV, pendientes empaquetado y documentación. Siguiente punto, ampliar pruebas del editor, rendimiento y entrega.
Fase 12, base a3d0285. Tests/Editor.cpp comprueba ahora los menús y, en un perfil de pruebas vacío, el ciclo completo de archivos. Validador Steinberg 47/47 y pluginval 1.0.4 nivel 10 superados en ambos módulos. Aún falta Windows nativo. Próximo hito, estudiar plazos con buffers pequeños y preparar la entrega.
Fase 12, base 776dcfd. Cadena redistribuida con latencia fija durante cada activación. 14/14 Linux, 15/15 Windows x64 en Wine y 64/64 comparaciones con la ruta anterior sin diferencias. Evidencia en Documentation/Evidence. Siguiente paso, añadir y comprobar moduleinfo.json y verificar la medición de canales opuestos.
Fase 12, base 7774a12. Metadatos de versión y clase verificados en ambos módulos con ctest -R 'module_check|vst3_validator'. Siguiente, prueba de contrafase.
Fase 12, base 8142956. La versión con análisis estéreo superó 17/17 grupos en Linux y 18/18 en Windows bajo Wine. Continuar con el cálculo de ganancia Ultra y el empaquetado. Revisar la entrega sin dar por comprobado Windows nativo.
Fase 12, base dedd238. Ultra estéreo ajustado, 17/17 Linux y 18/18 Windows en Wine. Prueba acústica adicional de 18 escenas estéreo superada. Siguiente paso, comprobaciones de archivos y generación de paquetes.
Fase 12, base 6fc77f4. Biblioteca de 256 presets personalizada, hueco reutilizable y validación de nombres probados. CTest 17/17 Linux y 18/18 Windows. Siguiente paso, empaquetado y mediciones de distribución.
Fase 13, base 51e0870. Instalador temporal comprobado en Wine. Ejecutar cmake --build build-win --target NeoVoxSetup después de CTest. El instalador solo se regenera al compilar ese objetivo. Pendientes empaquetado final, nueva evidencia de validación y manuales.
Fase 13, base 61cf935. Scripts/package.py y Scripts/audit_release.py esperan los manuales y resultados finales antes de generar la entrega. Flujo manual de Windows comprobado con actionlint. No ejecutado en GitHub. Próximos pasos, recopilar mediciones, completar los manuales y releer la distribución.
0.9.1, base 3423180. 18/18 pruebas nativas tras el cambio espacial. Primera compilación de la nueva rama bajo build-release, conservar build-win como candidata anterior. Siguiente punto, revisar DeBleed con grabación cantada y guitarra sin referencia. Pendientes las pruebas completas sobre la versión final y su distribución.
0.9.1, base 597fbdc. DeBleed con guía compartida sin referencia en Balanced y Ultra. Linux 18/18 y 55/55 comparaciones, Windows x64 bajo Wine 19/19 en build-release. Los resultados detallados de Tests/scenes.py muestran dos retrocesos con canto sintetizado en estéreo tras el cambio espacial. Prioridad de la siguiente revisión antes de entregar.
0.9.1, base 1aa53c7. Corregida la regresión estéreo con canto sostenido. Pruebas sobre ambas compilaciones y los siete scripts de señal correctas, incluido el nuevo umbral para canto. Siguiente paso, repetir la validación del editor tras actualizar la descripción del analizador y comprobar la distribución.
