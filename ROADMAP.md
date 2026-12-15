# Hitos de entrega y continuidad

## Fases de la candidata 0.9.2

| Fase | Entrega disponible | Comprobación y límite |
|---|---|---|
| 1 | [Comparativa](Documentation/Technology.md), [pesos](MODEL_REGISTRY.md) y [licencias](THIRD_PARTY_LICENSES.md) | Se evaluaron licencias y grafos. No se redistribuyen candidatos sin permiso claro. |
| 2 | Adaptador VST3 y motor de tramas | Fábrica real, mensajes de host, mono, estéreo y referencia. |
| 3 | Red completa y red causal | Oráculo ONNX, mediciones de ruido y carga sin descarga de modelos. |
| 4 | DeReverb y Voice Isolation | IR sintéticas y medida, canto, locución y direcciones estéreo. Separación musical aún parcial. |
| 5 | Seis reparaciones adicionales | Pruebas independientes. DeBreath contrastado con marcas de inhalación en 94 lecturas reservadas. Pendientes marcas de canto. |
| 6 | Seis bandas y orden libre | Reconstrucción, solos, mezcla y códigos de orden probados. |
| 7 | Asistente y cuatro perfiles | Captura sin mutación previa. Latencia por perfil comprobada. |
| 8 | FFT y espectrograma | Entrada, salida, diferencia y contrafase. |
| 9 | Vista Win32, dos idiomas, temas y escala | 20 capturas del editor en el host de pruebas. |
| 10 | Estados y biblioteca | Gestos agrupados, A/B, 16 presets, diálogos y archivos NVX1. |
| 11 | Tiempo real y validación de entradas | Pruebas de memoria, concurrencia, sanitizadores y análisis estático. |
| 12 | Compilación y validación | Windows x64 generado, ejecutado con Wine y validado. Pendientes Windows nativo, MSVC, FL Studio y el hardware objetivo. |
| 13 | Entrega local | ZIP de producto, instalador, fuentes, muestras, dos manuales, pruebas, mediciones y sumas de comprobación. Código fuente en GitHub. Binarios verificados por separado. |

## Puertas de aceptación pendientes

1. **Windows 10 y 11 x64.** Ejecutar Check-VST3.cmd en la copia extraída, conservar el resultado y verificar que el DAW detecta una única instalación. Probar una actualización y reversión conservando la biblioteca local.
2. **FL Studio y otro host.** Registrar host, versión, ASIO, frecuencia y tamaño. Verificar automatización y bypass, cambios de perfil con PDC, referencia mono/estéreo, dos instancias, reapertura de proyecto, ventana en dos escalados y render offline. Comparar un impulso con la pista seca compensada.
3. **i5-10400 con 16 GiB.** Ejecutar el banco adjunto en condiciones reproducibles. Anotar percentiles, máximos y plazos excedidos, reservar margen para otros plugins y comparar con el contador de interrupciones del dispositivo.
4. **Escucha.** Ampliar el corpus con voces y salas de uso permitido. Ampliar las marcas de respiración y revisar consonantes en canto e idiomas distintos del inglés. Comparar A/B a niveles similares en pasajes largos de canto y habla en varios idiomas.
5. **Optimización posterior.** Analizar el reparto de carga a 64 y 128 muestras, mejorar la red rápida para filtraciones musicales con datos separados y medir de nuevo antes de cambiar los valores iniciales. Evaluar nuevos pesos solo con procedencia y licencia específicas verificadas.
6. **Construcción alternativa.** Ejecutar el flujo MSVC manual solo en un runner Windows autorizado y dentro de la cuota disponible. Contrastar el PE, metadatos y resultados con la compilación MinGW. La firma de distribución y la licencia del código propio requieren decisión de su titular.
