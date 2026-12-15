# Rendimiento y latencia · 0.9.1

**Entorno medido.** Xeon Platinum 8573C virtualizado, cuota de dos CPU y 8 GiB. Debian 13, Wine 10 x64 y binarios Release de MinGW-w64. La detección seleccionó AVX2 y FMA. Los resultados corresponden a esta máquina. No hay medición directa del Intel Core i5-10400 ni de FL Studio.

La herramienta de benchmarking en C++ enlaza el mismo motor y los mismos pesos que el VST3. Mide el tiempo transcurrido en llamadas a Engine, sin generar audio, escribir archivos ni dibujar dentro del intervalo cronometrado. El host VST3 y la interfaz tienen costes adicionales. La prueba de cuatro instancias ejecuta las cuatro secuencialmente en un hilo. El porcentaje de bloque representa tiempo de proceso dividido por tiempo de audio disponible. No es el porcentaje de CPU total del sistema.

## Resultado práctico

Para una primera prueba de mezcla, usa **Balanced, 48 kHz y 256 o 512 muestras**. En la segunda corrida con la cadena completa y 256 muestras, la media fue 0,669 ms para 5,333 ms disponibles, el p99 fue 1,533 ms y un bloque llegó a 10,451 ms. Para monitorizar, Live tiene el menor retardo. Prueba la interfaz y el proyecto completos antes de grabar. Ultra en varias instancias y búferes pequeños requiere precaución.

## Latencia medida y declarada

La latencia en muestras se verificó mediante impulso, señal seca alineada y render real con el valor comunicado al host. Cada módulo añade **cero muestras adicionales** al retardo compartido de su perfil. Esto es igual para los nueve módulos activos por separado y para la cadena. También se conserva en bypass. Cambiar la calidad requiere que el host reactive el plugin.

| Modo | 44,1 kHz | 48 kHz | 88,2 kHz | 96 kHz |
|---|---|---|---|---|
| Eco | 768 · 17,41 ms | 768 · 16 ms | 1536 · 17,41 ms | 1536 · 16 ms |
| Balanced | 2205 · 50 ms | 2400 · 50 ms | 4410 · 50 ms | 4800 · 50 ms |
| Ultra | 2205 · 50 ms | 2400 · 50 ms | 4410 · 50 ms | 4800 · 50 ms |
| Live | 384 · 8,71 ms | 384 · 8 ms | 768 · 8,71 ms | 768 · 8 ms |

Live cumple el objetivo de hasta 10 ms **de retardo algorítmico** en estas cuatro tasas. El retardo físico de entrada y salida incluye los búferes de la interfaz, el host y los otros efectos. La cola declarada añade una ventana al retardo y, si DeHum está activo, una reserva de seis segundos para la resonancia de los filtros. La cola indica hasta cuándo puede haber señal, no un tiempo de espera del callback.

## Dos rondas sobre el mismo ejecutable

SHA-256 de `neovox_benchmark.exe`, `efa8d9de9a414473b4fc2942f1d9b71f49b695c824e9f6e832bb5bea5cd0cffd`. Cada ronda tiene 1292 filas y las dos suman **2584 configuraciones medidas, con repeticiones**. Antes de cronometrar se calienta cada caso durante unos 200 ms. El programa usa una señal vocal sintética, ruido y defectos conocidos. Toma percentiles por rango de muestra ordenada. Los ensayos se ejecutan sin esperar al reloj de una tarjeta de sonido.

- Ronda A, 10 s por caso estándar y multinstancia, 4 s por caso de matriz, 5 s en mono y telemetría. Hubo actividad ocasional de preparación de archivos en la VM.
- Ronda B, 15 s por caso estándar y multinstancia, 6 s por caso de matriz, 5 s en mono y telemetría. Sin compilaciones ni validadores simultáneos. Aunque algunas medias bajaron, la dispersión y muchos picos aumentaron. Se conservan ambas rondas. No se puede separar todo el tiempo de cálculo del tiempo de espera del planificador virtual.

### Cadena completa, estéreo, 48 kHz y 256 muestras

Se aplica Maximum Restoration, con referencia y sus nueve módulos, sustituyendo el modo de calidad en cada fila. Tiempos en milisegundos. La columna de plazo cuenta bloques que excedieron el tiempo disponible.

