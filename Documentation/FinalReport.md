# NeoVox Pro 0.9.1 · informe de entrega

**15 de diciembre de 2026 · Candidata para evaluación en Windows x64**

NeoVox Pro procesa voz en un efecto VST3 instalable. La entrega incluye un binario x64 con sus dos redes integradas, nueve procesadores, una vista Win32 y 16 presets. Funciona en CPU sin descargas, sesión de usuario, conexión o intérprete de Python. El instalador es opcional.

**Estado de aceptación.** Se verificaron 28 de las 30 funciones dentro del alcance del banco de pruebas. Dos tienen implementación parcial. Se generó y ejecutó el binario Windows con Wine 10 sobre Debian 13. Siguen pendientes la validación en Windows 10 y 11 nativos, FL Studio, una segunda estación de audio, la medición sobre un Core i5-10400 y una escucha crítica con personas. El producto está sin firma Authenticode.

[Manual en español](Manual-ES.pdf) · [English manual](Manual-EN.pdf) · [Matriz completa](../TASKS.md) · [Límites](../KNOWN_ISSUES.md)

![Vista del editor sobre una señal de ensayo](Images/es-0.png)

## Qué hace el motor

El componente C++20 emplea VST SDK 3.8.1. Recibe audio mono o estéreo, y admite un envío auxiliar opcional. Publica 89 parámetros, 88 automatizables. El selector de calidad pide al host reactivar el componente para cambiar la compensación de retardo. Las entradas de 32 y 64 bits se procesan internamente en float32. El editor obtiene copias acotadas de las muestras y calcula sus gráficos fuera del hilo de audio.

La cadena combina reparaciones temporales y estimaciones en tiempo y frecuencia. Los nueve procesadores admiten orden, intensidad, activación y mezcla independientes. Seis bandas complementarias regulan la reducción de los procesadores espectrales. DeClip, DeClick y DeHum operan en el dominio temporal. El trayecto seco se retarda para mantenerlo alineado. El estado NVX1 incluye versión, longitud y CRC. Los proyectos conservan ambos bancos de comparación.

En **Balanced y Ultra**, DeepFilterNet 3 estima la máscara por bandas y el filtrado complejo de bajas frecuencias. Ultra analiza por separado los canales de una entrada estéreo y enlaza las ganancias. En **Eco y Live**, una red causal propia de 721 coeficientes trabaja con la transformada del motor. El código selecciona AVX2/FMA cuando están disponibles y conserva la ruta de base x64. La inferencia se comparte y se suspende si ningún módulo la requiere. DeReverb usa predicción espectral de colas. DeBleed puede cancelar sonido correlacionado con el segundo bus.

[Arquitectura](../ARCHITECTURE.md) · [Decisiones](../DECISIONS.md) · [Comparativa técnica](Technology.md) · [Pesos, datos y licencias](../MODEL_REGISTRY.md)

## Estado de las 30 funciones

La [matriz individual](../TASKS.md) identifica archivos, algoritmo, comprobación y limitación por función. La marca verificada se aplica a los escenarios ejecutados.

| Grupo | Funciones según la numeración del encargo | Resultado |
|---|---|---|
| Restauración | 1 Denoise, 2 DeReverb, 24 DeWind, 25 DeHum, 26 DeClick, 28 DeBleed y 29 DeClip | 7 verificadas |
| Voz con acompañamiento | 3 Voice Isolation | Parcial. Combina voz, armónicos y dirección. Un instrumento coincidente o una segunda voz pueden permanecer. |
| Aire entre palabras | 27 DeBreath | Parcial. Hay atenuación medible de eventos insertados. Faltan marcas humanas en inhalaciones espontáneas y consonantes. |
| Análisis y cadena | 4 seis bandas, 5 cruces, 6 FFT, 7 espectrograma, 8 Dry/Wet, 9 A/B, 10 orden y 11 Auto Analyze | 8 verificadas |
| Formato y perfiles | 12 offline, 13 VST3, 14 Eco, 15 Balanced, 16 Ultra y 17 Live | 6 verificadas |
| Manejo | 18 tamaño, 19 presets, 20 historial, 21 metering, 22 modos de interfaz, 23 idiomas y 30 temas | 7 verificadas |

## Verificación y calidad de audio

