# Inventario y avisos de terceros

Las licencias adjuntas forman parte de la entrega. Los derechos de cada dependencia permanecen con sus titulares.

* Steinberg VST SDK 3.8.1, MIT, [texto íntegro](ThirdParty/Licenses/Steinberg-MIT.txt). Instantánea de construcción reducida a fuentes, bibliotecas y herramientas sin VSTGUI ni ejemplos de plugins. Archivo SHA-256 `f82112d20eac35bc1a21ebc2069e378a9355756279925897d5a5fcc373b0863c`. Origen https://github.com/steinbergmedia/vst3sdk en 3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96. Submódulos base fcf9da0bd27a16f7f03773a3a39822f28f5c8477, cmake 054c9143cbb8d47fc4694e473f2ee3b4d951a8f5, pluginterfaces 4f547e8e102b47de4a8b8aaf343c73b700786372, public.sdk 586dc5e6c8012c3e4b01c79389375cbe96bdb1da. VST es marca de Steinberg Media Technologies GmbH. Sin logotipo ni afiliación.
* DeepFilterNet 3, MIT, [texto íntegro](ThirdParty/Licenses/DeepFilterNet-MIT.txt). Revisión y pesos en MODEL_REGISTRY.md.
* Audio de prueba, sin inclusión en el binario. [Atribuciones individuales](Tests/Audio/ATTRIBUTION.txt), LibriSpeech CC BY 4.0 y canción CC BY 3.0. Archivos originales vía https://github.com/librosa/data/tree/6bdf74f2f0e5b1d3de450e52fe2a0b53e3d34a77/audio. Las pruebas recortan, remuestrean, añaden defectos y procesan extractos. No se atribuye CC0 a grabaciones por la licencia de los metadatos.

## Solo desarrollo y pruebas

pluginval 1.0.4, GPLv3, ejecutable separado de https://github.com/Tracktion/pluginval/releases/tag/v1.0.4. No enlazado ni redistribuido. SHA-256 del ZIP Windows `c08e61ce3b96db41636f8ec7e76f4c7e2c13ebdac7fa1b5a1f52b4f32ec715ab`, Linux `c01c49d8063965c4c2dea8324468336768f5c9139e0b1caebde14c2400b55352`. CMake 3.31.6, Ninja 1.11.1, GCC 14.2, Wine 10.0, Debian 13 y Python de desarrollo se usan como herramientas externas.

La lectura de entrenamiento de la red pequeña es Ashiel Mystery, capítulo 2, por Garth Comira, LibriSpeech SLR12 CC BY 4.0 https://creativecommons.org/licenses/by/4.0/ vía https://github.com/librosa/data/tree/6bdf74f2f0e5b1d3de450e52fe2a0b53e3d34a77/audio. El audio se recortó, remuestreó, mezcló con ruido y convirtió a rasgos acústicos. Ver Tests/Training/ATTRIBUTION.txt. No se distribuye esta grabación como parte del plugin.

Vibe Ace de Kevin MacLeod, CC BY 3.0, y Danza húngara n.º 5 por US Army Strings, marcada como dominio público en la fuente. Ver Tests/Audio/ATTRIBUTION.txt. Se usan extractos con cambios de nivel para ensayos y mezclas.
Pruebas con grabaciones y su transformación. Se incluyen vocadito_1.wav (Bittner et al., S1, CC BY 4.0, índice de mirdata verificado) y VOiCES-rm1.wav (Lab41/SRI, CC BY 4.0, adaptación corta a 8 kHz del tutorial de torchaudio). Fuentes, créditos completos, licencias y SHA-256 en [Tests/Audio/ATTRIBUTION.txt](Tests/Audio/ATTRIBUTION.txt). Solo se utilizan para evaluación, sin ajuste de pesos.
## Bibliotecas estáticas del binario MinGW

La compilación cruzada x64 emplea el runtime y los encabezados de MinGW-w64 12.0.0-5. Se adjunta [el inventario de licencias](ThirdParty/Licenses/MinGW-w64.txt) del paquete de Debian, incluidos winpthreads (Expat) y sus cabeceras BSD de Lockless Inc. Se incluyen avisos del paquete completo por precaución. No todos sus componentes se enlazan. SHA-256 de mingw-w64-x86-64-dev.deb `0bf89cf7454cccb49cd2a46a6f7b33896f6ae3a1a2fe33e02c40be6155bbb385`.

GCC 14.2.0-19+27+b1 aporta libgcc y libstdc++ con [GPLv3](ThirdParty/Licenses/GPL-3.txt) o posterior y [GCC Runtime Library Exception 3.1](ThirdParty/Licenses/GCC-Exception.txt). Compilación con GCC sin complementos externos del compilador. SHA-256 del paquete Debian gcc-mingw-w64-x86-64-posix-runtime `c898d96177574a8a7238564a1e799d8ddfed5a3d2ea005510305f9ad466a6f59`. Estas notas corresponden a la construcción MinGW. La ruta MSVC usa el CRT de Microsoft.

Se incluyen además los textos de las licencias [CC BY 3.0](ThirdParty/Licenses/CC-BY-3.0.txt) y [CC BY 4.0](ThirdParty/Licenses/CC-BY-4.0.txt) para los recursos musicales y vocales. La atribución individual acompaña también las muestras procesadas. Las licencias de los recursos de terceros no conceden por sí solas derechos de publicación del conjunto de NeoVox Pro.
### Generador del descriptor

Las herramientas de validación del SDK incorporan [sheredom/json.h](https://github.com/sheredom/json.h) en dominio público, con [declaración Unlicense](ThirdParty/Licenses/sheredom-json.txt) incluida en la instantánea. El editor y el motor de audio no usan ese lector.
ReportLab 4.4.9 (BSD), Pillow y PyMuPDF 1.26.6 (AGPL, comprobación externa) se utilizaron como herramientas de documentación. Los PDF usan las fuentes base de PDF y capturas del editor propio. No se incluyen las bibliotecas de dichas herramientas. Los paquetes Python para análisis de audio se detallan en Tests/windows-py312.txt. No se enlazan con el VST3.
