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
