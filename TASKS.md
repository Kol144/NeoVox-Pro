# Matriz de verificación

| N.º | Función | Estado | Fuentes y algoritmo | Evidencia y resultado | Pendiente o límite |
|---|---|---|---|---|---|
|1|Denoise|Verificada|Source/Neural, DSP/Modules/Denoise|Tests/Neural y denoise, mejora SI-SDR en 2 lecturas|Validación limitada en canto real|
|2|DeReverb|Verificada|DSP/Modules/Room, predicción retardada|6 respuestas sintéticas, Tests/scenes.py|Faltan salas físicas|
|3|Voice Isolation|Implementación parcial|DSP/Modules/Isolation, máscara híbrida|Habla y canto sintético sobre música|Canto real y solapamientos ambiguos|
|4|Seis bandas|Pendiente|—|—|Implementar y validar|
|5|Cruces|Pendiente|—|—|Implementar y validar|
|6|Analizador FFT|Pendiente|—|—|Implementar y validar|
|7|Espectrograma|Pendiente|—|—|Implementar y validar|
|8|Dry/Wet|Pendiente|—|—|Implementar y validar|
|9|Comparación A/B|Pendiente|—|—|Implementar y validar|
|10|Orden|Pendiente|—|—|Implementar y validar|
|11|Auto Analyze|Pendiente|—|—|Implementar y validar|
|12|Offline|Pendiente|—|—|Implementar y validar|
|13|VST3|Implementación parcial|Source/Plugin, SDK 3.8.1|47/47 Linux y Windows bajo Wine|Revalidar con todos los módulos y FL Studio|
|14|Eco|Pendiente|—|—|Implementar y validar|
|15|Balanced|Pendiente|—|—|Implementar y validar|
|16|Ultra|Pendiente|—|—|Implementar y validar|
|17|Live|Pendiente|—|—|Implementar y validar|
|18|Editor redimensionable|Pendiente|—|—|Implementar y validar|
|19|Presets|Pendiente|—|—|Implementar y validar|
|20|Undo/Redo|Pendiente|—|—|Implementar y validar|
|21|Medidores|Pendiente|—|—|Implementar y validar|
|22|Simple/Advanced|Pendiente|—|—|Implementar y validar|
|23|Español e inglés|Pendiente|—|—|Implementar y validar|
|24|DeWind|Pendiente|—|—|Implementar y validar|
|25|DeHum|Implementación parcial|DSP/Modules/Hum, seguimiento I/Q|Cuatro tonos aislados, Tests/Core.cpp|Medir voz con red y armónicos|
|26|DeClick|Pendiente|—|—|Implementar y validar|
|27|DeBreath|Pendiente|—|—|Implementar y validar|
|28|DeBleed|Pendiente|—|—|Implementar y validar|
|29|DeClip|Pendiente|—|—|Implementar y validar|
|30|Temas|Pendiente|—|—|Implementar y validar|
