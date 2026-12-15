# Manual de usuario

## Primera limpieza de voz

![Vista Sencillo con una voz de prueba y zumbido. El gráfico representa el audio procesado en el host.](Images/simple-es.png)

### Empieza por una frase que conozcas

Inserta NeoVox Pro como efecto en la pista de voz. Repite una frase con consonantes, una vocal larga y una pausa. Escucha primero a un nivel cómodo. Conserva una copia del audio original.

- Elige **Clean Vocals**. Activa solo Reducción de ruido, con intensidad del 62 % y calidad Balanced.
- Baja la intensidad hasta que el ruido vuelva a resultar molesto. Súbela poco a poco. Comprueba el final de las palabras, las eses y la respiración.
- Si queda una cola de sala, enciende **Reverberación** y prueba con poca intensidad. Para acompañamiento mezclado, prueba **Aislamiento vocal**.
- Alterna **Omitir** e **Igualar** para comparar con un nivel similar. Si la voz pierde naturalidad, reduce la mezcla global o la del módulo responsable.

> Esta versión de evaluación funciona localmente. Los modelos y los ajustes de fábrica están integrados. Basta un host VST3 x64 compatible. El DAW y la interfaz de audio añaden su propio retardo.

## Instalación en Windows y FL Studio

### Elige un único método

