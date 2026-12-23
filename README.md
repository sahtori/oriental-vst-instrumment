# Maqam — Native VST3 Plugin Project

Generated with your current instrument settings:
- **Voice Engine**: oud
- **Tuning**: Standard 12-TET (Equal Temperament, no microtonal)
- **FX**: Drive 10%, Delay 14%, Reverb 24%

## Note on VST2 (.dll) vs VST3 (.vst3)
Steinberg officially retired the VST2 SDK in 2018, so modern plugins ship as **.vst3** bundles (which work identically in FL Studio, Ableton Live, Reaper, Cubase, Studio One, and Bitwig). Inside Windows VST3 bundles, the compiled binary sits at `Contents/x86_64-win/Maqam.vst3`.

## Option 1 — Build automatically in the cloud (no installs needed)
1. Create a new empty repository on GitHub and upload this folder (including `.github/workflows/build-vst3.yml`).
2. Go to the **Actions** tab and run **Build Maqam VST3**.
3. Download the **Maqam-Windows-VST3** artifact when finished.
4. Copy the `.vst3` bundle to:
   `C:\Program Files\Common Files\VST3\`
5. Rescan plugins in your DAW.

## Option 2 — Build locally on Windows
1. Install **Visual Studio 2022 Build Tools** (Desktop development with C++) and **CMake 3.22+**.
2. Double-click `build-windows.bat`.
3. Copy the generated `build\Maqam_artefacts\Release\VST3\Maqam.vst3` into `C:\Program Files\Common Files\VST3\`.