| Prueba | Resultado |
|---|---|
| CTest de Windows bajo Wine / Linux | 19 de 19 / 18 de 18 |
| Validador Steinberg contra la carpeta extraída | 47 de 47 |
| pluginval 1.0.4 en nivel 10 | SUCCESS en el VST3 x64 bajo Wine y en Linux |
| Diagnóstico del ZIP de ensayo | PASS 4/4. La prueba sin el módulo devolvió error. |
| ASan, LSan y UBSan en el núcleo Linux | 11 de 11 |
| Bloques variables, mono y estéreo | 44,1, 48, 88,2 y 96 kHz. Bloques de 64 a 1024 y tamaños irregulares. |
| GUI Win32 | Pruebas de gestos, preferencias, biblioteca, escalado, temas y reapertura. Veinte capturas del editor. |
| Evaluación de audio | 55 de 55 comparaciones superaron sus umbrales en cada plataforma. |

El conjunto incluye habla, canto, ambientes variables, instrumentos, una respuesta de sala medida e interferencias generadas. Usa referencias conocidas y compensa el retardo declarado. Los 18 casos de ruido mejoraron entre **5,89 y 14,93 dB de SI-SDR**. En la canción de prueba con acompañamiento, Voice Isolation mejoró 4,87 dB. En la sala más difícil DeReverb pasó de −6,10 a −5,38 dB de SI-SDR y de 0,711 a 0,742 de STOI. Queda reverberación audible por evaluar. Un pico flotante llegó a 1,154. Al exportar ese ejemplo se aplicó la misma ganancia a todas sus pistas. Conviene dejar margen antes de una conversión a PCM.

Las referencias WAV permiten escuchar limpio, degradado, procesado y diferencia con el mismo origen temporal. Las medidas objetivas tienen alcance limitado. Falta comparar la naturalidad de consonantes, timbre y ambiente mediante escucha a niveles igualados.

[Resultados por módulo y método](../TEST_RESULTS.md) · [Tabla Windows](Evidence/Windows-audio.csv) · [Registro del validador](Evidence/Windows-Validator.txt) · [Registro de pluginval](Evidence/Windows-Pluginval.txt)

## Latencia, carga y memoria

Los nueve módulos comparten el retardo del perfil. **Cada uno añade cero muestras al retardo indicado**, incluso con toda la cadena activa. El bypass mantiene la alineación. Las cifras excluyen los convertidores, ASIO y el resto del proyecto.

| Perfil | 44,1 kHz | 48 kHz | 88,2 kHz | 96 kHz | Latencia a 48 kHz |
|---|---|---|---|---|---|
| Eco | 768 | 768 | 1536 | 1536 | 16 ms |
| Balanced | 2205 | 2400 | 4410 | 4800 | 50 ms |
| Ultra | 2205 | 2400 | 4410 | 4800 | 50 ms |
| Live | 384 | 384 | 768 | 768 | 8 ms |

**Banco de rendimiento.** Segunda serie con Xeon Platinum 8573C virtualizado, cuota de dos CPU y 8 GiB. Motor Windows en Wine, 48 kHz estéreo, 256 muestras, nueve módulos y envío auxiliar. Cada bloque dispone de 5,333 ms. El porcentaje mide la fracción de ese tiempo que emplea el motor. La CPU del sistema completo incluye otras tareas.

| Perfil | Media por bloque | p99 | Máximo | Fracción media | Fuera de plazo |
|---|---|---|---|---|---|
| Eco | 0,266 ms | 0,854 ms | 1,978 ms | 4,98 % | 0 / 2813 |
| Balanced | 0,669 ms | 1,533 ms | 10,451 ms | 12,54 % | 1 / 2813 |
| Ultra | 1,448 ms | 4,563 ms | 11,788 ms | 27,16 % | 12 / 2813 |
| Live | 0,232 ms | 1,082 ms | 2,825 ms | 4,35 % | 0 / 2813 |

El motor estéreo reserva unos 3,07 MB por instancia a 48 kHz. Los pesos grandes ocupan 8.537.632 bytes compartidos de solo lectura. El proceso de medición con una instancia mostró alrededor de 19,2 MiB residentes. En el barrido completo de la segunda serie, 8755 de 8993 bloques fuera de plazo correspondieron a 64 o 128 muestras. Las cuatro instancias en serie de Ultra excedieron con frecuencia el tiempo disponible. Para una primera mezcla se recomienda probar Balanced con 256 o 512 muestras y revisar los contadores de la interfaz.