**ZIP de Windows.** Cierra el DAW, extrae el ZIP y copia la carpeta completa `NeoVox Pro.vst3` dentro de `C:\Program Files\Common Files\VST3\`. Debe quedar una única carpeta con ese nombre y una subcarpeta Contents. Conserva el descriptor y los avisos que hay en Resources.

**Instalador opcional.** El archivo `NeoVox-Pro-Setup-x64.exe` pide confirmación y valida los archivos. Con permisos ordinarios propone `%LOCALAPPDATA%\Programs\Common\VST3`. Si lo ejecutas como administrador propone la carpeta común de 64 bits. Lee la ruta mostrada antes de confirmar. Algunos hosts solo buscan en la carpeta común.

> Los ejecutables no llevan firma digital. Verifica la procedencia y compara el SHA-256 con el inventario entregado. En PowerShell puedes usar `Get-FileHash .\NeoVox-Pro-Setup-x64.exe -Algorithm SHA256`. Mantén activas las protecciones de Windows.

### Haz que FL Studio lo encuentre

1. Abre FL Studio de 64 bits. En **Options > Manage plugins**, comprueba que la carpeta VST3 aparece entre las rutas de búsqueda.

2. Pulsa **Find installed plugins**. Tras el escaneo busca **NeoVox Pro**. Puedes marcarlo como favorito para tenerlo a mano.

3. Abre el mezclador, selecciona el canal de voz y elige NeoVox Pro en una ranura de efectos. Comprueba que se muevan los medidores de entrada y salida durante la reproducción.

4. Si no aparece, comprueba la arquitectura de 64 bits, la ruta y que no hayas copiado solo el archivo interno. Cierra el host, elimina la duplicidad de rutas de instalación y repite el escaneo con la opción de volver a comprobar plugins si está disponible.

### Actualizar, retirar o volver a la versión anterior

Guarda el proyecto y cierra todos los hosts. Mueve la carpeta anterior fuera de las rutas VST3 antes de instalar otra versión. El instalador conserva cualquier carpeta existente. Para desinstalar basta con retirar el paquete completo y volver a escanear. Tus ajustes personales permanecen en `%LOCALAPPDATA%\NeoVox Pro`. Haz una copia de esa carpeta antes de cambiar de equipo.

Las instrucciones de FL Studio son una guía de uso. La versión se ha ejecutado en un host de pruebas bajo Wine. Sigue pendiente la comprobación en FL Studio y Windows nativos.

## Autoanálisis y revisión

![Cuatro segundos de una lectura con ruido añadido. Se detectó una componente de red a 60 Hz.](Images/suggestions-es.png)

### Cómo obtener una recomendación

Pulsa **Autoanálisis** y reproduce cuatro segundos de la entrada. Incluye una pausa corta para que el analizador tenga una muestra del fondo. La ventana debe estar abierta. Si detienes el transporte y el host deja de enviar bloques, la captura esperará más audio.

Las cifras resumen la presencia de voz, el suelo de ruido, la frecuencia de red, la cola de sala, el viento, los recortes, los clics y los cambios de ambiente. La fila inferior estima el ruido en las seis bandas. Una confianza baja o una captura interrumpida aconsejan repetir el análisis.

**Aplicar** activa los módulos sugeridos, quita su omisión y fija las intensidades mostradas. Zumbido y Reparar recorte pasan a detección automática si aparecen en la propuesta. **Cerrar** descarta la propuesta. **Cancelar** interrumpe una captura. Deshacer revierte la aplicación en una acción.

> La revisión muestra ajustes antes de aplicarlos. Para escucharlos frente al original, copia A en B y aplícalos en B. Evita aplicar cambios mientras el DAW escribe automatización.

## Cadena y controles

![Vista Avanzado. La fila resaltada determina qué controles aparecen bajo las bandas.](Images/advanced-es.png)

### Ajusta sin perder la referencia

Pulsa el icono de encendido para activar o desactivar una etapa. Selecciona su fila para editarla. **Omitir** permite comparar dejando el ajuste preparado. Los segmentos iluminados muestran cuánto cambia la señal en esa etapa. Cambiar entre Sencillo y Avanzado conserva el sonido.

- Arrastra una fila para cambiar el orden. La flecha superior de la cadena recupera el orden recomendado.
- Arrastra el dial hacia arriba o el deslizador hacia la derecha para subir el valor. La rueda también lo modifica. Mantén **Mayús** para afinar y haz doble clic para recuperar el valor inicial.
- La intensidad regula la corrección. La mezcla de cada etapa combina su entrada y su resultado. La mezcla global combina la cadena completa con la entrada compensada en tiempo.
- El nivel de salida se aplica después de la mezcla. A mezcla global cero deja el nivel en 0 dB si buscas una referencia exacta. La omisión general lleva el nivel a unidad.

> Para una primera pasada, repara recortes e impulsos antes de limpiar el fondo. Cambia el orden si una etapa está reaccionando a los artefactos de otra.

## Ruido, sala y aislamiento

### Reducción de ruido · Denoise

Usa una red neuronal sobre tramas de audio. Balanced y Ultra emplean DeepFilterNet 3. Eco y Live utilizan una red causal pequeña. El resultado depende del tipo de ruido y de la señal que comparte sus frecuencias.

| Control | Qué escuchar al ajustarlo |
|---|---|
| Intensidad | Empieza con 30 a 60 % en voces expuestas. Sube durante las pausas y vuelve a comprobar las sílabas débiles. |
| Sensibilidad | Un valor alto aplica más reducción a las zonas dudosas. Baja si aparecen texturas metálicas. |
| Conservar voz | Da más peso a la señal que el motor reconoce como vocal. Puede dejar parte del ruido. |
| Suavizado | Reduce las oscilaciones rápidas de la máscara. Un exceso puede retrasar la limpieza de los finales. |
| Suelo de ruido | Entre -90 y -24 dB. Refuerza la corrección en componentes débiles. Si está demasiado alto se pueden perder detalles. |

### Reverberación · DeReverb

Usa predicción espectral retardada y una estimación del decaimiento de la sala. Prueba primero entre 20 y 40 %. Ajusta **Decaimiento** entre 120 y 1800 ms para aproximarte a la cola presente. Sube la conservación si las vocales sostenidas se acortan. Las reflexiones muy cercanas al sonido directo son difíciles de distinguir.

### Aislamiento vocal · Voice Isolation

Combina evidencia neuronal, armónicos y dirección estéreo. La sensibilidad cambia qué componentes se consideran vocales. Sube la conservación para retener más timbre y comprueba la señal en mono y estéreo. El canto sostenido y los instrumentos afinados pueden compartir armónicos. Una segunda persona puede permanecer en la mezcla.

> Si usas a la vez reducción de ruido y aislamiento, empieza con menos intensidad en cada uno. Una parte de la estimación es compartida y la corrección se acumula.

## Reparaciones especializadas

### Recortes, clics y red eléctrica

**Reparar recorte · DeClip.** Detecta mesetas de recorte digital y reconstruye secciones breves a partir de sus bordes y curvatura. En Manual sitúa el umbral cerca del nivel recortado, entre -36 y 0 dB. Escucha con margen de nivel. La saturación de cinta, amplificador y distorsión artística responden de otra forma. Los picos perdidos se estiman.

**Quitar clics · DeClick.** Ajusta la sensibilidad y la duración máxima entre 0,05 y 3 ms. Acorta la duración si se suavizan golpes de batería, ataques de guitarra o consonantes. La reparación interpola los impulsos detectados. Los chasquidos bucales largos pueden quedar intactos.

**Zumbido · DeHum.** Auto sigue pequeñas derivas alrededor de 50 o 60 Hz. Para una red conocida usa el valor fijo. En Manual selecciona de 35 a 180 Hz. Ajusta de 1 a 10 componentes contando la fundamental y un ancho de 0,4 a 10 Hz. Empieza por el ancho más estrecho que controle el problema y comprueba las notas graves.

### Aire, respiraciones y filtraciones

**Viento · DeWind.** Detecta turbulencias de baja frecuencia y ajusta la atenuación dinámicamente. Aumenta la sensibilidad en ráfagas. Sube Conservar graves para proteger voces profundas y revisa las oclusivas.

**Respiraciones · DeBreath.** Busca subidas de aire sobre el fondo de las pausas. Compara con una frase anterior. Prueba con intensidad baja y escucha las eses, efes y entradas suaves. Si se atenúan palabras, baja la sensibilidad. Ataque de 5 a 170 ms y recuperación de 15 a 500 ms.

**Filtraciones · DeBleed.** Sin referencia estima batería, graves y fondo persistente. En Balanced y Ultra también utiliza evidencia neuronal. Para cancelar un instrumento concreto, activa el bus auxiliar VST3 del efecto y envía la pista del instrumento de forma sincronizada, sin devolverle la salida del plugin. Admite una o dos entradas auxiliares de audio.

> La referencia debe parecerse a lo que llega al micrófono. Si también contiene voz, puede reducirla. Un instrumento sin relación temporal con la filtración no es una referencia útil. La asignación del bus depende del host.

## Seis bandas y vistas del espectro

![Vista Dividida con la entrada y la salida sincronizadas. La señal procede del host de pruebas.](Images/split-es.png)

### Protege una región

Pulsa **B1** a **B6** para activar la reducción de una banda. Una banda inactiva conserva su contenido frente a los módulos espectrales. Usa **S** para escuchar una o varias bandas. Deja la mezcla global al 100 % al escuchar en solo y quita los solos antes de exportar.

Arrastra los cruces de **100, 300, 1000, 3000 y 8000 Hz** en Espectro. Las transiciones se solapan y se limitan según la frecuencia de muestreo. La flecha del gráfico recupera los cruces y bandas de fábrica.

Reduce la intensidad de B6 para conservar el brillo de la voz. La cifra en dB indica reducción medida antes de la mezcla y el nivel globales. La acción por banda controla Denoise, DeReverb, Aislamiento, Viento, Filtraciones y Respiraciones. Las reparaciones temporales y los filtros de zumbido mantienen su propia acción.

> Si el sonido cambia al escuchar en solo, revisa las bandas iluminadas y la mezcla seca. Solo es una escucha de regiones de frecuencia y queda guardado en el ajuste.

## Analizador e historial

![La vista Diferencia muestra el residuo de restar la salida a la entrada compensada.](Images/difference-es.png)

- **Espectro** representa la frecuencia en escala logarítmica y el nivel en dBFS. Pulsa las etiquetas para alternar las curvas de entrada, salida y diferencia.
- **Espectrograma** muestra el historial de entrada o de salida. **Dividida** compara los dos historiales con el mismo reloj. La intensidad del color indica el nivel.
- **Diferencia** incluye todo cambio de amplitud o fase, incluida la ganancia de salida. Puede contener voz útil. Los canales se combinan por potencia para evitar que una señal en contrafase desaparezca del gráfico.
- El icono de ajustes del analizador permite elegir FFT de 1024 a 8192 puntos, cuatro niveles de suavizado, 15, 24 o 30 actualizaciones por segundo, tres rangos y 3, 6, 12 o 24 segundos de historial.

> Pausar congela la imagen mientras continúa el audio. Cerrar el editor suspende el flujo para la visualización y descarta el historial. Los controles del analizador no cambian la resolución del procesador de audio.

## Presets de fábrica

Pulsa el nombre del ajuste para abrir la biblioteca. Las flechas adyacentes recorren los 16 ajustes de fábrica. Son puntos de partida probados con mezclas concretas. Comprueba la voz aislada y dentro de la canción.

| Ajuste | Modo | Objetivo |
|---|---|---|
| Clean Vocals | Balanced | Una sola etapa para ruido de fondo moderado. |
| Studio Vocals | Ultra | Corrección ligera de clics, sala y respiración en canto expuesto. |
| Rock Vocals | Balanced | Zumbido y guitarra filtrada con agudos protegidos. |
| Metal Vocals | Ultra | Ataques breves y filtración de batería, con reducción de aire moderada. |
| Podcast Clean | Balanced | Clics, ruido, sala y respiración en locución. |
| Streaming Voice | Live | Red eléctrica y fondo continuo con respuesta rápida. |
| Gaming Microphone | Eco | Ventilador, aire y pequeños impulsos. |
| Noisy Room | Balanced | Fondo intenso y sala con apoyo de aislamiento. |
| Bedroom DeReverb | Ultra | Cola de habitación estimada en 740 ms. |
| Live Vocals | Live | Ráfagas y filtraciones con graves protegidos. |
| Instrument Bleed Removal | Balanced | Filtración instrumental. Prueba una referencia auxiliar. |
| Wind Reduction | Balanced | Ráfagas graves y una reducción de ruido ligera. |
| Electrical Hum Removal | Eco | Seguimiento de red con siete componentes. |
| Clipped Audio Repair | Ultra | Reconstrucción de recortes sin otras etapas. |
| Natural Voice | Balanced | Corrección suave y mezcla parcial para retener el timbre. |
| Maximum Restoration | Ultra | Nueve etapas al 87 % de mezcla global. Revisa los artefactos. |

> Restaurar ajuste de fábrica recupera Clean Vocals en el banco activo. Las configuraciones de fábrica están integradas y tus archivos personales se conservan.

## Comparar, guardar y personalizar

### Compara dos versiones

1. Prepara la versión base en **A**. Pulsa **A → B** para copiarla al otro banco. La flecha indica el destino y sustituye su configuración. Para copiar en sentido contrario, selecciona **B**.

2. Selecciona B y modifica la limpieza. Cada banco mantiene sus módulos, orden, cruces, solos, mezclas, nivel y calidad. Alterna A y B con el mismo fragmento. Si cambias de calidad espera a que el host actualice el retardo.

3. Activa **Igualar** en ambos bancos para aproximar el nivel RMS de la rama procesada al de la entrada. La corrección está limitada aproximadamente a ±6 dB. Deja margen para picos y vuelve a comprobar el nivel en la mezcla final.

### Biblioteca local y proyectos

El menú de presets permite **Guardar como**, **Renombrar**, **Duplicar**, **Eliminar**, **Importar** y **Exportar**. Escribe un nombre nuevo y confirma con Intro. Esc cancela. Para importar o exportar utiliza archivos `.nvx` de NeoVox Pro. Los ajustes individuales contienen el sonido del banco activo. El estado guardado por el host incluye los dos bancos, la selección y la interfaz.

- La carpeta personal es `%LOCALAPPDATA%\NeoVox Pro\Presets`. Admite hasta 256 entradas. Evita nombres reservados de Windows, espacios extremos y nombres largos. Un archivo importado no puede superar 8192 bytes y debe superar la comprobación de formato.
- Las flechas de **Deshacer** y **Rehacer** conservan hasta 64 cambios de sonido. Un arrastre cuenta una vez. La automatización del host tiene prioridad. Las operaciones de archivos se gestionan por separado.
- El engranaje permite elegir **Español** o **English** y los temas **Neo Dark, Midnight, Violet, Graphite** y **Light**. Cambiar de tema o de vista conserva el sonido.

### Tamaño de ventana

Si el host permite el cambio de tamaño, arrastra la esquina inferior derecha o elige una escala del menú. El mínimo nominal es 840 × 560. Hay límites de proporción, escala y tamaño físico. Los ajustes visuales se conservan al cerrar el editor si Windows permite escribir en la carpeta local.

## Calidad, latencia y medidores

**Balanced** es la opción inicial. El retardo permanece fijo para toda la cadena con el modo y la frecuencia activos. Así, activar, omitir o reordenar una etapa no requiere que el host vuelva a alinear la pista.

| Modo | 44,1 kHz | 48 kHz | 88,2 kHz | 96 kHz |
|---|---|---|---|---|
| Eco | 768 | 768 | 1536 | 1536 |
| Balanced | 2205 | 2400 | 4410 | 4800 |
| Ultra | 2205 | 2400 | 4410 | 4800 |
| Live | 384 | 384 | 768 | 768 |

Cifras en muestras. Eco equivale a 16 o 17,41 ms. Balanced y Ultra a 50 ms. Live a 8 u 8,71 ms. La latencia de ida y vuelta incluye además conversores, búferes, host y otros efectos.

- **Eco** usa la red causal compacta y una ventana mayor que Live. Empieza aquí si necesitas varias instancias.
- **Balanced** usa el modelo completo con guía vocal compartida. Es un punto de partida para edición y mezcla.
- **Ultra** evalúa dos rutas en estéreo y amplía la predicción de sala. Consume más recursos y puede preferirse en exportación.
- **Live** acorta la ventana y usa la red compacta. El detalle espectral es menor. Reduce las etapas activas si el sistema no cumple el plazo del bloque.

### Lee el pie del editor

**DSP** estima cuánto tiempo del bloque consume el procesamiento y muestra el último tiempo en ms. La RAM del host es memoria residente del proceso. Pasa el puntero sobre la lectura para consultar los tamaños estimados del motor y los pesos compartidos. El pie también muestra frecuencia, muestras por bloque y retardo del modo activo.

> El selector de calidad pide al host que reactive el plugin. Mientras haya un cambio pendiente, fíate del modo que indica el pie. Detén el transporte y vuelve a activar la instancia si el DAW no ha actualizado el retardo. La calidad se guarda en el proyecto y se excluye de la automatización.

## Comprobar el resultado

### Haz una escucha de control

Alterna A/B y omisión en una pausa, una vocal fuerte, una consonante y una nota larga. Compara a un volumen similar. Comprueba primero la pista sola y después dentro de la mezcla. Guarda el proyecto con otro nombre, ciérralo, ábrelo y comprueba la restauración de ambos bancos antes de reemplazar una sesión de trabajo.

| Si observas | Prueba lo siguiente |
|---|---|
| Voz metálica o apagada | Baja la intensidad o sensibilidad. Aumenta la conservación de voz y reduce la acción en B5 y B6. |
| Restos de música | Ajusta Aislamiento vocal y escucha en mono. Si tienes la pista original, usa Filtraciones con referencia. |
| No se oye toda la voz | Quita los solos y revisa la mezcla global, la cadena, las omisiones y el envío auxiliar. |
| Salida muy alta | Baja Nivel, desactiva Igualar y deja margen. La salida global no incorpora un limitador de picos verdaderos. |
| Clics al reproducir | Prueba Eco, un búfer mayor o menos instancias. Cierra la vista para separar el coste gráfico. Comprueba un render offline. |
| Ajuste rechazado | Comprueba nombre, formato, espacio y permisos. Conserva el original y vuelve a exportar desde la instalación de origen. |

### Comprueba la copia extraída

En el ZIP de Windows, abre **Check-VST3.cmd** desde una carpeta con permiso de escritura. El script comprueba el descriptor, el audio, el estado, el bus auxiliar y el validador de Steinberg. Verás **PASS 4/4** si las cuatro etapas se completan. El informe local puede contener rutas de archivos. Revísalo antes de compartirlo. Esta prueba no abre FL Studio ni modifica la instalación.

### Material de comprobación

El archivo WAV contiene referencias limpias, versiones degradadas, salida compensada, diferencia y algunas referencias auxiliares en PCM de 24 bits a 48 kHz. Compara dentro de una misma carpeta porque los niveles se han ajustado por grupo. El banco de pruebas opcional guarda un CSV local. No envía datos.

La captura de voz de este manual usa una lectura de Heather Barnett, LibriSpeech 198-209-0000, CC BY 4.0, con ruido y zumbido añadidos. Los créditos completos se encuentran en Tests/Audio/ATTRIBUTION.txt. Se usó un host de pruebas Windows x64 bajo Wine. Consulta TEST_RESULTS.md, PERFORMANCE.md y KNOWN_ISSUES.md para distinguir los ensayos automáticos de las comprobaciones pendientes.
