# Arquitectura · NeoVox Pro 0.9.2

El producto es un efecto de restauración VST3 x64. La interfaz Win32, el adaptador VST3 y el procesador de señal comparten el proceso del DAW. El ejecutable de pruebas puede llamar al motor directamente o cargar el módulo por su fábrica VST3.

```text
Host VST3   audio mono / estéreo   +   referencia opcional mono / estéreo
                    |                                  |
               Plugin / Process                    referencia
                    |                                  |
      DSP / Engine  +-- entrada seca retardada         |
                    +-- historial de muestras ---------+
                            |              |
                   Neural / Speech         |
                            +------ DSP / Chain
                                   |   tiempo <-> STFT
                                   |   9 etapas ordenadas
                                   |   6 bandas espectrales
                                   |
                         solapado y suma
                                   |
        entrada alineada ---> mezcla global y nivel ---> host
                    |                              |
                    +-------- cola SPSC -----------+
                                  |
                  Scope / Advisor / vista Win32
```

## Adaptador y parámetros

- `Source/Plugin/Plugin.cpp` deriva de SingleComponentEffect del SDK 3.8.1. La clase es `5FA9E812CC714507BA9BCE6173B8C30D`. La categoría es Fx / Restoration. El componente combinado no marca el indicador de distribución entre procesos.
- Se admite un bus principal de entrada y salida con el mismo formato mono o estéreo. El bus de referencia es opcional, de uno o dos canales. Se respetan los indicadores de silencio, los búferes compartidos y los formatos de host float32 y float64. El cálculo interno es float32, con doble precisión en algunos acumuladores y filtros.
- `Parameters.cpp` define 89 parámetros. El ID 2, Quality, pide reactivación y no se automatiza. Los otros 88 se publican al host como automatizables. Los huecos en la tabla de ID se reservan. Order codifica una permutación completa mediante el código de Lehmer.
- `Process.cpp` divide cada bloque por los desplazamientos de los eventos. Las rampas globales responden por muestra. Las etapas por trama toman una instantánea coherente al iniciar el grupo. La resolución efectiva del control espectral es la del salto de síntesis.
- `ParameterExchange.h` usa palabras atómicas de 64 bits que empaquetan revisión y valor. Una generación protege las sustituciones de bancos. Si una publicación coincide con la lectura, el procesador mantiene el último estado completo. La automatización actualiza únicamente la revisión observada. El hilo de audio nunca espera a la vista.

## Reloj, latencia y mezcla

Engine reserva los estados, líneas de retardo, buffers de FFT y transporte gráfico fuera de `process`. La entrada se valida antes de escribir en el historial. Se controlan valores no finitos y subnormales. La longitud de bloque no tiene que dividir el salto. En estéreo se preservan dos rutas de audio aun cuando la estimación vocal sea compartida.

La ventana de análisis y síntesis es de tipo Vorbis con solapamiento del 50 %. Para una ventana N, el salto H vale N/2. Eco y Live retardan N muestras. Balanced y Ultra retardan 5H, repartidos en una ventana, dos saltos de anticipación del modelo y un salto para repartir el cálculo. El orden, los bypass y los solos no añaden latencia a esa reserva. Se informa al host mediante `getLatencySamples`. La cola declarada es el retardo más una ventana, con seis segundos adicionales si puede resonar el banco de rechazo de DeHum.

Las fases se programan por posición dentro del salto. Las redes profundas utilizan tres fases por canal estimado. Si la longitud lo permite se distribuyen también tres grupos de tres módulos. El algoritmo es síncrono y no depende de la finalización de tareas en segundo plano. Los estados de módulos sin actividad se reinician. Al llegar a señal completamente seca se suspende la cadena y se conserva la alineación. Tras despertar, el motor no aplica una estimación neuronal hasta disponer del contexto correcto.

Chain usa el dominio temporal para DeClip, DeClick y DeHum y la STFT para el resto. Si una reparación sigue a un módulo espectral se invierte la FFT y se regulariza la división cerca de los extremos de la ventana. Cambios frecuentes de dominio añaden trabajo. Cada módulo mezcla su salida completa con la entrada de esa etapa. El solapamiento de tramas suaviza los cambios de ruta. El nivel y la mezcla global se alisan con una constante de 4 ms. Igualar sigue energías de corto plazo y limita la compensación de la rama procesada al intervalo 0,5 a 2.

## Inferencia y módulos

