# Matriz de verificación

| N.º | Función | Estado | Fuentes y algoritmo | Evidencia y resultado | Pendiente o límite |
|---|---|---|---|---|---|
|1|Denoise|Verificada|Source/Neural, DSP/Modules/Denoise|Tests/Neural y denoise, mejora SI-SDR en 2 lecturas|Validación limitada en canto real|
|2|DeReverb|Verificada|DSP/Modules/Room, predicción retardada|6 respuestas sintéticas, Tests/scenes.py|Faltan salas físicas|
|3|Voice Isolation|Implementación parcial|DSP/Modules/Isolation, máscara híbrida|Habla y canto sintético sobre música|Canto real y solapamientos ambiguos|
|4|Seis bandas|Verificada|Bands, partición espectral|Tests/Signal.cpp, Suma de solos en 16 configuraciones|Edición probada en host Win32 bajo Wine|
|5|Cruces|Verificada|Bands y Parameters, bordes acotados|Tests/Signal.cpp, Mover cruce sobre 750 Hz, 90 dB|Edición probada en host Win32 bajo Wine|
|6|Analizador FFT|Verificada|Analysis/Scope y GUI/Plots|FFT sincronizada en Tests/Analysis y captura del host y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|7|Espectrograma|Verificada|Analysis/Scope y GUI/Plots|Dos mapas sincronizados capturados y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|8|Dry/Wet|Verificada|Chain y Engine, mezcla alineada|Tests/Signal.cpp, Residuo máximo 1,8e-7|Edición probada en host Win32 bajo Wine|
|9|Comparación A/B|Verificada|Presets/Edits y GUI/Layout|Pruebas de bancos sin la vista y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|10|Orden|Verificada|Chain y Parameters, permutación|Tests/Signal.cpp, 362880 órdenes y cadena inversa y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|11|Auto Analyze|Verificada|Analysis/Advisor y GUI/Review|Tests/Analysis y 4 s de señal patrón y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|12|Offline|Pendiente|—|—|Implementar y validar|
|13|VST3|Implementación parcial|Source/Plugin, SDK 3.8.1|47/47 Linux y Windows bajo Wine|pluginval 8 bajo Wine. Falta prueba en FL Studio|
|14|Eco|Pendiente|—|—|Implementar y validar|
|15|Balanced|Pendiente|—|—|Implementar y validar|
|16|Ultra|Pendiente|—|—|Implementar y validar|
|17|Live|Pendiente|—|—|Implementar y validar|
|18|Editor redimensionable|Verificada|GUI/WinView|Apertura al tamaño predeterminado bajo Wine y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|19|Presets|Implementación parcial|Presets y GUI/Library|16 presets y almacén con pruebas y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|20|Undo/Redo|Verificada|Presets/Edits|64 acciones manuales y pruebas de agrupación y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|21|Medidores|Implementación parcial|Performance/Telemetry y GUI/Layout|Captura de señales y medidores y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|22|Simple/Advanced|Verificada|GUI/Layout y Modules|Apertura y cambio a modo avanzado y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|23|Español e inglés|Verificada|Localization/Strings|Compilación Win32 y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
|24|DeWind|Verificada|DSP/Modules/Air, energía y turbulencia|Tests/repairs.py, Viento sintetizado|Pendiente evaluación auditiva y grabaciones de campo|
|25|DeHum|Verificada|DSP/Modules/Hum, rastreo I/Q y notch|Tests/repairs.py, 50/60, deriva y armónicos|Pendiente evaluación auditiva y grabaciones de campo|
|26|DeClick|Verificada|DSP/Modules/Repair, detector de bordes y Hermite|Tests/repairs.py, Impulsos de 1–19 muestras|Pendiente evaluación auditiva y grabaciones de campo|
|27|DeBreath|Implementación parcial|DSP/Modules/Air, planitud y duración|Tests/repairs.py, Inhalaciones sintéticas|Pendiente evaluación auditiva y grabaciones de campo|
|28|DeBleed|Verificada|DSP/Modules/Bleed, coherencia o máscara|Tests/repairs.py, Batería, guitarra, bajo, música|Pendiente evaluación auditiva y grabaciones de campo|
|29|DeClip|Verificada|DSP/Modules/Repair, curvatura y senoidal|Tests/repairs.py, Seis recortes digitales|Pendiente evaluación auditiva y grabaciones de campo|
|30|Temas|Verificada|GUI/Design|5 paletas compiladas y Tests/Editor.cpp bajo Wine|Pendiente validación nativa y en FL Studio|