| Ronda | Perfil | Media | p95 | p99 | Máximo | Plazo excedido | Tiempo de bloque | Veces tiempo real |
|---|---|---|---|---|---|---|---|---|
| A | Eco | 0,253 | 0,478 | 0,868 | 4,648 | 0 / 1875 | 4,75 % | 21,05 |
| A | Balanced | 0,678 | 1,078 | 1,362 | 4,265 | 0 / 1875 | 12,71 % | 7,87 |
| A | Ultra | 1,074 | 1,426 | 1,788 | 3,454 | 0 / 1875 | 20,14 % | 4,96 |
| A | Live | 0,236 | 0,405 | 0,585 | 2,313 | 0 / 1875 | 4,43 % | 22,55 |
| B | Eco | 0,266 | 0,584 | 0,854 | 1,978 | 0 / 2813 | 4,98 % | 20,07 |
| B | Balanced | 0,669 | 1,064 | 1,533 | 10,451 | 1 / 2813 | 12,54 % | 7,97 |
| B | Ultra | 1,448 | 3,301 | 4,563 | 11,788 | 12 / 2813 | 27,16 % | 3,68 |
| B | Live | 0,232 | 0,504 | 1,082 | 2,825 | 0 / 2813 | 4,35 % | 22,98 |

El factor RTF es la media en segundos de cálculo por segundo de audio. Su inverso indica cuántas veces tiempo real se procesó la señal en promedio. El inverso no permite prometer un número seguro de instancias.

### Tiempo medio por bloque y módulo, en microsegundos

Ronda B, mismas condiciones salvo el caso indicado. Se incluye el trabajo fijo del motor. El coste de los módulos aislados no es aditivo porque comparten transformadas, guía vocal y red.

| Caso | Eco | Balanced | Ultra | Live |
|---|---|---|---|---|
| DeClip | 18 | 17 | 16 | 20 |
| DeClick | 11 | 9 | 8 | 8 |
| DeHum | 37 | 36 | 38 | 34 |
| DeWind | 33 | 35 | 28 | 19 |
| Denoise | 110 | 593 | 1146 | 104 |
| DeReverb | 47 | 92 | 129 | 49 |
| Voice Isolation | 126 | 744 | 1252 | 122 |
| DeBleed sin referencia | 38 | 757 | 1203 | 28 |
| DeBleed con referencia | 77 | 117 | 108 | 61 |
| DeBreath | 30 | 47 | 52 | 23 |
| Denoise, sala y aislamiento | 167 | 682 | 1222 | 159 |
| Cadena completa | 266 | 669 | 1448 | 232 |
| Sin módulos | 6 | 5 | 4 | 5 |
| Bypass general | 4 | 5 | 4 | 4 |

La columna `profile_model` de los CSV identifica la red del modo. Una etapa que no la necesita no ejecuta inferencia. Se comprueba la suspensión con `Tests/Realtime.cpp`. Eco ofrece una ventana más larga que Live y mejor detalle de frecuencia. En varias mediciones Live fue también más ligero. Ultra evalúa dos recorridos de DFN3 únicamente en estéreo.

### Plazos en la matriz completa

14 rutas × 4 perfiles × 4 frecuencias de muestreo × 5 tamaños de bloque. Cada fila de la tabla agrega 224 configuraciones por ronda. Los bloques de un tamaño dado a distintas frecuencias tienen distinto tiempo disponible. P99 fuera significa que más de un uno por ciento aproximadamente de las llamadas superó el presupuesto en esa configuración.

| Búfer | A, plazos excedidos / total | A, configuraciones con p99 fuera | B, plazos excedidos / total | B, configuraciones con p99 fuera |
|---|---|---|---|---|
| 64 | 1260 / 967120 | 6 | 6449 / 1450624 | 28 |
| 128 | 159 / 483616 | 0 | 2306 / 725368 | 16 |
| 256 | 117 / 241864 | 1 | 208 / 362712 | 0 |
| 512 | 20 / 120960 | 0 | 20 / 181384 | 0 |
| 1024 | 34 / 60536 | 5 | 10 / 90776 | 0 |
| Total | 1590 / 1874096 | 12 | 8993 / 2810864 | 44 |

En la ronda B, 8755 de 8993 plazos excedidos se concentraron en 64 y 128 muestras. Una demora en este banco de medida indica riesgo. Al no haber salida física de audio, se desconoce cuántas hubieran causado chasquidos en un DAW. Para evaluar el i5-10400 conviene conservar también una exportación offline y el contador de interrupciones de la interfaz.

### Cuatro instancias de Denoise en serie

