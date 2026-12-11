# FET Comp 76

FET-style compressor na inspired ng classic 1176 peak limiter.
(Original code ito; hindi ito opisyal na produkto ng Universal Audio.)

## Controls
- INPUT: 0 hanggang +40 dB drive papunta sa fixed threshold (mas mataas = mas compression)
- OUTPUT: -24 hanggang +12 dB
- ATTACK: 1 (800 us) hanggang 7 (20 us). Kapag clockwise, mas mabilis, gaya ng orihinal
- RELEASE: 1 (1.1 s) hanggang 7 (50 ms)
- RATIO: 4, 8, 12, 20, at ALL (all-buttons mode: mas agresibo at mas maraming drive)
- MIX: parallel compression (100% = fully wet)

## Paano i-build gamit GitHub (walang install sa PC)
1. Gumawa ng libreng account sa github.com at mag-create ng bagong repository (Private ok).
2. I-upload ang LAHAT ng laman ng folder na ito (kasama ang `.github` folder).
   Tip: gamitin ang "Add file > Upload files" at i-drag ang buong folder.
3. Pumunta sa tab na **Actions**. Automatic magsisimula ang "Build FET Comp 76"
   (mga 10 hanggang 15 minuto sa unang run).
4. Kapag may green check na, buksan ang run at sa baba (**Artifacts**) i-download
   ang `FETComp76-Windows` o `FETComp76-macOS`.
5. I-unzip, hanapin ang `VST3/FET Comp 76.vst3` at kopyahin sa:
   - Windows: `C:\Program Files\Common Files\VST3\`
   - macOS: `/Library/Audio/Plug-Ins/VST3/` (AU: `/Library/Audio/Plug-Ins/Components/`)
6. I-rescan ang plugins sa DAW mo.

Mac note: unsigned ang plugin, kaya kung harangin ng Gatekeeper, i-run sa Terminal:
`xattr -cr "/Library/Audio/Plug-Ins/VST3/FET Comp 76.vst3"`

## Local build (optional)
Kailangan ng CMake 3.22+ at C++ compiler (Visual Studio / Xcode):
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
