# Límites conocidos · 0.9.2

## Antes de usar en producción

- **Windows y DAW.** El PE32+ x64 se ejecutó en Wine 10 con un host de integración, Steinberg validator y pluginval. Falta una sesión nativa con Windows 10 y 11, FL Studio y otro DAW VST3. Los comportamientos de escaneo por usuario, asignación de sidechain, DPI entre monitores, reapertura del proyecto y compensación de retardo de esos hosts no se han certificado.
- **Rendimiento.** Se midieron plazos excedidos en la máquina virtual, concentrados en 64 y 128 muestras en la segunda ronda. Cuatro recorridos Ultra en serie no mantuvieron el plazo de forma fiable. No hay evidencia en un i5-10400 ni de monitorización física a menos de 10 ms. [Datos y comandos](PERFORMANCE.md).
- **Firma y distribución.** El módulo, las herramientas y el instalador no llevan Authenticode. El SHA-256 comprueba integridad frente al inventario facilitado y no certifica por sí solo la identidad del editor. El código fuente se entrega mediante GitHub. No se ejecutó GitHub Actions. La compilación MSVC queda pendiente.
- **Alcance de seguridad.** Los sanitizadores cubrieron el núcleo Linux. No se instrumentó el DAW, el código Win32 ni todas las dependencias externas. Cppcheck mostró 57 avisos en cabeceras del SDK. No existe una auditoría independiente del producto ni una certificación de ausencia de vulnerabilidades.

## Límites de audio

- **Separación.** Voice Isolation combina estimaciones de habla, tono y posición. El canto muy sostenido, un instrumento afinado en la misma región o dos voces superpuestas pueden provocar transferencia o pérdida de contenido. No identifica al cantante ni proporciona stems independientes. Una referencia correlacionada y sincronizada mejora DeBleed. La presencia de voz en esa referencia puede cancelarla.
- **Respiraciones.** En las [94 lecturas reservadas](Documentation/SpeechEvaluation.md), 46 de 102 intervalos marcados alcanzaron 2 dB de atenuación. El 0,31 % de las tramas de fricativas evaluadas perdió al menos 1 dB. Las marcas de fonemas son automáticas. Los cambios fuera de las marcas aumentaron en las pausas. Faltan marcas humanas en canto e idiomas distintos del inglés.
- **Sala.** La atenuación de colas es medible. La sala puede seguir dominando la señal, en especial con reflexiones tempranas. El ensayo VOiCES empleó una respuesta corta de 8 kHz, además de seis pruebas sintéticas. La reverberación no se elimina por completo.
- **Clipping y salida.** DeClip se dirige al recorte digital y reconstruye una estimación. La mezcla de salida, la igualación de nivel y el trim pueden superar 0 dBFS en coma flotante. En la escena de sala más fuerte se midió un pico de 1,154. No hay limitador de picos verdaderos. Deja margen antes de exportar a PCM.
- **Viento y chasquidos.** La cobertura se basa sobre todo en turbulencias e impulsos sintetizados. Hay que ampliar las grabaciones de campo, especialmente viento sostenido, consonantes y clics de boca reales. Los filtros de DeHum afectan a notas que coinciden con la red.
- **Modelos.** DFN3 está orientado al habla. La red rápida es mucho menor y tiene un conjunto de entrenamiento limitado. El motor trabaja en float32 incluso con buses de 64 bits. Fuera de la banda entrenada las máscaras se prolongan. No se evaluó la calidad musical con escucha ciega ni en todas las tasas admitidas por el SDK.

## Operación en el host

- Los tres procesadores de dominio temporal no reciben la máscara multibanda. La mezcla global puede añadir la señal seca completa durante el solo. Ponla al 100 % para escuchar solo el rango seleccionado.
- Los módulos STFT cambian en las fronteras de trama. Quality solicita `kLatencyChanged` y espera la reactivación del host. Se conserva el retardo anterior hasta entonces. Durante la transición comprueba el modo real en el pie del editor.
- La captura de cuatro segundos necesita que el DAW suministre audio con la vista abierta. Si la cola gráfica pierde datos, se reduce la confianza. La herramienta ofrece ajustes para revisar y aplicar. Para comparar de oído hay que usar A/B.
- Los presets NVX1 guardan un banco. Un proyecto VST3 guarda ambos bancos y la interfaz. Los nombres de presets de fábrica y los ID del DAW se mantienen constantes. Los títulos de parámetros expuestos al host están en inglés. No se promete compatibilidad con futuros formatos incompatibles.
- La RAM que señala el medidor del host corresponde al proceso, incluido otro software cargado. La indicación DSP mide una fracción del presupuesto de tiempo de cada bloque. Las pruebas en Wine no sustituyen esa medida durante una sesión nativa.

No se observó ningún fallo crítico reproducible de audio o de carga en las pruebas que pasaron. Esta compilación es de evaluación. Guarda siempre una copia separada de proyectos y grabaciones.
