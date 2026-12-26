# BBD Chorus 1

![BBD Chorus 1 User Interface](docs/screenshot.png)

---

**BBD Chorus 1** is a circuit-inspired emulation of the classic **Boss CE-1 Chorus Ensemble**, combining a warm TA7136P-style input preamp with an MN3002 512-stage Bucket Brigade Device (BBD) delay line, active Sallen-Key anti-aliasing and reconstruction filters, and authentic Stereo (Dry/Wet split) and Mono output routing.

## Features

- **TA7136P-Style Input Preamp** with switchable **Low / High** sensitivity, asymmetric saturation, and **PEAK** LED indicator (remains active in bypass, matching the original hardware)
- **MN3002 512-Stage BBD Emulation** with clock-dependent charge loss, multi-stage soft clipping, organic clock drift, and active Sallen-Key pre-/de-emphasis filtering
- **Chorus Mode** with sharp-cornered triangle LFO and single **INTENSITY** control governing both rate and depth
- **Vibrato Mode** with sine LFO, independent **DEPTH** and **RATE** controls, and live **RATE** LED indicator
- **Stereo & Mono Output Modes** reproducing the iconic CE-1 L=Dry / R=Wet stereo split as well as summed mono operation

## Formats

- VST3 (Linux, macOS, Windows)
- LV2 (Linux, macOS, Windows)
- AU (macOS)
- Standalone (Linux, macOS, Windows)

## Building

### CMake (Recommended, Cross-Platform)

Requirements:

- CMake 3.22+
- A C++17 compiler (GCC/Clang on Linux, Xcode/Clang on macOS, MSVC on Windows)
- JUCE 9 (fetched automatically via CMake `FetchContent`, or pass a local checkout via `-DJUCE_DIR=/path/to/JUCE`)

Configure and build (Release):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The built plugins are written to `build/BBDChorus1_artefacts/Release/`. To automatically copy plugins to your user plugin directory after building, add `-DPLUGIN_COPY_AFTER_BUILD=ON`.

---

## Credits & Third-Party Libraries

- **[JUCE Framework](https://juce.com/) ([GitHub](https://github.com/juce-framework/JUCE))**  
  Cross-platform C++ audio plugin and GUI framework by Raw Material Software Limited.  
  *License: GNU General Public License v3.0 (GPL-3.0) / JUCE Commercial License.*

- **[Steinberg VST3 Interface](https://www.steinberg.net/)**  
  VST is a registered trademark of Steinberg Media Technologies GmbH.

---

## License

Because this project uses the open-source edition of the **JUCE** framework,
it is distributed under the **[GNU General Public License v3.0 (GPL-3.0)](https://www.gnu.org/licenses/gpl-3.0.html)**.

---

## Author

**Hagen Barz** – [hagenbarz.de](https://hagenbarz.de)
