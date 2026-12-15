# Historial de NeoVox Pro

## 0.9.0 · primera candidata interna

* 2026-12-13. Repositorio y registro de verificación iniciales.
* Se fija VST3 3.8.1 con su validador. Pruebas iniciales de tres modelos y una ablación sobre dos voces y una mezcla musical.
* Componente VST3, automatización, persistencia acotada, mezclas alineadas, FFT y seguimiento de red. Primeras pruebas del binario Windows bajo Wine.
* Inferencia nativa DFN3 validada contra ONNX. Red causal propia en Eco y Live. Enlace estéreo, máscaras de reducción y render por bloques.
* Se añaden predicción espectral de colas, aislamiento por evidencia vocal, armónicos y centro estéreo, y medida de actividad por módulo.
* Reparación de picos con restricciones y de clics por interpolación. Detectores dinámicos de viento y respiración. Reducción de filtraciones con cancelación adaptativa opcional mediante el segundo bus.
* Bandas complementarias con cruces suaves y solo. Corrección de la mezcla paralela en cascadas. Pruebas de anulación para cada etapa.
* Análisis local de cuatro segundos con recomendaciones explícitas. FFT y espectrograma sincronizados en el consumidor de la interfaz.
* Biblioteca inmutable de 16 presets, almacén local acotado, bancos A/B e historial de 64 operaciones manuales.
* 2026-12-14. Vista VST3 nativa para Windows con paneles sencillo y avanzado, localización, biblioteca de ajustes, comparador, controles de cadena y análisis. Primera prueba de carga y captura en un host independiente.
* Se reduce el tiempo de dibujo con un búfer Win32, antialiasing propio y máscaras de texto reutilizables. Se añade búsqueda de parámetros por coordenadas, menú opcional del host e interpolación de potencia entre bins de la FFT visual.
* Suspensión de la cadena al terminar la transición a señal seca. Medición del bloque completo con automatización, estimación de memoria del DSP y pesos independientes del conjunto residente. Herramienta CSV y prueba de asignaciones. Proyecciones pequeñas AVX2 especializadas.
* FFT real con empaquetado par/impar, mariposas de pares conjugados y pruebas de todas las longitudes admitidas de 2 a 8192.
* Incorporadas las pruebas de integración VST3 de archivo, un renderizador de referencia para el módulo cargado por el host, verificación de los 16 archivos de fábrica y pasos de convolución fijados en compilación.
* El hilo de audio usa una única comparación atómica por punto de automatización. Una edición posterior o un cambio de banco impiden que el punto sobrescriba el ajuste nuevo.
* Ampliadas las pruebas de audio con una voz cantada real sin acompañamiento y una respuesta medida en una sala.
* Conservado el audio alineado mientras se llenan las dos tramas de contexto de Denoise y Voice Isolation al salir de reposo.
* Entrada auxiliar de dos canales con cancelación por mínimos cuadrados regularizada. El seguimiento del zumbido usa los dos canales sin sumar ondas que puedan cancelarse. La detección de tono también admite una voz situada a la derecha.
* El renderizador permite cargar archivos nvx verificados. Añadidas 55 comparaciones, medición de transparencia sobre señal limpia y exportación comprobada de WAV alineados.
* Ampliadas las pruebas de integración con menús y diálogos nativos de presets en un perfil independiente.
* Balanced y Ultra distribuyen el codificador, las dos ramas de salida y la cadena en posiciones fijas dentro de un salto adicional. Se compensa el nuevo retardo de 50 ms en la señal seca y el host. Eco y Live conservan la latencia previa.
* Generación y verificación de Contents/Resources/moduleinfo.json mediante moduleinfotool y CTest, incluido el control de UID y versión.
* El espectro y la diferencia usan la media de potencias de los dos canales. AUTO ANALYZE incorpora cada lado y distingue un tono limpio de una meseta recortada.
* En Ultra la ganancia enlazada usa la energía del fotograma al que se aplica cada estimación. Mejora el seguimiento de desplazamientos rápidos entre canales.
* La biblioteca comprueba también alias de dispositivos de Windows y limita la creación a los 256 nombres que caben en el menú.
* Se añaden los datos de versión del PE y un instalador Windows x64 opcional en español o inglés. Verifica los tres recursos contra SHA-256, comprueba los datos escritos y publica una carpeta nueva sin sobrescribir instalaciones.
* Empaquetador determinista y verificador local de distribuciones. Flujo manual de Windows x64 con dependencias de desarrollo por hash, pruebas de audio, relectura, instalación temporal y validación del plugin extraído.

## 0.9.1 · revisión de la imagen estéreo

* Voice Isolation estima la dirección a partir de las zonas del espectro con evidencia de voz. Retiene la posición de una fuente coherente, incluso cuando cambia de canal. Pruebas sobre mezclas con distintas panorámicas y acompañamientos estéreo reales.
* DeBleed distingue el envío auxiliar de la estimación sin referencia. Balanced y Ultra reutilizan la evidencia vocal de la red. Eco y Live conservan la detección de instrumentos por variaciones de energía, armónicos y posición.
* Se corrigió la selección espacial en pasajes armónicos con poca evidencia de habla. Los casos de canto sintetizado forman parte de los umbrales de regresión.
* El texto de ayuda del analizador indica la media de potencias por canal. Las pruebas del editor capturan cinco pantallas en español e inglés con una entrada reproducible.
* Manuales ES y EN con 12 páginas, capturas del producto y secciones de instalación, escucha, señales de referencia y diagnóstico.
* El auditor verifica las rutas de archivos en Windows, la coherencia de los campos de los presets, la integridad de ambos PDF y la alineación de los 105 WAV extraídos de su ZIP.
* El ZIP de Windows incluye Check-VST3.cmd. Ejecuta las pruebas de audio, estado, referencia y metadatos sobre la carpeta extraída y guarda un informe local sin instalar herramientas.
* Se registran dos series de rendimiento con las cuatro calidades y 1120 configuraciones por barrido completo. La ficha de entrega separa la validación con Wine de la pendiente en Windows nativo.
## 0.9.2 · detección de respiraciones naturales

* DeBreath mide el nivel respecto a la voz, la evolución del fondo y la concentración espectral. Se protegen el inicio de una sílaba y los sonidos fricativos. Los perfiles profundos reutilizan el contexto disponible sin cambiar la compensación de retardo.
* Banco adicional de 376 lecturas con 40 locutores, separado por persona. En las 94 lecturas reservadas, 46 de 102 inhalaciones alcanzaron 2 dB de atenuación frente a las 10 anteriores. [Resultados, limitaciones y reproducción](Documentation/SpeechEvaluation.md).
* La prueba C++ de respiraciones cubre 32 combinaciones de ganancia, perfil y frecuencia. Comprueba también la estabilidad del ambiente entre palabras.