Estéreo, 48 kHz y 256 muestras. Cada llamada del cronómetro abarca las cuatro instancias independientes con su propia memoria y entradas equivalentes. El tiempo no incluye gestión multihilo del DAW.

| Modo | A, media y plazos excedidos | B, media | B, p99 | B, máximo | B, plazos excedidos |
|---|---|---|---|---|---|
| Eco | 0,415 ms · 0 | 0,436 ms | 1,465 ms | 3,463 ms | 0 / 2813 |
| Balanced | 1,952 ms · 9 | 2,556 ms | 9,142 ms | 14,465 ms | 197 / 2813 |
| Ultra | 3,485 ms · 46 | 5,121 ms | 11,456 ms | 86,893 ms | 1040 / 2813 |
| Live | 0,389 ms · 0 | 0,474 ms | 1,999 ms | 6,957 ms | 1 / 2813 |

No se recomienda inferir capacidad para cuatro instancias de Ultra en tiempo real a partir del promedio.

## Memoria y visualización

En la ronda estándar, el proceso de medición bajo Wine señaló aproximadamente 19,18 a 19,22 MiB de memoria residente. Cuatro instancias de Denoise ocuparon aproximadamente 27,82 a 28,04 MiB para todo el proceso. Estos son valores de conjunto residente al muestrear, no máximos garantizados de un DAW.

El tamaño estimado del motor estéreo a 48 kHz es de 3.060.732 bytes en Eco y 3.069.888 en los otros perfiles. Incluye la cola gráfica y los datos de transformación reservados. La sección de pesos DFN3 contiene 8.537.632 bytes de solo lectura compartidos por las instancias del módulo. Los 721 parámetros pequeños se compilan en el programa. Las ventanas, estructuras del host y cachés del sistema quedan fuera de la estimación del motor. El indicador RAM host muestra el proceso completo.

El tiempo gráfico se midió por separado capturando la vista Win32. La captura sencilla de referencia tardó 11,30 ms en inglés y 10,79 ms en español. Son tiempos de WM_PRINTCLIENT bajo Wine. Los CSV meters incluyen la transferencia de muestras para análisis y excluyen el dibujo. La visualización se puede pausar y la transferencia se detiene al cerrar el editor.

## Optimización y reproducción

La distribución del cálculo profundo ocupa un salto adicional de 10 ms. En la comparación histórica de seis segundos a 48 kHz y bloques de 64, Ultra pasó de 600 a 0 plazos excedidos de 4500 y bajó el p99 de 2225,5 a 405,3 µs. A 96 kHz pasó de 600 a 8 de 9000. Las dos rondas de la tabla muestran por qué esa mejora puntual no debe extrapolarse a todos los equipos. Registros [antes](Documentation/Evidence/Scheduling-before.csv) y [después](Documentation/Evidence/Scheduling-after.csv).

En Windows, extrae el ZIP completo y abre `Benchmark\Run-Benchmark.cmd`. El informe de 56 filas se guarda en la carpeta de usuario. Para ampliar el ensayo, abre un terminal en Benchmark. Los comandos siguientes usan la herramienta incluida y escriben CSV con coma y punto decimal.

```powershell
.\neovox_benchmark.exe --seconds 15 > standard.csv
.\neovox_benchmark.exe --full --seconds 6 > full.csv
.\neovox_benchmark.exe --case Denoise --instances 4 --seconds 15 > multi.csv
.\neovox_benchmark.exe --display --seconds 5 > meters.csv
.\neovox_benchmark.exe --channels 1 --seconds 5 > mono.csv
.\neovox_benchmark.exe --profile Live --case chain --rate 48000 --block 64 --seconds 60 > live.csv
```

| Serie | Estándar | Todas las rutas | Cuatro instancias | Transferencia | Mono |
|---|---|---|---|---|---|
| A | [CSV](Documentation/Evidence/Bench-A-standard.csv) | [CSV](Documentation/Evidence/Bench-A-full.csv) | [CSV](Documentation/Evidence/Bench-A-multi.csv) | [CSV](Documentation/Evidence/Bench-A-meters.csv) | [CSV](Documentation/Evidence/Bench-A-mono.csv) |
| B | [CSV](Documentation/Evidence/Bench-B-standard.csv) | [CSV](Documentation/Evidence/Bench-B-full.csv) | [CSV](Documentation/Evidence/Bench-B-multi.csv) | [CSV](Documentation/Evidence/Bench-B-meters.csv) | [CSV](Documentation/Evidence/Bench-B-mono.csv) |
