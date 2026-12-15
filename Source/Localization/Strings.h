#pragma once
#include "Plugin/Parameters.h"
#include <string>

namespace nv::words {
// Keep the canonical product, preset, profile and host parameter IDs stable.
struct Phrase { const wchar_t* en; const wchar_t* es; };
struct Locale {
    int language=0;
    const wchar_t* operator()(Phrase p) const noexcept { return language==1?p.es:p.en; }
};
inline constexpr Phrase modules[]={
    {L"DeClip",L"Reparar recorte"},{L"DeClick",L"Quitar clics"},{L"DeHum",L"Zumbido"},
    {L"DeWind",L"Viento"},{L"Denoise",L"Reducción de ruido"},{L"DeReverb",L"Reverberación"},
    {L"Voice Isolation",L"Aislamiento vocal"},{L"DeBleed",L"Filtraciones"},{L"DeBreath",L"Respiraciones"}
};
inline constexpr Phrase purpose[]={
    {L"Reconstruct short flat peaks from adjacent samples.",L"Reconstruye picos planos breves a partir de las muestras próximas."},
    {L"Find and interpolate short impulses.",L"Detecta e interpola impulsos breves."},
    {L"Track the mains frequency and its harmonics.",L"Sigue la frecuencia de la red eléctrica y sus armónicos."},
    {L"Detect bursts of microphone turbulence.",L"Detecta ráfagas turbulentas en el micrófono."},
    {L"Estimate noise with a neural mask.",L"Estima el ruido mediante una máscara neuronal."},
    {L"Estimate room tails with delayed prediction.",L"Estima las colas de sala mediante predicción retardada."},
    {L"Follow vocal harmonics and their stereo position.",L"Sigue los armónicos de la voz y su posición estéreo."},
    {L"Reduce spill using vocal cues. Send an instrument to the auxiliary input for adaptive cancellation.",L"Reduce filtraciones con pistas vocales. Envía el instrumento a la entrada auxiliar para la cancelación adaptativa."},
    {L"Attenuate sustained breath-like sounds.",L"Atenúa sonidos sostenidos parecidos a la respiración."}
};
inline constexpr Phrase parameters[]={
    {L"Active",L"Activar"},{L"Bypass",L"Omitir"},{L"Amount",L"Intensidad"},{L"Dry / Wet",L"Mezcla"},
    {L"Sensitivity",L"Sensibilidad"},{L"Preserve",L"Preservación"},{L"Smoothing",L"Suavizado"},
    {L"Threshold",L"Umbral"},{L"Detection",L"Detección"},{L"Fundamental",L"Fundamental"},
    {L"Harmonics",L"Armónicos"},{L"Bandwidth",L"Ancho de banda"},{L"Attack",L"Ataque"},
    {L"Release",L"Recuperación"},{L"Max. length",L"Duración máx."}
};
inline constexpr Phrase decay{L"Decay",L"Decaimiento"}, bass{L"Preserve bass",L"Conservar graves"},
    preserveVoice{L"Preserve voice",L"Conservar voz"}, noiseFloor{L"Noise floor",L"Suelo de ruido"},
    manual{L"Manual",L"Manual"}, automatic{L"Auto",L"Auto"}, manualOnly{L"Used in Manual mode.",L"Se utiliza en modo manual."};
inline constexpr Phrase approximate{L"Indicative only",L"Solo orientativo"}, weak{L"Low",L"Baja"}, fair{L"Medium",L"Media"}, strong{L"High",L"Alta"};
inline constexpr Phrase play{L"Play audio to start the analyzer",L"Reproduce audio para iniciar el analizador"};
inline constexpr Phrase simple{L"Simple",L"Sencillo"}, advanced{L"Advanced",L"Avanzado"},
    autoAnalyze{L"AUTO ANALYZE",L"AUTOANÁLISIS"}, autoTip{L"Analyze the next four seconds of input and preview suggestions.",L"Analiza los próximos cuatro segundos de entrada y muestra sugerencias."},
    recording{L"Play four seconds of audio",L"Reproduce cuatro segundos de audio"},
    review{L"Review suggestions",L"Revisa las sugerencias"}, confidence{L"Confidence",L"Confianza"},
    voice{L"Voice",L"Voz"}, noise{L"Noise",L"Ruido"}, hum{L"Hum",L"Red"},
    room{L"Room tail",L"Cola"}, wind{L"Wind",L"Viento"}, clips{L"Clips",L"Recortes"}, clicks{L"Clicks",L"Clics"},
    change{L"Change",L"Cambio"}, estimates{L"Estimates",L"Estimaciones"},
    insufficient{L"Too little audio to advise. Play a louder passage.",L"Señal insuficiente. Prueba con un pasaje más fuerte."},
    gap{L"Capture gap. Lower confidence.",L"Captura incompleta. Confianza reducida."},
    noAdvice{L"No clear correction detected.",L"No se detectó una corrección clara."},
    profile{L"Band noise",L"Ruido por banda"}, apply{L"Apply",L"Aplicar"}, cancel{L"Cancel",L"Cancelar"},
    close{L"Close",L"Cerrar"}, audition{L"Apply changes only after review.",L"Aplica los cambios solo después de revisarlos."},
    spectrum{L"Spectrum",L"Espectro"}, split{L"Split",L"Dividida"}, difference{L"Difference",L"Diferencia"},
    spectrogram{L"Spectrogram",L"Espectrograma"}, before{L"Input",L"Entrada"}, after{L"Output",L"Salida"},
    freeze{L"Pause display",L"Pausar vista"}, resume{L"Resume display",L"Reanudar vista"},
    displayMenu{L"Analyzer settings",L"Ajustes del analizador"}, resolution{L"FFT size",L"Tamaño FFT"},
    speed{L"Refresh rate",L"Actualización"}, history{L"History",L"Historial"}, zoom{L"Frequency range",L"Frecuencias"},
    graph{L"Curves",L"Curvas"}, singleInput{L"Input history",L"Historial de entrada"},
    singleOutput{L"Output history",L"Historial de salida"}, high{L"High",L"Alto"}, mid{L"Medium",L"Medio"},
    low{L"Low",L"Bajo"}, off{L"Off",L"Desactivado"}, now{L"Now",L"Ahora"},
    analyzerTip{L"Mean channel power. Difference is the aligned input minus the output.",L"Potencia media de canales. Diferencia es la entrada alineada menos la salida."};
inline constexpr Phrase chain{L"Signal chain",L"Cadena de audio"}, drag{L"Drag to reorder. Click to edit.",L"Arrastra para reordenar. Pulsa para editar."},
    reset{L"Reset",L"Restablecer"}, resetOrder{L"Restore recommended order",L"Restablecer el orden recomendado"},
    resetBands{L"Reset all bands and crossovers",L"Restablecer bandas y cruces"},
    band{L"Band",L"Banda"}, solo{L"Solo band",L"Escuchar banda"}, depth{L"Band reduction",L"Reducción de banda"},
    reduction{L"Measured reduction before global mix and trim",L"Reducción medida antes de mezcla y salida globales"},
    crossover{L"Crossover",L"Cruce"}, monitorTip{L"Relative change at this stage",L"Cambio relativo en esta etapa"},
    toggle{L"Enable / disable",L"Activar / desactivar"}, global{L"Global mix",L"Mezcla global"},
    match{L"Match",L"Igualar"}, levelTip{L"Match short-term RMS level, limited to ±6 dB",L"Igualar el nivel RMS a corto plazo, limitado a ±6 dB"},
    bypass{L"Bypass",L"Omitir"}, masterTip{L"Bypass the entire chain with delay compensation",L"Omitir la cadena completa con compensación de retardo"},
    compareTip{L"Compare settings",L"Comparar ajustes"}, copy{L"Copy active bank to the other bank",L"Copiar el banco activo al otro banco"},
    undo{L"Undo",L"Deshacer"}, redo{L"Redo",L"Rehacer"}, active{L"Active",L"Activo"},
    controlTip{L"Drag to adjust. Shift for fine adjustment. Double-click to reset.",L"Arrastra para ajustar. Mayús para precisión. Doble clic para restablecer."},
    dialTip{L"Drag up or down. Shift for fine adjustment. Double-click to reset.",L"Arrastra arriba o abajo. Mayús para precisión. Doble clic para restablecer."},
    ref{L"Reference connected",L"Referencia conectada"}, unref{L"No reference",L"Sin referencia"};
inline constexpr Phrase quality{L"Quality",L"Calidad"}, settings{L"Settings",L"Ajustes"}, language{L"Language",L"Idioma"},
    theme{L"Theme",L"Tema"}, size{L"Editor size",L"Tamaño del editor"}, resize{L"Resize editor",L"Redimensionar el editor"},
    loading{L"Pending host restart",L"Pendiente del host"}, modelFault{L"Model unavailable",L"Modelo no disponible"},
    faults{L"DSP resets",L"Reinicios DSP"}, latency{L"Latency",L"Latencia"}, samples{L"samples",L"muestras"},
    hostRam{L"Host RAM",L"RAM host"}, hostRamTip{L"Whole process including other plugins",L"Proceso completo con otros plugins"},
    engineRam{L"DSP per instance",L"DSP por instancia"}, shared{L"shared DFN3",L"DFN3 compartido"},
    cpuTip{L"Smoothed DSP time divided by the audio block duration. Last block time in ms.",L"Tiempo DSP suavizado respecto a la duración del bloque. Último tiempo en ms."},
    buffer{L"Buffer",L"Búfer"}, output{L"Trim",L"Nivel"}, rateTip{L"Sample rate and last block size",L"Frecuencia y tamaño del último bloque"},
    scaleTip{L"Reported delay and current processing mode",L"Retardo declarado y modo en uso"},
    factory{L"Factory presets",L"Ajustes de fábrica"}, user{L"My presets",L"Mis ajustes"}, custom{L"Custom",L"Personalizado"},
    loadPreset{L"Choose or manage presets",L"Elegir o gestionar ajustes"}, previous{L"Previous factory preset",L"Ajuste de fábrica anterior"},
    next{L"Next factory preset",L"Siguiente ajuste de fábrica"}, saveAs{L"Save as…",L"Guardar como…"},
    duplicate{L"Duplicate…",L"Duplicar…"}, rename{L"Rename…",L"Renombrar…"}, erase{L"Delete…",L"Eliminar…"},
    confirmDelete{L"Delete this local preset?",L"¿Eliminar este ajuste local?"}, name{L"Preset name",L"Nombre del ajuste"},
    save{L"Save",L"Guardar"}, open{L"Import…",L"Importar…"}, exportFile{L"Export…",L"Exportar…"},
    restore{L"Restore factory default",L"Restaurar ajuste de fábrica"},
    invalidFile{L"Invalid or unreadable preset.",L"Ajuste no válido o ilegible."},
    failed{L"Could not save. Check the name, permissions and available space.",L"No se pudo guardar. Comprueba el nombre, los permisos y el espacio disponible."},
    nameInUse{L"Choose another name. Avoid duplicates and special characters.",L"Elige otro nombre. Evita duplicados y caracteres especiales."},
    libraryFull{L"256 presets saved. Export and delete one to free a slot.",L"Hay 256 ajustes. Exporta y borra uno para dejar espacio."},
    fileError{L"Cannot modify this preset.",L"No se puede modificar este ajuste."},
    copySuffix{L" copy",L" copia"}, saved{L"Preset saved",L"Ajuste guardado"}, failure{L"Editor error",L"Error del editor"};
inline constexpr const wchar_t* themes[]={L"Neo Dark",L"Midnight",L"Violet",L"Graphite",L"Light"};
inline std::wstring wide(std::string_view ascii) { return {ascii.begin(),ascii.end()}; }
inline Phrase parameter(Module m,Control c) {
    if(c==Release && m==DeReverb) return decay;
    if(c==Preserve) {
        if(m==DeWind) return bass;
        if(m==Denoise || m==DeBleed) return preserveVoice;
    }
    if(c==Threshold && m==Denoise) return noiseFloor;
    return parameters[c];
}
} // namespace nv::words
