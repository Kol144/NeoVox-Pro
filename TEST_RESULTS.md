# Informe de pruebas · NeoVox Pro 0.9.1

**15 de diciembre de 2026.** El módulo x64 probado tiene SHA-256 `c191461663fde9a1c0155668483a0de9224a7a37e18bc7c3b64f6fd543f12fdf`. El host de integración carga el archivo real por su fábrica VST3. Los ensayos locales de Windows se ejecutaron con Wine 10 sobre Debian 13. Windows nativo, FL Studio y las evaluaciones de escucha con personas siguen sin verificar.

## Evidencias de aceptación automatizada

| Entorno y ensayo | Resultado | Registro |
|---|---|---|
| CTest de Linux x64 | 18/18 | [Linux-CTest](Documentation/Evidence/Linux-CTest.txt) |
| CTest de Windows x64 bajo Wine | 19/19, incluido el editor nativo | [Windows-CTest](Documentation/Evidence/Windows-CTest.txt) |
| Autoprueba del validador del SDK | 51/51 | [Sección 14](Documentation/Evidence/Windows-CTest.txt) |
| Steinberg validator 3.8.1 con la carpeta de ensayo extraída | 47/47 | [Windows-Validator](Documentation/Evidence/Windows-Validator.txt) |
| pluginval 1.0.4, nivel 10, VST3 de Windows extraído | SUCCESS, semilla 0x1628396, salida 0 | [Windows-Pluginval](Documentation/Evidence/Windows-Pluginval.txt) |
| pluginval 1.0.4, nivel 10, VST3 Linux sin vista | SUCCESS, salida 0 | [Linux-Pluginval](Documentation/Evidence/Linux-Pluginval.txt) |
| Integración sobre el módulo del ZIP en una ruta con espacios | Estado, automatización, buses, audio y PDC correctos | [Windows-Host](Documentation/Evidence/Windows-Host.txt) |
| Interacción del editor en perfil desechable | Gestos, ajustes, menús y diálogos correctos | [Editor](Documentation/Evidence/Editor.txt) |
| Núcleo Linux con ASan, LSan y UBSan | 11/11, sin diagnóstico de sanitizador | [Sanitizers](Documentation/Evidence/Sanitizers.txt) |
| Proceso prolongado de ambos motores | 366.000 bloques y 1877,69 segundos de señal por plataforma | [Linux](Documentation/Evidence/Realtime.txt) · [Windows en Wine](Documentation/Evidence/Windows-Realtime.txt) |
| Instalador x64 en directorio temporal | Código 0. Copia, detección de destino ocupado y verificación de archivo alterado | [Installer](Documentation/Evidence/Installer.txt) |
| Reconstrucción desde ZIP de fuentes en ruta limpia | Módulo idéntico byte a byte con MinGW-w64 | [Clean-build](Documentation/Evidence/Clean-build.txt) |
| Pruebas del verificador de distribución | 4/4. Rutas, inventario, campos de preset y PCM24 | [Packaging](Documentation/Evidence/Packaging.txt) |

Las pruebas del host, las del motor y los validadores recubren parte de la misma funcionalidad. Sus totales se informan por separado. Los registros de texto usan rutas relativas en lugar de las rutas privadas del directorio de trabajo. Se normalizaron saltos de línea y espacios finales.

## Host, cadena y estado