[Rendimiento de cada módulo, ambos barridos y comandos](../PERFORMANCE.md)

## Problemas resueltos y pendientes

- Se corrigió un desfase de energía entre canales en Ultra y una pérdida de voz lateral con aislamiento. Los ensayos incluyen fuentes coherentes con desplazamiento y canto armónico.
- El procesamiento profundo se reparte en varias fases para limitar los picos. Añade un salto de 10 ms a los perfiles profundos. Falta afinar la carga con bloques cortos y varias instancias.
- La ruta de dibujo GDI de Wine permitió ejecutar las pruebas de pluginval con editor tras un fallo de inicialización DXGI. La aplicación de prueba usa una pantalla virtual. Queda por comprobar el cambio de monitor con DPI diferentes en Windows.
- El instalador comprueba tres archivos y rechaza destinos ocupados. La instalación manual también debe evitar duplicados. Hay que comprobar actualización, reversión y permisos en Windows.
- Se mantuvo la ruta MinGW de compilación cruzada. El flujo manual de MSVC pasó la revisión sintáctica local. Ningún runner externo se ha ejecutado.

## Archivos e instalación

Los artefactos se encuentran en `dist` del espacio de trabajo. Cada ZIP incluye su inventario interno. Compara los SHA-256 externos antes de abrir archivos ejecutables.

| Archivo | Uso |
|---|---|
| `NeoVox-Pro-Windows-x64.zip` | Carpeta VST3 completa, diagnósticos, banco de rendimiento, 16 presets, manuales, avisos y resultados. |
| `NeoVox-Pro-Setup-x64.exe` | Instalador opcional con el mismo módulo, descriptor y avisos. |
| `NeoVox-Pro-Source.zip` | C++20, recursos y modelos, SDK, pruebas, scripts y flujo manual de Windows. |
| `NeoVox-Pro-WAV.zip` | 105 archivos PCM24 en 25 grupos, métricas y atribuciones. |
| `SHA256SUMS.txt` | Sumas externas de los cuatro archivos. |

1. Cierra el DAW y extrae el ZIP de Windows en una carpeta con permiso de escritura. Puedes ejecutar `Check-VST3.cmd` allí para verificar la copia antes de instalar.
2. Copia **la carpeta entera** `NeoVox Pro.vst3` a `C:\Program Files\Common Files\VST3\` o usa el instalador una vez. Conserva los demás archivos fuera de la carpeta de plugins.
3. En FL Studio, abre **Options → Manage plugins → Find installed plugins**. Inserta **NeoVox Pro** como efecto del mezclador. En una copia de la sesión, comienza con **Clean Vocals** a volumen moderado.
4. Si necesitas la ruta común, comprueba el destino mostrado por el instalador. Una instalación por usuario puede requerir que el host explore `%LOCALAPPDATA%\Programs\Common\VST3`.

## Construcción y derechos

El [informe de compilación](BuildReport.md) identifica herramientas, recursos y hashes. Las [instrucciones reproducibles](Build.md) describen compilación, pruebas y empaquetado. El [inventario de terceros](../THIRD_PARTY_LICENSES.md) incluye el SDK y los pesos de DeepFilterNet 3 bajo MIT, avisos de bibliotecas y [licencias de las grabaciones](../Tests/Audio/ATTRIBUTION.txt). Las grabaciones de ensayo van separadas del módulo. La publicación del código en GitHub no otorga por sí misma una licencia de redistribución del código propio.

## Validación pendiente antes de producción

En Windows 10 y 11, guardar el resultado de `Check-VST3.cmd` y ejecutar `Benchmark\Run-Benchmark.cmd` en el i5-10400. Registrar versión del host y controlador, búfer, frecuencia y cortes reales. En FL Studio y otro host, comprobar compensación con impulso, sidechain, automatización, dos instancias, restauración de proyecto, cierre, reapertura y exportación. Comparar habla y canto con respiraciones naturales marcadas, distintas salas y acompañamientos simultáneos. Priorizar la mejora de los dos procesadores parciales y el trabajo con bloques cortos. El [plan de continuidad](../ROADMAP.md) conserva los criterios pendientes.
