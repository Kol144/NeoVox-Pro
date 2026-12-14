# Rendimiento

Entorno de desarrollo Debian 13, Intel Xeon Platinum 8573C virtualizado, cuota de dos CPU y 8 GiB. No equivale al i5-10400. Mediciones pendientes.
Editor en Wine 10. Primer ensayo WM_PRINTCLIENT de 1160 × 754 con una lectura ruidosa en el host de Tests/Editor.cpp. GDI+ tardó 114 ms en la vista sencilla. Se sustituyó por rasterizado propio, una caché acotada de texto sobremuestreado y un DIB Win32. Lecturas posteriores de 8,49 y 13,35 ms en la misma vista. No representan un límite superior ni rendimiento nativo. El coste gráfico es independiente del tiempo del callback.
