# Arquitectura prevista

El adaptador VST3 traduce buses, automatización y estado a un motor portátil. Las pruebas deben poder invocar ese mismo motor directamente. El modelo neuronal será inmutable y estará integrado en el binario. El análisis visual vivirá fuera del callback. Una única línea temporal determinará la latencia de salida y la mezcla seca.
