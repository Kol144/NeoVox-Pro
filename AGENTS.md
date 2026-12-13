# NeoVox Pro

Lee primero PROJECT_STATE.md, ROADMAP.md, TASKS.md, ARCHITECTURE.md, DECISIONS.md, TEST_RESULTS.md, PERFORMANCE.md, KNOWN_ISSUES.md, CHANGELOG.md, THIRD_PARTY_LICENSES.md y MODEL_REGISTRY.md. Continúa por el primer pendiente verificable. Conserva IDs de parámetros, UIDs VST3 y compatibilidad de estados publicados. Mantén el nombre NeoVox Pro.

* Prioridad Windows x64, VST3 y FL Studio. No publiques, actives servicios ni envíes datos. Las únicas descargas admitidas son de desarrollo, con versión y procedencia verificadas.
* C++20. Nada de E/S, bloqueos, hilos nuevos, esperas, cargas o memoria dinámica en el callback. Revisa cambios de frecuencia, bloques irregulares, estéreo y mezcla seca alineada.
* Separa motor, inferencia, vista y host. Los indicadores y controles deben reflejar procesamiento real. No agregues pesos sin auditar su licencia por separado.
* Para cada cambio importante, compila, prueba y guarda evidencia. Distingue Linux, Windows bajo Wine y Windows nativo. Una métrica sintética no demuestra calidad percibida.
* Actualiza estado, matriz y resultados tras los hitos. Usa commits locales acotados, sin incluir artefactos generados, datos privados ni rutas personales.
