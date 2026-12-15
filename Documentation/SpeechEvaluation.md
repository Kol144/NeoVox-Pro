# Respiraciones naturales · protocolo independiente

## Fuentes de evaluación

Se seleccionaron 376 locuciones originales de [LibriTTS, OpenSLR 60](https://www.openslr.org/60/), de Heiga Zen y colaboradores, con grabaciones procedentes de LibriVox. La licencia del corpus es [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Se contrastó la ficha con el [inventario de Piper](https://github.com/rhasspy/piper-samples/blob/0a493b1f09c263304635265fb3e7c92748e2a0b5/samples/en/en_US/libritts/high/MODEL_CARD).

La copia de trabajo procede de [LibriVoc, Sun et al.](https://github.com/csun22/LibriVoc-Dataset/tree/5dac316c71470d0c2744f3ba4b9ebd96efe5e4ef). Se usaron exclusivamente las entradas `0 -gt` que identifica `Vocoder.id.rtf` en las dos tablas de etiquetas. La referencia bibliográfica que figura en su sección License no establece condiciones propias para redistribuir la colección de LibriVoc. Se excluyeron los seis tipos de audio generado por vocoder. Solo se evaluaron grabaciones originales, sin entregar grabaciones, modelos ni tablas del proyecto.

Las ventanas de inhalación provienen de los CSV de [Respiro-en](https://github.com/ydqmkkx/Respiro-en/tree/70e01c60c2f582c41092730680f2894ab24d6467), Dong Yang y colaboradores, Interspeech 2024, [artículo](https://arxiv.org/abs/2402.00288). Su repositorio publica una licencia MIT y describe anotación manual de desarrollo y prueba. Se leen únicamente las marcas temporales. Los fonemas proceden de [LibriTTS-R-MFA](https://github.com/unilight/LibriTTS-R-MFA/tree/5e7a5eb8b7ae56503620347e8fd5216e40810356), Apache-2.0, y son alineaciones automáticas con Montreal Forced Aligner. Estas dos referencias corresponden a LibriTTS-R, la edición restaurada. Se contrastan por ID y duración con LibriTTS. Puede haber diferencias acústicas y pequeños desplazamientos. Se conservan los tiempos publicados sin optimizarlos contra la salida.

Los archivos de trabajo se conservan aparte. Las pruebas incluyen únicamente el índice por identificador, hashes y resultados numéricos. Los datos no se usan para entrenar redes ni se integran en el VST3. Los cambios de reglas DSP se evalúan sobre **282 lecturas de 28 personas**. Se reservan **94 lecturas de otras 12 personas** para la medición independiente. La selección es la intersección por identificador de los archivos originales disponibles, la tabla anotada y el índice de fonemas. No constituye una muestra clínica ni representa todos los idiomas.

## Método fijado antes del ajuste

- Se ejecuta cada locución por separado. Se lee el PCM de 24 kHz mono y se remuestrea por convolución polifásica a 48 kHz, sin normalización de nivel. La señal pasa por el renderizador con bloques variables y retardo compensado.
- Solo se activa DeBreath. El ensayo principal usa Balanced, intensidad 80 %, mezcla 100 %, sensibilidad 50 %, ataque 32 ms y recuperación 130 ms.
- Se calcula la caída RMS en dB de cada **intervalo completo** anotado, incluidos los bordes. Se cuentan los intervalos que bajan al menos 2 dB y se informa también la mediana.
- En tramas consecutivas de 10 ms con entrada de al menos −72 dBFS se mide la proporción que baja al menos 1 dB. Se separan las tramas dentro de respiración, fuera de ella, en fonemas de habla y en S, SH, F, TH y HH. Se usa el centro de trama y se da prioridad a la marca humana cuando se solapan categorías. Estas proporciones miden efecto audible potencial. No son una puntuación clínica ni una clasificación exhaustiva de consonantes.
- Se informa toda la selección. Los ensayos sintéticos de respiración y canto se mantienen aparte. Una mejora en habla leída no demuestra el mismo resultado en respiraciones cantadas.

## Reproducción opcional

Desde el árbol de fuentes, el primer comando permite obtener unos 276 MB de recursos públicos en una carpeta de desarrollo. Requiere red en esa máquina. Omitir `--fetch` para usar una copia local ya disponible. El programa de preparación verifica los hashes, limita la lectura y extrae solo los registros indicados. La compilación normal y el uso del plugin son independientes de este banco.

```bash
python3 Scripts/prepare_breath.py Results/Corpus --fetch
python3 Scripts/prepare_breath.py Results/Corpus
python3 Tests/breath.py --corpus Results/Corpus --split dev --csv Results/dev.csv --program build/neovox_render
python3 Tests/breath.py --corpus Results/Corpus --split test --csv Results/test.csv --program build/neovox_render
```

Para medir el componente real se puede pasar después de `--program` el renderizador `neovox_vst_render` y la ruta interna del módulo, con Wine al principio cuando corresponda. Cada CSV registra ID, duración, recuento de eventos, tramas evaluadas y reducción de cada intervalo.

## Punto de partida

La versión 0.9.1 redujo al menos 2 dB en 5 de 215 eventos del conjunto de desarrollo. La mediana fue 0,00 dB. Se redujeron al menos 1 dB en el 5,72 % de las tramas de respiración y en el 2,83 % de las fricativas evaluadas. Los [resultados iniciales](Evidence/Breath-091-dev.csv) justifican mantener activa la revisión de DeBreath pese al buen resultado con ruido de respiración sintetizado.
## Revisión 0.9.2

Se sustituyó la referencia absoluta de amplitud por el nivel local de la voz. Se calcula cuánto sube la energía entre 500 y 3900 Hz sobre el ruido de la pausa. El detector utiliza periodicidad, distribución de energía, duración y protección de consonantes. En Balanced y Ultra se anticipa un ataque hasta dos saltos a partir de las muestras que ya hay en memoria. Eco y Live conservan la ruta causal. La entrada y la salida de cada evento se suavizan. No se cargan pesos nuevos.

Se eligió la regla sobre desarrollo y se congeló antes de abrir la evaluación independiente. El SHA-256 de `Source/DSP/Modules/Air.cpp` para esa evaluación es `14f5c6668e15052971b98eeea9ea655ab4551430f6623d63e4f935179f9ceddb`. Las columnas de tramas indican cuántas perdieron al menos 1 dB dentro de su categoría.

| Serie | Eventos con al menos 2 dB | Mediana | Respiración | Resto | Habla | Fricativas |
|---|---|---|---|---|---|---|
| [Desarrollo 0.9.1](Evidence/Breath-091-dev.csv) | 5 / 215 | 0,00 dB | 427 / 7461 | 936 / 137580 | 818 / 128179 | 474 / 16755 |
| [Desarrollo 0.9.2](Evidence/Breath-092-dev.csv) | 130 / 215 | 2,64 dB | 4938 / 7461 | 2698 / 137580 | 589 / 128179 | 129 / 16755 |
| [Prueba 0.9.1](Evidence/Breath-091-test.csv) | 10 / 102 | 0,00 dB | 359 / 3167 | 261 / 52550 | 218 / 49982 | 138 / 6711 |
| [Prueba 0.9.2](Evidence/Breath-092-test.csv) | 46 / 102 | 1,67 dB | 1943 / 3167 | 398 / 52550 | 62 / 49982 | 21 / 6711 |

Desarrollo usó el motor Linux. La prueba independiente compara ambos VST3 Linux en el mismo host de renderizado, en 568,72 segundos de señal. Se superó el umbral en siete intervalos con ambas versiones y en otros 39 solo con la revisión nueva. Tres lo habían superado solo con la versión anterior. Los 53 restantes no lo alcanzaron con ninguna. Siete de diez lectores con marcas tuvieron más atenuación media en esos eventos. Otras dos personas de prueba no tenían respiraciones marcadas.

El porcentaje de tramas de fricativas afectadas bajó del 2,06 % al 0,31 % en prueba. El de habla pasó del 0,44 % al 0,12 %. Fuera de todas las inhalaciones aumentó del 0,50 % al 0,76 %, sobre todo en pausas. Las categorías de habla y fricativas se solapan y se excluyen las respiraciones. Una caída de energía no implica automáticamente un acierto o una pérdida perceptible.

Los [controles sintéticos](Evidence/Breath-control.txt) cubren dos ganancias, cuatro perfiles y cuatro frecuencias de muestreo. En la escena con aire constante a 48 kHz, el fondo bajó entre 0,36 y 0,37 dB. La subida de ruido de inhalación sobre ese fondo bajó entre 8,88 y 9,14 dB. Se mantuvieron los ensayos de mezcla al 50 % y de respiraciones insertadas sobre canto.

Para comprobar el cambio por evento con los archivos del árbol de fuentes, ejecuta `python3 Tests/compare_breath.py Documentation/Evidence/Breath-091-test.csv Documentation/Evidence/Breath-092-test.csv`. La prueba no define una puntuación de calidad universal. Faltan grabaciones de otros idiomas y respiraciones de cantantes marcadas por personas.
## Repetición con Windows x64

Se cargó la DLL VST3 0.9.2 con SHA-256 `d1be398f725a78cbee633362c32bc9a673bd1e548c37f5be07d7b1ed66ac3032` en el mismo renderizador de referencia Windows usado para 0.9.1, bajo Wine 10. Se validó el hash del módulo al terminar las 94 lecturas. El CSV resultante coincide byte a byte con [el CSV del componente Linux](Evidence/Breath-092-test.csv), SHA-256 `846be00599271e12b249257ad294a5c6c95d030ada156c0d03310d645a88a354`. La igualdad se refiere a los recuentos y a las mediciones de intervalo redondeadas a cinco decimales. No presupone igualdad de todas las muestras.
