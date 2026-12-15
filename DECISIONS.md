# Decisiones de ingeniería

## 13 de diciembre de 2026

- Adoptar C++20, CMake, el SDK VST3 3.8.1 MIT y una vista Win32 propia. Eliminar dependencias de navegador, servicios en línea e instaladores de runtimes adicionales. La evaluación de JUCE, iPlug2, ONNX Runtime, RTNeural y otras alternativas figura en [selección técnica](Documentation/Technology.md).
- Usar las matrices de DeepFilterNet 3 bajo la autorización MIT del repositorio. Implementar los cálculos nativos en CPU y contrastarlos con la salida ONNX de referencia. El [registro](MODEL_REGISTRY.md) distingue permisos de los pesos de licencias de datos.
- Mantener la señal a frecuencia de host. Emplear una red causal pequeña entrenada para este proyecto cuando el retardo de DFN3 no sea aceptable. Las dos redes se incluyen en el binario. Evitar la cuantización sin pruebas comparativas.
- Compartir una única ventana y latencia por perfil. Separar las mezclas por módulo de su intensidad. Mantener la señal directa alineada durante el bypass.

## 14 de diciembre

- Repartir la inferencia neuronal en fases fijas. El coste adicional de 10 ms en los dos modos profundos reduce las concentraciones de trabajo en bloques cortos. Se conservaron las mediciones de antes y después. La comparación de 64 renders no mostró cambios de señal compensada.
- Elegir un filtro de predicción retardada para la sala, un procesador híbrido para aislamiento y una cancelación adaptativa separada para las filtraciones. No se verificó un modelo musical externo con derechos y latencia compatibles.
- Sustituir el gráfico de suma mono por potencia media por canal. Las pruebas en contrafase revelaron que la suma podía ocultar fuentes audibles. En Ultra se alinea además la ponderación de energía con la trama objetivo.
- Compilar con MinGW-w64 desde Debian, validar el PE en Wine y preparar la ruta MSVC. El instalador conserva destinos existentes y verifica archivos por SHA-256. La versión carece de certificado de firma.
- Usar un workflow manual con permisos de lectura, dependencias fijadas y artefactos temporales. No publicarlo ni activarlo en nombre de la persona usuaria.

## 15 de diciembre

- En DeBleed, reutilizar la red del modo profundo cuando falta la referencia. Con referencia útil basta la estimación de transferencia. En Eco y Live la red de reducción de ruido empeoraba algunos casos de instrumentos y se mantiene el detector especializado. Ver [antes](Documentation/Evidence/Bleed-before.csv) y [después](Documentation/Evidence/Bleed-after.csv).
- Añadir evidencia armónica simétrica en polaridad al seguimiento espacial para que una nota sostenida con baja puntuación de habla no desvíe el aislamiento hacia el instrumento. Se verificaron 36 escenas con grabaciones y las dos regresiones sintéticas. Se añadieron umbrales explícitos.
- Comprobar el resultado desde un ZIP extraído, incluida una compilación limpia en una ruta con espacios. Mantener separados los binarios, las muestras y las fuentes. Conservar evidencia de los plazos excedidos y de las limitaciones sin atribuirlos al ordenador de destino.
