# NeoVox Pro · estado de continuidad

**15 de diciembre de 2026 · 0.9.2 en validación.** Nuevo DeBreath y pruebas de 376 lecturas. El VST3 Linux pasa 19/19 CTest y 55/55 comparaciones. Se registraron 46 de 102 eventos por encima o en 2 dB en la evaluación independiente, frente a 10 de la versión anterior. Sigue pendiente verificar la nueva compilación de Windows, ejecutar el render de referencia y regenerar la entrega. El historial hasta `3a84d63` quedó verificado en la rama `main` del repositorio privado de NeoVox Pro. No subir al remoto público.

**0.9.1 de referencia.** La entrega 0.9.1 permanece en `dist`. En su extracción final, pluginval nivel 10 terminó con SUCCESS, semilla `0x710a5fa`, y el validador 47/47. La reconstrucción limpia reprodujo el módulo y el reempaquetado los cuatro archivos byte a byte. Se incorporó el [banco de respiraciones naturales](Documentation/SpeechEvaluation.md). La línea base es 5/215 eventos atenuados al menos 2 dB en desarrollo. Siguiente paso, corregir DeBreath y validar por separado en las 94 lecturas reservadas. La entrega de Git queda limitada al repositorio privado que indique el usuario.

**0.9.1 en evaluación.** Compilación Windows x64 disponible y probada bajo Wine. Sigue abierta la aceptación en Windows nativo. Lee [informe](Documentation/FinalReport.md), [matriz](TASKS.md), [incidencias](KNOWN_ISSUES.md) y [plan](ROADMAP.md) antes de continuar.

- **Último hito.** Prueba prolongada de ambos motores, dos barridos de carga, verificación del instalador, reconstrucción limpia y auditoría del conjunto de entrega. Una exportación de ensayo con los informes pasó la revisión de las 3 distribuciones ZIP y el instalador, 16 presets, 105 pistas, 55 filas de métricas y 237 archivos de fuentes. Se reabrieron las dos ediciones de 12 páginas y se comprobaron sus enlaces locales.
- **Último commit estable anterior al cierre de esta ficha** `cbb6435`. El diagnóstico local procede de `3bff07b`. El identificador de clase y los 89 ID de parámetro se conservan. Consulta `git log -5 --oneline` para los cambios posteriores.
- **Última compilación válida.** CMake 3.31.6, Ninja 1.11.1, MinGW-w64 GCC 14.2, Release. Módulo en `build-release/NeoVox Pro.vst3/Contents/x86_64-win/NeoVox Pro.vst3`. SHA-256 `c191461663fde9a1c0155668483a0de9224a7a37e18bc7c3b64f6fd543f12fdf`. El directorio `build-win` antiguo corresponde a 0.9.0. [Informe de compilación](Documentation/BuildReport.md).
- **Entrega.** En el espacio de trabajo, `dist` contiene Windows x64, instalador opcional, fuentes, WAV y `SHA256SUMS.txt`. Los artefactos generados quedan fuera de Git. El ZIP de fuentes aporta `SOURCE_FILES.txt` para reempaquetar sin repositorio. Los modelos están incrustados.
- **Siguiente tarea de aceptación.** Ejecutar `Check-VST3.cmd` desde la extracción completa en Windows 10 y 11. Registrar la versión nativa y comprobar en FL Studio y otro host la compensación de retardo, el envío auxiliar, la recuperación del proyecto, el escalado y la exportación. Medir en i5-10400 con `Benchmark\Run-Benchmark.cmd`.
- **Siguiente tarea acústica.** Ampliar el corpus de voz cantada y acompañamiento y conseguir marcas de inhalaciones y consonantes naturales con permiso adecuado. Mantener separadas las tomas de entrenamiento y evaluación. Repetir las mediciones de 64 y 128 muestras tras cualquier cambio de planificación.

## Estado de las funciones

28 verificadas en los escenarios locales y dos con implementación parcial. La [matriz](TASKS.md) individualiza los resultados, fuentes y limitaciones.

| Funciones | Estado |
|---|---|
| 1 Denoise, 2 DeReverb | Verificada |
| 3 Voice Isolation | Implementación parcial. Voz e instrumentos superpuestos siguen siendo difíciles de separar. |
| 4 bandas, 5 cruces, 6 FFT, 7 espectrograma, 8 mezcla, 9 A/B, 10 cadena, 11 autoanálisis | Verificada |
| 12 offline, 13 VST3, 14 Eco, 15 Balanced, 16 Ultra, 17 Live | Verificada |
| 18 tamaño, 19 presets, 20 historial, 21 rendimiento, 22 vistas, 23 idiomas | Verificada |
| 24 DeWind, 25 DeHum, 26 DeClick | Verificada |
| 27 DeBreath | Implementación parcial. Ensayada con inhalaciones insertadas y aún sin corpus natural etiquetado. |
| 28 DeBleed, 29 DeClip, 30 temas | Verificada |

## Últimas pruebas y riesgos

- CTest Linux 18/18, CTest Windows bajo Wine 19/19, validador 47/47 y pluginval 1.0.4 nivel 10 SUCCESS en ambas plataformas. Prueba local PASS 4/4 y fallo esperado si falta el módulo. Núcleo Linux con sanitizadores 11/11. Ambos motores procesaron 366.000 bloques variables sin llamadas C++ de reserva o liberación en los intervalos vigilados. [Evidencias](TEST_RESULTS.md).
- 55/55 comparaciones de audio por plataforma, dos bancos de 1120 configuraciones, más pruebas mono, gráficos y cuatro instancias. A 48 kHz los retardos de Eco, Balanced, Ultra y Live son 16, 50, 50 y 8 ms. Los plazos excedidos se concentran en los búferes pequeños. [Rendimiento](PERFORMANCE.md).
- No se ha ejecutado Windows nativo, FL Studio, GitHub Actions o MSVC. Faltan medición sobre hardware objetivo y escucha humana. Sin firma Authenticode. No hubo publicación externa. Vigilar picos flotantes, calidad de separación y latencia física de monitorización.

## Continuar en este espacio de trabajo

Desde la raíz del proyecto con el entorno de compilación activo y una pantalla de pruebas para Wine. Para una máquina nueva, seguir [Build.md](Documentation/Build.md). No se necesita Python en el DAW.

```bash
git status --short
git log -5 --oneline
cmake --build build -j2
ctest --test-dir build --output-on-failure
cmake --build build-release -j2
ctest --test-dir build-release --output-on-failure
cmake --build build-release --target NeoVoxSetup -j2
python3 Scripts/audit_release.py dist
(cd dist && sha256sum -c SHA256SUMS.txt)
```

Si el código ha cambiado, volver a generar los resultados de `Tests/evaluation.py`, evidencias y empaquetado en un directorio nuevo según las instrucciones de compilación. Comparar contra `Documentation/Evidence`. No reemplazar la entrega verificada hasta repetir los validadores sobre la copia extraída.
