# NeoVox Pro 0.9.2

**Procesador de restauración vocal VST3 · Windows x64 · Versión de evaluación**

[Manual en español](Documentation/Manual-ES.pdf) · [English manual](Documentation/Manual-EN.pdf) · [Informe de entrega](Documentation/FinalReport.md) · [Matriz de 30 funciones](TASKS.md)

![Captura del editor con audio de prueba](Documentation/Images/es-0.png)

## Empieza en FL Studio

1. Cierra el DAW. Descarga y extrae el ZIP de Windows. Copia la **carpeta completa** `NeoVox Pro.vst3` en `C:\Program Files\Common Files\VST3\`. Alternativamente, usa el instalador opcional y confirma la ruta. Evita las instalaciones duplicadas.
2. En FL Studio abre **Options > Manage plugins > Find installed plugins**. Busca **NeoVox Pro** e insértalo en una ranura de efectos del mezclador. Si la ruta por usuario no aparece, usa la carpeta común.
3. Reproduce una copia de tu voz. Empieza por **Clean Vocals** y ajusta la intensidad. **Autoanálisis** escucha cuatro segundos y ofrece cambios para revisar. Solo se aplican al confirmarlos.
4. Escucha a volumen moderado, alterna A/B y comprueba la salida antes de exportar. Los cambios de calidad piden reactivación al host. Comprueba el modo real y la latencia en el pie del editor.

El VST3 incluye los modelos y los 16 presets. Funciona localmente con CPU, sin cuentas, telemetría, servidores, GPU dedicada ni instalación de Python. El ZIP de Windows incluye archivos de preset de referencia, herramientas de medición y documentación que no hace falta copiar a VST3.

**Alcance de la comprobación.** El binario x64 se compiló con MinGW-w64 y se ejercitó bajo Wine en Linux. Quedan pendientes Windows 10 y 11 nativos, FL Studio, i5-10400 y evaluación auditiva humana. Los ejecutables carecen de firma Authenticode. Comprueba su origen y los hashes SHA-256 antes de instalarlos. La separación vocal no identifica hablantes y la restauración de recortes solo estima los picos perdidos.

### Comprueba tu copia sin instalarla

Tras extraer el ZIP de Windows en una carpeta con permiso de escritura, ejecuta **Check-VST3.cmd**. Los cuatro pasos validan el descriptor, el procesamiento, la automatización y restauración del proyecto, el bus auxiliar y las pruebas oficiales del SDK. El informe queda en el mismo directorio. **PASS 4/4** se refiere a esa copia del VST3. Mantén las carpetas Verification y Benchmark fuera de la carpeta de instalación del plugin.

## English quick start

Close the DAW. Extract the Windows ZIP and copy the entire `NeoVox Pro.vst3` folder to `C:\Program Files\Common Files\VST3\`, or use the optional installer once. In FL Studio choose **Options > Manage plugins > Find installed plugins**. Insert **NeoVox Pro** in a mixer effect slot. Start with **Clean Vocals**. Review the four-second **Auto Analyze** report before applying any changes.

All models and 16 presets are built in. No Python, GPU, account or Internet connection is required. This unsigned evaluation build was cross-compiled for Windows x64 and exercised under Wine. Native Windows 10/11, FL Studio and i5-10400 testing and human listening are outstanding. Check the SHA-256 sums and keep backups of recordings and projects.

To check the unpacked copy on Windows, run **Check-VST3.cmd** in the extracted folder. The script runs the local module descriptor, host, reference bus and Steinberg validator checks. Look for **PASS 4/4** and keep the report locally. Install only the VST3 bundle.

## Contenido técnico

* [Manual en texto](Documentation/Manual-ES.md) y [English text edition](Documentation/Manual-EN.md).
* [Construcción y reproducción](Documentation/Build.md), [arquitectura](ARCHITECTURE.md) y [decisiones](DECISIONS.md).
* [Pruebas](TEST_RESULTS.md), [respiraciones naturales](Documentation/SpeechEvaluation.md), [rendimiento](PERFORMANCE.md), [límites](KNOWN_ISSUES.md) y [cambios](CHANGELOG.md).
* [Modelos](MODEL_REGISTRY.md), [créditos y licencias](THIRD_PARTY_LICENSES.md) y [atribución de audio](Tests/Audio/ATTRIBUTION.txt).

Los archivos de distribución, fuentes y muestras se entregan por separado y llevan inventarios SHA-256. Los derechos y condiciones de terceros se detallan en el inventario. Esta entrega no establece una licencia pública para el código propio ni supone afiliación con proveedores de plugins o DAW.
