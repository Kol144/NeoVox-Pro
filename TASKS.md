# Matriz de verificación

| N.º | Función | Estado | Fuentes y algoritmo | Evidencia y resultado | Pendiente o límite |
|---|---|---|---|---|---|
|1|Denoise|Verificada|Source/Neural, DSP/Modules/Denoise|Tests/Neural y denoise, mejora SI-SDR en 2 lecturas|Validación limitada en canto real|
|2|DeReverb|Verificada|DSP/Modules/Room, predicción retardada|6 respuestas sintéticas, Tests/scenes.py|Faltan salas físicas|
|3|Voice Isolation|Implementación parcial|DSP/Modules/Isolation, máscara híbrida|Habla y canto sintético sobre música|Canto real y solapamientos ambiguos|
|4|Seis bandas|Verificada|Bands, partición espectral|Tests/Signal.cpp, Suma de solos en 16 configuraciones|Pendiente edición gráfica|
|5|Cruces|Verificada|Bands y Parameters, bordes acotados|Tests/Signal.cpp, Mover cruce sobre 750 Hz, 90 dB|Pendiente edición gráfica|
|6|Analizador FFT|En desarrollo|Analysis/Scope y GUI/Plots|FFT sincronizada en Tests/Analysis y captura del host|Ampliar pruebas de interacción|
|7|Espectrograma|En desarrollo|Analysis/Scope y GUI/Plots|Dos mapas sincronizados capturados|Ampliar pruebas de interacción|
|8|Dry/Wet|Verificada|Chain y Engine, mezcla alineada|Tests/Signal.cpp, Residuo máximo 1,8e-7|Pendiente edición gráfica|
|9|Comparación A/B|En desarrollo|Presets/Edits y GUI/Layout|Pruebas de bancos sin la vista|Ampliar pruebas de interacción|
|10|Orden|Implementación parcial|Chain y Parameters, permutación|Tests/Signal.cpp, 362880 órdenes y cadena inversa|Pendiente edición gráfica|
|11|Auto Analyze|En desarrollo|Analysis/Advisor y GUI/Review|Tests/Analysis y 4 s de señal patrón|Ampliar pruebas de interacción|
|12|Offline|Pendiente|—|—|Implementar y validar|
|13|VST3|Implementación parcial|Source/Plugin, SDK 3.8.1|47/47 Linux y Windows bajo Wine|Revalidar con todos los módulos y FL Studio|
|14|Eco|Pendiente|—|—|Implementar y validar|
|15|Balanced|Pendiente|—|—|Implementar y validar|
|16|Ultra|Pendiente|—|—|Implementar y validar|
|17|Live|Pendiente|—|—|Implementar y validar|
|18|Editor redimensionable|En desarrollo|GUI/WinView|Apertura al tamaño predeterminado bajo Wine|Ampliar pruebas de interacción|
|19|Presets|En desarrollo|Presets y GUI/Library|16 presets y almacén con pruebas|Ampliar pruebas de interacción|
|20|Undo/Redo|En desarrollo|Presets/Edits|64 acciones manuales y pruebas de agrupación|Ampliar pruebas de interacción|
|21|Medidores|En desarrollo|Performance/Telemetry y GUI/Layout|Captura de señales y medidores|Ampliar pruebas de interacción|
|22|Simple/Advanced|En desarrollo|GUI/Layout y Modules|Apertura y cambio a modo avanzado|Ampliar pruebas de interacción|
|23|Español e inglés|En desarrollo|Localization/Strings|Compilación Win32|Ampliar pruebas de interacción|
|24|DeWind|Verificada|DSP/Modules/Air, energía y turbulencia|Tests/repairs.py, Viento sintetizado|Pendiente evaluación auditiva y grabaciones de campo|
|25|DeHum|Verificada|DSP/Modules/Hum, rastreo I/Q y notch|Tests/repairs.py, 50/60, deriva y armónicos|Pendiente evaluación auditiva y grabaciones de campo|
|26|DeClick|Verificada|DSP/Modules/Repair, detector de bordes y Hermite|Tests/repairs.py, Impulsos de 1–19 muestras|Pendiente evaluación auditiva y grabaciones de campo|
|27|DeBreath|Implementación parcial|DSP/Modules/Air, planitud y duración|Tests/repairs.py, Inhalaciones sintéticas|Pendiente evaluación auditiva y grabaciones de campo|
|28|DeBleed|Verificada|DSP/Modules/Bleed, coherencia o máscara|Tests/repairs.py, Batería, guitarra, bajo, música|Pendiente evaluación auditiva y grabaciones de campo|
|29|DeClip|Verificada|DSP/Modules/Repair, curvatura y senoidal|Tests/repairs.py, Seis recortes digitales|Pendiente evaluación auditiva y grabaciones de campo|
|30|Temas|En desarrollo|GUI/Design|5 paletas compiladas|Ampliar pruebas de interacción|
