# Registro de decisiones

2026-12-13. Adoptar un repositorio local en la copia vacía proporcionada. Para la prioridad Windows se evaluará la generación de PE x86-64 mediante MinGW además de un flujo MSVC. Mantener el núcleo portable permite validación independiente bajo Linux. No activar servicios ni flujos remotos.

Se elige VST SDK 3.8.1 con una vista Win32 propia, mínima dependencia externa, e inferencia nativa de DeepFilterNet 3 completo en los perfiles que admiten anticipación. Para retardo bajo se medirá una red pequeña de máscara causal. Los motivos y comparaciones están en Documentation/Technology.md. Mantener el audio a frecuencia del host. La latencia dependerá solo del modo y frecuencia, nunca del orden ni de activar módulos individuales.