- **Buses y precisión.** Mono y estéreo, coma flotante de host de 32 y 64 bits, 44,1/48/88,2/96 kHz, bloques de 64/128/256/512/1024 y tamaños variables. 192 renders por precisión para bypass y compensación en tiempo real y offline. Otros 64 renders offline con las nueve etapas, memoria de entrada y salida compartida y referencia auxiliar coincidieron con el motor, máxima diferencia 0. Las tasas adicionales aceptadas por el validador carecen de la misma cobertura acústica.
- **Automatización.** 89 ID únicos. Cambio de calidad mediante reactivación, eventos simultáneos, puntos con desplazamiento dentro del bloque, entradas en silencio y cambios de frecuencia. En 80.000 escrituras de bancos concurrentes no se observó lectura mixta ni sobrescritura por eventos obsoletos. Se restauró el proyecto en una segunda instancia y se rechazaron estados corruptos.
- **DSP.** Se contrastaron 248 tamaños pares de transformada compatibles hasta 8192. Máximo error inverso 4,77 × 10^-7. La prueba de partición y suma de solos cubrió cuatro frecuencias y cuatro perfiles. Selectividad del tono de prueba 90,09 dB. Residuo máximo mostrado de 1,2 × 10^-7 en las nueve mezclas al 50 %. Se comprobaron los 362.880 valores de orden y el efecto efectivo de invertir una cadena.
- **Planificación.** 64 renders estéreo automatizados idénticos al cambiar partición de bloques, monitor y reinicio. En 20 transiciones de suspensión y vuelta, el máximo salto de muestra medido en la señal de prueba fue 0,0057719 y el error de alineación seca 0,000000030. La prueba prolongada vigiló los operadores C++ new y delete del motor. Ambos contaron cero en los intervalos observados. Este ensayo no instrumenta cada biblioteca del host.
- **Redes.** Dos secuencias de 21 tramas con ruta base y AVX2/FMA, contra el archivo de referencia ONNX. Error máximo de la máscara 1,33 × 10^-6, coeficientes complejos 2,24 × 10^-7 y estimación auxiliar de SNR 1,05 × 10^-5. La ponderación estéreo de Ultra siguió la trama objetivo en 14.430 comprobaciones. Se verificaron 24 rutas de reutilización, omisión y referencia.
- **Imagen estéreo.** En 646.704 muestras de una fuente coherente, el lado en silencio quedó a cero y el error máximo de proporción fue 5,22 × 10^-8. El [ensayo espacial](Documentation/Evidence/Spatial-harmonics.csv) incluye posiciones centradas, laterales, próximas, invertidas y música estéreo. La [evaluación de ruido estéreo](Documentation/Evidence/Stereo-noise.txt) incluye intercambio de canales.
- **Referencia auxiliar.** 20 combinaciones de referencia izquierda, derecha, independiente, duplicada e invertida, salida mono o estéreo y ambas precisiones. Reducción del residuo de 17,52 a 23,86 dB en la señal patrón.

## Audio de referencia

[Resultados del VST3 de Windows](Documentation/Evidence/Windows-audio.csv) · [Control con VST3 Linux](Documentation/Evidence/Linux-audio.csv) · [Créditos de las grabaciones](Tests/Audio/ATTRIBUTION.txt)

El protocolo fijo de `Tests/evaluation.py` renderiza a 48 kHz con fragmentación variable y alinea la salida mediante la latencia declarada. Emplea dos lecturas de LibriSpeech y una grabación solista de vocadito ajenas al entrenamiento de la red pequeña. Se añaden defectos reproducibles, instrumentos, música y respuestas de sala. Se miden SNR y SI-SDR en dB, pico de salida, estabilidad sobre la entrada limpia y STOI en locución. La SI-SDR es insensible a un cambio de escala y se compara con el objetivo conocido. Un valor positivo de mejora no implica eliminación total del defecto ni preferencia perceptiva.

| Grupo | Casos que pasan | Mejora mínima, media y máxima de SI-SDR |
|---|---|---|
| Ajustes de fábrica | 16/16 | +1,23 / +4,69 / +13,75 dB |
| Módulos individuales | 9/9 | +0,72 / +10,58 / +34,19 dB |
| Seis ambientes sobre tres voces | 18/18 | +5,89 / +9,64 / +14,93 dB |
| Cuatro órdenes sobre tres voces | 12/12 | +1,70 / +2,70 / +3,39 dB |

Las 55 comparaciones superan los umbrales registrados en ambos binarios. La diferencia máxima de SI-SDR entre las tablas de las dos plataformas fue aproximadamente 0,000001 dB, y la de STOI 0,0000001. Los umbrales son de regresión para estos archivos. No predicen el resultado de una grabación nueva.

| Módulo individual en el VST3 de Windows | Defecto | Cambio de SI-SDR |
|---|---|---|
| Denoise | Ruido variable en habla A | +9,89 dB |
| DeReverb | VOiCES, sala 1 sobre habla B | +0,72 dB |
| Voice Isolation | Canto solista y jazz | +4,87 dB |
| DeWind | Turbulencia simulada sobre canto | +10,24 dB |
| DeHum | 60 Hz y armónicos en habla A | +10,24 dB |
| DeClick | Impulsos digitales en habla B | +34,19 dB |
| DeBreath | Inhalación sintética insertada en canto | +10,01 dB |
| DeBleed | Guitarra con envío auxiliar en habla A | +10,22 dB |
| DeClip | Recorte digital en habla B | +4,86 dB |

**Interpretación del resultado de sala.** La SI-SDR del habla B pasó de -6,10 a -5,38 dB y STOI de 0,711 a 0,742. El objetivo seco aún se distingue claramente de la salida. Esta prueba exigente usó una mezcla con picos superiores a escala completa. La salida flotante llegó a 1,154. Al exportar se aplicó a las cuatro pistas el mismo factor de 0,7864114. El procesador general requiere margen de mezcla.

