# Arquitectura prevista

El adaptador VST3 traduce buses, automatización y estado a un motor portátil. Las pruebas deben poder invocar ese mismo motor directamente. El modelo neuronal será inmutable y estará integrado en el binario. El análisis visual vivirá fuera del callback. Una única línea temporal determinará la latencia de salida y la mezcla seca.

## Componente y tiempo real

El componente combinado de Steinberg es local al proceso. El bus principal admite mono y estéreo, y hay un segundo bus de referencia opcional. Se traducen muestras de 32/64 bits a un núcleo de coma flotante simple. Los valores publicados son atómicos. Si la interfaz sustituye un banco completo, el hilo de audio conserva el bloque previo hasta leer una generación coherente, sin esperar. Los eventos del DAW se consumen por desplazamiento y la cadena se representa como una sola permutación de Lehmer. La calidad solicita kLatencyChanged y se activa durante la reconfiguración del host.

El núcleo prepara el estado fuera de process. Usa tramas solapadas al 50 % con ventana de Vorbis y mezcla seca retardada. El total causal equivale a la longitud de trama más dos saltos para modelos con anticipación. La cola gráfica SPSC no puede bloquear al productor. Session guarda los dos bancos y preferencias, mientras que los archivos de preset solo contienen la configuración sonora. Los paquetes NVX1 son little-endian, con cabecera, versión, longitud, CRC y registros por ID, máximo 8192 bytes.

El editor consume pares de muestras secas y húmedas alineadas. Calcula la FFT y resta los espectros complejos antes de convertir la diferencia a decibelios. El espectrograma circular guarda hasta 720 columnas por 192 frecuencias en tres canales de 8 bits. Una petición de análisis guarda cuatro segundos solo en RAM, con pausa visual independiente. Las recomendaciones son heurísticas y la confianza no representa probabilidad estadística calibrada.
