# Compilación comprobada · NeoVox Pro 0.9.1

**Fecha de revisión** 15 de diciembre de 2026. **Resultado** módulo VST3 y ejecutables Windows x86-64 Release, con recursos integrados. Se generó también un componente Linux x86-64 para pruebas sin vista.

| Propiedad | Valor |
|---|---|
| Sistema de construcción | Debian 13 x86-64, CMake 3.31.6, Ninja 1.11.1 |
| Compilador x64 de Windows | MinGW-w64 GCC 14.2, variante POSIX, C++20 |
| Adaptador | Steinberg VST SDK 3.8.1 · Fx / Restoration |
| Identificador de clase | `5FA9E812CC714507BA9BCE6173B8C30D` |
| Formato de módulo | PE32+ DLL x86-64, `GetPluginFactory`, `InitDll`, `ExitDll` |
| Recursos del bundle | `Contents/Resources/moduleinfo.json` y `Contents/Resources/ThirdPartyNotices.txt` |
| Ejecución de comprobación | Wine 10 x64, prefijo aislado y pantalla Xvfb de 2500 × 1800. GDI para pluginval 1.0.4. |
| Firma de código | Sin firma. Se entregan sumas SHA-256. |

## Identidad de la entrega local

| Componente | SHA-256 |
|---|---|
| `NeoVox Pro.vst3/Contents/x86_64-win/NeoVox Pro.vst3` (10.378.240 bytes) | `c191461663fde9a1c0155668483a0de9224a7a37e18bc7c3b64f6fd543f12fdf` |
| `NeoVox-Pro-Setup-x64.exe` (11.670.016 bytes) | `5f4035899cabf2d5b3a8a60a0fedd731c9251b790af86c11830cb35df5c09305` |
| `neovox_benchmark.exe` | `efa8d9de9a414473b4fc2942f1d9b71f49b695c824e9f6e832bb5bea5cd0cffd` |
| `ThirdParty/vst3sdk-3.8.1.tar.gz` | `f82112d20eac35bc1a21ebc2069e378a9355756279925897d5a5fcc373b0863c` |
| `Models/dfn3.f32` | `ea48a93a6522b940d5568b565af78d4922d1ba64ff4e30194d04532d0ea76f9e` |
| `Models/FastWeights.h` | `eca2cd1956493caca5519ce687bcc41499edc516c0fa5a2169f186623a722367` |

El binario enlaza las bibliotecas de ejecución C++ y MinGW estáticamente. Su [tabla de importaciones](Evidence/Runtime.txt) contiene las DLL de Windows COMCTL32, comdlg32, GDI32, KERNEL32, msvcrt, ole32, SHELL32 y USER32. Los dos conjuntos de pesos están en el módulo. El diagnóstico puede ejecutarse desde el ZIP extraído, sin instalar herramientas. Los hashes concretos de cada compilación figuran en `Build.json` dentro del ZIP de Windows. Los valores de la tabla identifican la entrega local MinGW del 15 de diciembre.

## Verificación

1. CMake revisó el SDK y los modelos. El SDK generó el descriptor a partir de la clase compilada y lo volvió a validar.
2. CTest del destino Windows bajo Wine terminó 19/19. El [validador oficial](Evidence/Windows-Validator.txt) terminó 47/47 y [pluginval](Evidence/Windows-Pluginval.txt) superó el nivel 10 sobre una copia extraída.
3. En una ruta limpia con espacios se reconstruyó el módulo a partir del [ZIP de ensayo de fuentes](Evidence/Clean-build.txt). La comparación byte a byte coincidió. La garantía de reproducibilidad se limita a estas versiones de las herramientas.
4. [Autoprueba del instalador](Evidence/Installer.txt) en destino temporal con contenido verificado y rechazo de sobrescritura. El auditor de distribución contrasta los recursos del ejecutable con el ZIP y comprueba la identidad de la clase, modelos, presets, documentos y audio PCM24.

[Reproducir la construcción](Build.md) · [Pruebas](../TEST_RESULTS.md) · [Informe de entrega](FinalReport.md)

La ruta Windows con Visual Studio 2022 está preparada en el código. Permanece pendiente ejecutar MSVC en Windows nativo. La acción manual de GitHub no se ha disparado ni se ha publicado ningún archivo.
