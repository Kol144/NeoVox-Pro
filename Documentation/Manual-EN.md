# User guide

## Clean your first vocal

![Simple mode with a noisy spoken recording. The curves show actual audio from the test host.](Images/simple.png)

### Start with a familiar phrase

Insert NeoVox Pro as an effect on your vocal track. Loop a phrase that contains consonants, a held vowel and a pause. Set a comfortable listening level and keep an unprocessed copy of the recording.

- Choose **Clean Vocals**. It starts with Denoise at 62 % in Balanced mode. Other stages are off.
- Turn down the amount until the noise becomes distracting. Raise it gradually. Check the ends of words, sibilance and breaths.
- If the room still rings, enable **DeReverb** and start with a low amount. Try **Voice Isolation** for accompaniment mixed into the recording.
- Use **Match** and compare the result with **Bypass** at similar levels. If the voice loses detail, reduce the global mix or the mix of the stage responsible.

> This evaluation build runs locally. The models and factory presets are embedded. You need a compatible x64 VST3 host. The audio interface and DAW add their own latency.

## Install on Windows and use FL Studio

### Choose one installation method

**Windows ZIP.** Close your DAW and extract the ZIP. Copy the entire `NeoVox Pro.vst3` folder into `C:\Program Files\Common Files\VST3\`. You should see a single NeoVox Pro.vst3 folder containing a Contents subfolder. Keep the module descriptor and notices in Resources.

**Optional installer.** The `NeoVox-Pro-Setup-x64.exe` program asks for confirmation and checks the files. A regular user sees `%LOCALAPPDATA%\Programs\Common\VST3`. Running the installer as administrator targets the shared 64-bit folder. Read the proposed location before confirming. Some hosts only scan the shared location.

> The executables are unsigned. Confirm their origin and compare SHA-256 values with the supplied manifest. In PowerShell, run `Get-FileHash .\NeoVox-Pro-Setup-x64.exe -Algorithm SHA256`. Keep Windows security protections enabled.

### Make the effect available in FL Studio

1. Open 64-bit FL Studio. Choose **Options > Manage plugins**. Check that the VST3 location appears in the search paths.

2. Select **Find installed plugins**. After the scan, search for **NeoVox Pro**. Mark the effect as a favorite for quick access.

3. Open the mixer, select the vocal channel and choose NeoVox Pro in an effect slot. Play audio and check that both input and output meters move.

4. If the effect is missing, verify the host architecture, the installation path and the folder structure. Copying just the inner binary loses accompanying files. Close the host, move any duplicate installation out of the scan paths and repeat the scan with previously scanned plugins included if that option is available.

### Update, uninstall or roll back

Save the project and close every host. Move the old bundle outside the plugin paths before installing a newer version. The installer preserves an existing installation. To uninstall, move the entire bundle out of the VST3 directory and rescan. Personal data remains under `%LOCALAPPDATA%\NeoVox Pro`. Back up this directory before moving to another computer.

These are operating instructions for FL Studio. Testing used a Windows test host under Wine. Native Windows and FL Studio checks remain outstanding.

## Auto Analyze and review

![Four seconds of speech with added noise. The analyzer found the 60 Hz component.](Images/suggestions.png)

### Get a useful recommendation

Click **Auto Analyze** and play four seconds of the input. Include a short pause to expose some background sound. Keep the editor open. If the host stops delivering samples when the transport stops, the capture will wait for more audio.

The figures estimate speech activity, background level, mains frequency, room tail, wind, clipping, clicks and changes in the environment. The bottom row estimates noise in each of the six bands. Repeat the measurement if confidence is low or if the capture has a gap.

**Apply** enables the suggested modules, clears their bypass switches and sets the amounts shown. If suggested, DeHum and DeClip switch to automatic detection. **Close** dismisses the recommendations. **Cancel** stops a capture. Undo reverses the applied changes in a single step.

> Review shows the proposed settings before you apply them. To audition against your starting point, copy A to B and apply the suggestions in B. Avoid applying changes while your host is writing automation.

## Signal chain and controls

![Advanced mode. Selecting a row opens the corresponding controls below the bands.](Images/advanced.png)

### Work with a stable reference

Click the power icon to enable or disable a stage. Click the row to edit it. Use **Bypass** to compare while keeping a stage ready. Illuminated segments show the relative change at that stage. Switching between Simple and Advanced keeps your audio settings intact.

- Drag any row to change the order. The arrow at the top of the chain restores the recommended order.
- Drag a dial up or a slider to the right to increase a value. You can also use the wheel. Hold **Shift** for fine adjustment and double-click to return to the default value.
- Amount controls the correction. Each stage mixes its input with its own result. Global mix blends the complete chain with the delay-compensated input.
- Output trim follows the mix. With global mix at zero, set output to 0 dB for an exact reference. Master bypass returns trim to unity.

> On a first pass, repair clipped peaks and short impulses before treating the background. Try a different order if a processor reacts to artifacts left by another stage.

## Noise, room and isolation

### Denoise

A neural network estimates a mask over successive audio frames. Balanced and Ultra run DeepFilterNet 3. Eco and Live run a compact causal network. Results depend on the kind of interference and how much of the voice it overlaps.

| Control | What to listen for |
|---|---|
| Amount | Start around 30 to 60 % on exposed vocals. Increase during pauses and check quieter syllables again. |
| Sensitivity | Higher values apply more reduction to ambiguous regions. Lower it if the voice turns metallic. |
| Preserve voice | Retain more content that the model recognizes as vocal. Some background noise may remain. |
| Smoothing | Reduce fast changes in the mask. Too much can make cleanup lag at the ends of phrases. |
| Noise floor | From -90 to -24 dB. Adds reduction in low-level components. Raising it too far can remove detail. |

### DeReverb

The processor uses delayed spectral prediction and a room decay estimate. Start around 20 to 40 %. Set **Decay** between 120 and 1800 ms to approximate the recorded tail. Increase preservation if sustained vowels lose length. Very early reflections can be difficult to distinguish from the direct voice.

### Voice Isolation

The algorithm combines neural evidence, harmonics and stereo direction. Sensitivity changes which components are retained as vocal. Increase preservation to keep more of the original tone. Check mono and stereo playback. A sustained note and a pitched instrument can share harmonics. Other speakers may remain audible.

> When using Denoise and Voice Isolation together, start with lower amounts on both. They share part of their estimate and their effects accumulate.

## Specialized repairs

### Clipped peaks, clicks and hum

**DeClip.** Detects flat digital peaks and reconstructs short regions from neighboring levels and curvature. In Manual mode, set the threshold near the clipped level between -36 and 0 dB. Leave headroom. Tape saturation, amplifier overload and intentional distortion have different characteristics. Rebuilt peaks are estimates.

**DeClick.** Set sensitivity and maximum event length from 0.05 to 3 ms. Use a shorter length if drum hits, guitar attacks or consonants soften. Detected impulses are repaired by interpolation. Long mouth noises may remain.

**DeHum.** Auto follows small changes around 50 or 60 Hz. Choose a fixed frequency for known stable mains noise. Manual mode covers 35 to 180 Hz. Set 1 to 10 components including the fundamental, with bandwidth from 0.4 to 10 Hz. Start with the narrowest setting that controls the problem and check bass notes.

### Air, breath and spill

**DeWind.** Detects low-frequency bursts and varies attenuation dynamically. Increase sensitivity for gusts. Increase bass preservation for low voices and check plosive consonants.

**DeBreath.** Detects a rise in breath noise above the background in a pause. Play a phrase first. Start gently and listen for soft onsets, s and f sounds. Reduce sensitivity if words lose level. Attack spans 5 to 170 ms and release spans 15 to 500 ms.

**DeBleed.** Without a reference, it estimates percussion, bass and persistent background sounds. Balanced and Ultra also use neural evidence. To reduce a specific instrument, enable the effect's VST3 auxiliary bus and send the synchronized instrument track to it. Avoid routing the plugin output back to that input. The reference may be mono or stereo.

> The reference should resemble the spill in the microphone. If it contains vocals, the canceller may also reduce them. An unrelated performance will not provide a useful reference. Bus mapping depends on the host.

## Six bands and the spectrum

![Split view with aligned input and output histories captured from the test host.](Images/split.png)

### Protect a region

Click **B1** through **B6** to enable reduction in each band. Disabling a band protects that part of the spectrum from the spectral stages. Use **S** to monitor one or more bands. Set global mix to 100 % when listening in solo and clear all solos before exporting.

Drag the crossover points at **100, 300, 1000, 3000 and 8000 Hz** in Spectrum. The transitions overlap and their limits follow the sample rate. The reset arrow restores the default bands and crossovers.

Reduce B6 to keep more brightness. The figure in dB shows measured reduction before global mix and trim. Band settings control Denoise, DeReverb, Voice Isolation, DeWind, DeBleed and DeBreath. Time-domain repairs and mains filters operate independently.

> When monitoring a band, check the selected solos and the dry mix. Solo is a listening mode for frequency regions. Its state is saved in presets.

## Analyzer and history

![Difference view shows the residual after subtracting the output from the aligned input.](Images/difference.png)

- **Spectrum** uses a logarithmic frequency axis and levels in dBFS. Click the labels to toggle the input, output and difference curves.
- **Spectrogram** shows input or output history. **Split** compares both on the same time base. Color intensity indicates level.
- **Difference** includes all changes in gain or phase, including output trim. It can contain useful voice content. Mean channel power keeps opposite-polarity signals visible.
- Open the analyzer settings to select an FFT size from 1024 through 8192, four smoothing levels, 15, 24 or 30 updates per second, three frequency ranges and 3, 6, 12 or 24 seconds of history.

> Pause freezes the view while audio keeps playing. Closing the editor suspends the display feed and discards its history. Analyzer settings leave the audio processor's resolution unchanged.

## Factory presets

Click the preset name to open the library. The adjacent arrows step through all 16 factory settings. These are starting points tested on specific mixtures. Listen both in isolation and within the mix.

| Preset | Mode | Intended starting point |
|---|---|---|
| Clean Vocals | Balanced | A single stage for moderate background noise. |
| Studio Vocals | Ultra | Gentle click, room and breath treatment on exposed singing. |
| Rock Vocals | Balanced | Hum and guitar spill with high-frequency protection. |
| Metal Vocals | Ultra | Short impulses and drum spill with modest breath reduction. |
| Podcast Clean | Balanced | Clicks, noise, room and breaths in spoken material. |
| Streaming Voice | Live | Mains and steady noise with a fast response. |
| Gaming Microphone | Eco | Fan noise, gusts and small impulses. |
| Noisy Room | Balanced | Strong background and room, supported by isolation. |
| Bedroom DeReverb | Ultra | Room tail with a 740 ms decay estimate. |
| Live Vocals | Live | Gusts and spill with low vocal frequencies protected. |
| Instrument Bleed Removal | Balanced | Instrumental spill. Try a correlated auxiliary feed. |
| Wind Reduction | Balanced | Low-frequency gusts and gentle denoising. |
| Electrical Hum Removal | Eco | Mains tracking with seven components. |
| Clipped Audio Repair | Ultra | Clipped peak reconstruction on its own. |
| Natural Voice | Balanced | Light treatment blended with the original sound. |
| Maximum Restoration | Ultra | All nine stages at 87 % global mix. Check for artifacts. |

> Restore factory default loads Clean Vocals in the active bank. Factory settings are built in. Personal presets remain available.

## Compare, save and customize

### Compare two versions

1. Set up your reference in **A**. Click **A → B** to copy it to the other bank. The arrow indicates which bank will be replaced. Select **B** to reverse the direction.

2. Select B and edit your sound. Each bank holds modules, order, crossovers, solos, mixes, level and quality. Alternate between A and B on the same phrase. When switching quality, wait for the host to update the delay.

3. Turn on **Match** in both banks to bring the processed signal's short-term RMS closer to the input. Correction is limited to about ±6 dB. Allow headroom for peaks and check levels in the full mix.

### Local library and projects

The preset menu offers **Save as**, **Rename**, **Duplicate**, **Delete**, **Import** and **Export**. Enter a new name and press Enter to confirm. Escape cancels. Use NeoVox Pro `.nvx` files when importing and exporting. A single preset contains the active bank's sound. A project saved by the host includes both banks, bank selection and display settings.

- Files live in `%LOCALAPPDATA%\NeoVox Pro\Presets`. The library holds up to 256 entries. Avoid reserved Windows names, leading or trailing spaces and long names. Imported files are limited to 8192 bytes and must pass format checks.
- **Undo** and **Redo** retain up to 64 sound edits. A continuous drag counts once. Host automation takes priority. File operations have separate handling.
- Use the gear menu to switch between **English** and **Español** and choose **Neo Dark, Midnight, Violet, Graphite** or **Light**. Changing the theme or view leaves the sound intact.

### Window size

If the host allows resizing, drag the lower-right corner or select a scale from the menu. Nominal minimum size is 840 × 560. Aspect ratio, scale and physical size are bounded. Visual preferences persist on closing the editor if the local folder is writable.

## Quality, latency and meters

**Balanced** is the initial mode. Delay stays fixed for the entire chain at the active sample rate and quality. Enabling, bypassing or reordering a stage keeps the track aligned.

| Mode | 44.1 kHz | 48 kHz | 88.2 kHz | 96 kHz |
|---|---|---|---|---|
| Eco | 768 | 768 | 1536 | 1536 |
| Balanced | 2205 | 2400 | 4410 | 4800 |
| Ultra | 2205 | 2400 | 4410 | 4800 |
| Live | 384 | 384 | 768 | 768 |

Values are in samples. Eco takes 16 or 17.41 ms, Balanced and Ultra take 50 ms, and Live takes 8 or 8.71 ms. Round-trip delay also includes the converters, interface buffers, host and other effects.

- **Eco** uses the compact causal network and a longer window than Live. Start here when running multiple instances.
- **Balanced** uses the full model with a shared vocal guide. A useful starting point for editing and mixing.
- **Ultra** evaluates two paths in stereo and uses a longer room predictor. It costs more and can be useful for export.
- **Live** uses a shorter window and the small network. Frequency detail is lower. Reduce active stages if your system misses block deadlines.

### Read the bottom bar

**DSP** estimates how much of the block's time was spent processing and shows the latest processing time in milliseconds. Host RAM is the working set of the host process. Hover over the value for the estimated engine size and shared weight size. The footer also reports sample rate, block size and latency for the running mode.

> Quality changes request reactivation from the host. While a change is pending, check the mode in the footer. Stop playback and reactivate the instance if the DAW has not updated the delay. Quality is stored in the project and excluded from automation.

## Check the result

### Listening checklist

Compare A/B and bypass on a pause, a loud vowel, a consonant and a held note. Use similar listening levels. Check the solo vocal first and then the whole mix. Save the project under another name, close and reopen it, and confirm both banks before replacing a working session.

| What you hear or see | What to try |
|---|---|
| Metallic or dull voice | Lower the amount or sensitivity. Increase voice preservation and reduce processing in B5 and B6. |
| Music left behind | Adjust Voice Isolation and check mono. If you have the original instrument track, try DeBleed with that reference. |
| Part of the voice is missing | Clear the band solos and check global mix, chain settings, bypass and the auxiliary feed. |
| Output too hot | Reduce trim, switch off Match and allow headroom. The final output has no true-peak limiter. |
| Clicks on playback | Try Eco, a larger buffer or fewer instances. Close the editor to isolate graphics cost. Check an offline render. |
| Rejected preset | Check the name, format, free space and permissions. Keep the original and export again from the source installation. |

### Verify the extracted copy

In the Windows ZIP, open **Check-VST3.cmd** in a writable folder. The script checks metadata, audio, state recall, the auxiliary bus and the Steinberg validator. Look for **PASS 4/4** when all four stages complete. The report stays local and may contain paths. Review it before sharing. The test leaves your installed copy untouched and runs without opening FL Studio.

### Comparison material

The WAV archive includes clean targets, degraded recordings, aligned output, difference signals and some reference feeds at 48 kHz, 24-bit PCM. Compare files within each folder because levels are adjusted as a group. The optional benchmark saves a local CSV and sends no data.

The voice used for these screenshots is Heather Barnett's reading, LibriSpeech 198-209-0000, CC BY 4.0, with added noise and hum. Full credits are in Tests/Audio/ATTRIBUTION.txt. Captures used a Windows x64 test host under Wine. See TEST_RESULTS.md, PERFORMANCE.md and KNOWN_ISSUES.md for automated test scope and outstanding checks.