**Denoise.** El conjunto de matrices DFN3 está integrado en una sección de solo lectura o un recurso de Windows. La validación SHA-256 se hace al configurar. Una comprobación CRC32 se efectúa al obtener el recurso. Los recurrentes y búferes son propios de la instancia. Las matrices pequeñas tienen rutas de CPU base y AVX2/FMA, seleccionadas según capacidades. La red reducida de Eco y Live utiliza 16 entradas, dos capas ReLU y salida sigmoide. Los pesos, datos y límites se documentan en [MODEL_REGISTRY.md](MODEL_REGISTRY.md).

En las cuatro frecuencias principales, el modelo profundo calcula su guía en una rejilla de 50 Hz por bin. La señal de audio conserva la frecuencia del proyecto. Se interpolan las estimaciones a la FFT del host. En Balanced se usa la suma media salvo cancelación fuerte, en cuyo caso se usa un canal. Ultra estima ambos canales en estéreo y alinea los pesos energéticos con la trama objetivo. Las etapas que necesitan información vocal comparten ese cálculo.

**DeReverb.** Predicción compleja retardada con adaptación normalizada y estimación de cola difusa. Usa 3, 7 o 12 coeficientes según la calidad. Es procesamiento de señal determinista. **Voice Isolation** combina periodicidad de la guía, evidencia neuronal y una proyección estéreo con histograma de 32 sectores. Una señal única coherente mantiene su dirección, incluido un cambio de lado.

**DeWind y DeBreath.** Detectores independientes de turbulencia grave y de tramos de aire sostenido. Combinan medidas de energía, planitud espectral, periodicidad y envolventes. DeBreath compara la energía de 500 a 3900 Hz con un límite inferior adaptativo durante la pausa. La duración y la textura gobiernan la atenuación. Las fricativas y los ataques de sílaba aceleran la recuperación. En Balanced y Ultra se mide la energía de los dos saltos siguientes disponibles por canal sobre el historial de entrada, sin aumentar la latencia. En Eco y Live se usa solo la trama actual y los estados de tramas previas.

**DeBleed** utiliza una matriz de covarianza compleja regularizada para el bus auxiliar. Sin señal útil de referencia estima filtraciones mediante persistencia, graves, transitorios y posición. En modos profundos se integra evidencia vocal.

**DeHum.** Seguimiento en cuadratura de redes de 50 o 60 Hz y filtros de rechazo estrecho. También admite frecuencia fija y manual. **DeClick** verifica los flancos de impulsos candidatos y utiliza interpolación de Hermite limitada. **DeClip** identifica regiones planas y estima los extremos perdidos bajo restricciones de nivel y forma.

**Bandas.** Las cinco transiciones son complementarias por bin. La cantidad de corrección se interpola entre las dos bandas vecinas. Los solos comparten esa partición y la reducción observada se mide a partir de las potencias antes y después de la cadena. Los filtros y reparaciones temporales tienen sus propios dominios de acción.

## Interfaz, análisis y persistencia

Una cola acotada de productor único y consumidor único une telemetría y editor. Está inactiva al cerrar la vista. Se envían las muestras de ambos canales de entrada compensada y salida. Cuando se llena se pierden muestras de visualización y se registra la interrupción. El audio continúa. Scope calcula FFT, residuos complejos e historial de hasta 720 columnas por 192 celdas y tres vistas de intensidad. Advisor usa cuatro segundos por canal y presenta sugerencias antes de publicarlas.

La vista usa IPlugViewContentScaleSupport, una superficie DIB, dibujo propio y caché de máscaras de texto Win32. La interacción y la detección de controles reutilizan las mismas coordenadas. El catálogo de etiquetas ES/EN vive en `Source/Localization/Strings.h`. La gestión de menús, archivos, gráficos y preferencias se ejecuta en el hilo de interfaz.

Cada estado NVX1 incluye versión, longitud, CRC32 y pares ID/valor en little-endian. Se valida en una copia temporal antes de sustituir la sesión. Los presets contienen un banco. Los proyectos contienen ambos bancos, el activo y las preferencias de ventana. Límite de 8192 bytes por archivo. Las revisiones compatibles pueden completar campos ausentes con valores iniciales. Se rechazan versiones desconocidas, tipos erróneos, claves no válidas o repetidas y valores no finitos o fuera de rango. El historial de 64 gestos conserva los cambios manuales y respeta las actualizaciones del host.