**Muestras.** Los 25 grupos de fábrica y módulos aportan 100 pistas básicas y cinco señales de referencia auxiliar. PCM24 a 48 kHz. El script compara la lectura con la señal flotante escalada y el auditor vuelve a leer los ZIP. La entrada degradada menos la salida coincide con la diferencia en todas las muestras con tolerancia de una unidad de PCM24. Los otros 30 casos se entregan en CSV y son reproducibles desde las fuentes.

## Ensayos especializados y regresiones corregidas

- [Denoise](Documentation/Evidence/Neural.txt). Con SNR inicial de 0 dB en las dos lecturas, Balanced llegó a 8,86 y 9,63 dB de SI-SDR con STOI 0,834 y 0,876. Eco y Live usan una segunda red y rindieron menos en esta prueba.
- [Salas y canto](Documentation/Evidence/Singing-and-room.txt). Las tres mediciones con la IR corta de VOiCES redujeron la energía tardía de 2,13 a 6,08 dB. Seis convoluciones sintéticas con tiempos de 0,32 a 1,05 s redujeron entre 4,48 y 8,73 dB. Se ensayaron tres fragmentos del canto real. La atenuación de las respiraciones se refiere a eventos insertados.
- [Aislamiento](Documentation/Evidence/Harmonics-after.txt). En la [versión anterior del seguimiento](Documentation/Evidence/Harmonics-before.txt) dos mezclas estéreo de canto sintetizado quedaron en -0,16 y -2,31 dB de SI-SDR. Añadir evidencia armónica dio 7,87 y 4,57 dB respectivamente. El script exige ahora mejoras mayores de 2 dB en estéreo y 1 dB en mono.
- [Reparaciones](Documentation/Evidence/Restoration.txt) y [filtraciones](Documentation/Evidence/Bleed-after.csv). El canto con guitarra pasó de perder 0,24 dB sin referencia a ganar 2,18 dB en Balanced. Con la referencia ganó 9,02 dB. Con una segunda voz y sin referencia los cambios fueron de -0,52 a +0,33 dB. En esas mezclas la separación de voces es poco fiable.
- Se corrigió la pérdida de contenido en contrafase del analizador. La prueba con canales opuestos a 750 Hz arrojó -7,959 dBFS en la entrada y -13,979 en salida y diferencia. Una senoide pura de red dejó de producir falsas mesetas en las cuatro tasas principales.
- En la combinación de defectos, el orden recomendado fue el mejor de los cuatro en las dos lecturas. En el canto, tratar primero la sala obtuvo +1,933 dB y el orden sugerido +1,925 dB. La diferencia pequeña no permite recomendar un único orden universal.

## Interfaz, privacidad y revisión estática

`Tests/Editor.cpp` abre una vista nativa desde el PE. Verifica controles, gestos agrupados, menús, modo sencillo y avanzado, dos bancos, mezcla, cadena, bandas, temas, cambio de idioma, escalado al 150 %, tamaño mínimo y reapertura. `Tests/LibraryUI.h` se ejecutó en un perfil temporal vacío. Guardó, renombró, duplicó, exportó, importó y borró únicamente sus propios ajustes. `Tests/editor_signal.py` generó ocho segundos de voz con ruido y zumbido. El autoanálisis de cuatro segundos detectó 60 Hz y dejó el sonido intacto hasta Aplicar. Se guardaron 20 capturas, 15 se incluyen en [Images](Documentation/Images).

El [registro del runtime](Documentation/Evidence/Runtime.txt) identifica las DLL importadas, los hashes y el ensayo de red. Una traza Linux de ocho segundos de la cadena completa con strace registró cero llamadas de red. Se verificó la ausencia de DLL de red y runtimes neuronales externos en la tabla de importación del PE. El DAW y sus propias conexiones quedan fuera del ensayo.

Cppcheck 2.17.1 en modo exhaustivo, perfil Win64 y categorías warning, performance y portability no señaló código propio. Se conservan 57 avisos de cabeceras del SDK, 56 de miembros heredados repetidos e ID estáticos y uno del contador de referencias al asignar FObject. No se modificó el SDK para silenciarlos. El flujo manual pasó actionlint 1.7.12. No se ejecutó en GitHub. Este control no equivale a una auditoría de seguridad independiente.

Los comandos figuran en [Build.md](Documentation/Build.md). Las mediciones por modo se publican en [PERFORMANCE.md](PERFORMANCE.md). La escucha crítica con grabaciones nuevas continúa pendiente.

La comprobación autónoma `Check-VST3.cmd` terminó **PASS 4/4** en la extracción de ensayo bajo Wine. El registro reproducible está en [Windows-Check](Documentation/Evidence/Windows-Check.txt). El informe contiene las mismas baterías de host, bus auxiliar y validador que se ejecutaron por separado.
