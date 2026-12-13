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
|24|DeWind|Verificada|DSP/Modules/Air, energía y turbulencia|Tests/repairs.py, Viento sintetizado|Pendiente evaluación auditiva y grabaciones de campo|
|25|DeHum|Verificada|DSP/Modules/Hum, rastreo I/Q y notch|Tests/repairs.py, 50/60, deriva y armónicos|Pendiente evaluación auditiva y grabaciones de campo|
|26|DeClick|Verificada|DSP/Modules/Repair, detector de bordes y Hermite|Tests/repairs.py, Impulsos de 1–19 muestras|Pendiente evaluación auditiva y grabaciones de campo|
|27|DeBreath|Implementación parcial|DSP/Modules/Air, planitud y duración|Tests/repairs.py, Inhalaciones sintéticas|Pendiente evaluación auditiva y grabaciones de campo|
|28|DeBleed|Verificada|DSP/Modules/Bleed, coherencia o máscara|Tests/repairs.py, Batería, guitarra, bajo, música|Pendiente evaluación auditiva y grabaciones de campo|
|29|DeClip|Verificada|DSP/Modules/Repair, curvatura y senoidal|Tests/repairs.py, Seis recortes digitales|Pendiente evaluación auditiva y grabaciones de campo|
|30|Temas|Pendiente|—|—|Implementar y validar|
