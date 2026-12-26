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

## Downloads & Installation

Prebuilt binaries for **Linux (`x86_64`)**, **macOS (Universal `arm64` + `x86_64`, macOS 11+)**, and **Windows (`x86_64`)** are available on the [Releases](https://github.com/HagenBarz/BBD-Chorus-1/releases) page as `.zip` archives with matching `.sha256` checksum files.

### Linux (`x86_64`)

```bash
unzip BBD-Chorus-1-vX.Y.Z-linux-x86_64.zip
cd BBD-Chorus-1-vX.Y.Z-linux-x86_64
./install.sh
```

Supports `--vst3-only`, `--lv2-only`, `--uninstall`, and `sudo ./install.sh --system`.

Manual plugin folders:
- **VST3:** `~/.vst3/Haba the Jut/`
- **LV2:** `~/.lv2/`
- **Standalone:** `~/.local/bin/BBD Chorus 1`

### macOS (Universal `arm64` + `x86_64`)

```bash
unzip BBD-Chorus-1-vX.Y.Z-macos-universal.zip
cd BBD-Chorus-1-vX.Y.Z-macos-universal
./install.sh
```

Release builds are ad-hoc signed (not Apple-notarized); `./install.sh` automatically clears `com.apple.quarantine`. Use `./install.sh --uninstall` to remove.

Manual plugin folders:
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/Haba the Jut/`
- **AU:** `~/Library/Audio/Plug-Ins/Components/`
- **LV2:** `~/Library/Audio/Plug-Ins/LV2/`
- **Standalone:** `/Applications/BBD Chorus 1.app`

### Windows (`x86_64`)

Extract `BBD-Chorus-1-vX.Y.Z-windows-x86_64.zip` and right-click `install.bat` → **Run as administrator** (use `uninstall.bat` to remove).

Manual plugin folders:
- **VST3:** `C:\Program Files\Common Files\VST3\Haba the Jut\`
- **LV2:** `C:\Program Files\Common Files\LV2\`
- **Standalone:** `Standalone\BBD Chorus 1.exe`

### Verifying Checksums

```bash
# Linux
sha256sum -c BBD-Chorus-1-vX.Y.Z-linux-x86_64.sha256

# macOS
shasum -a 256 -c BBD-Chorus-1-vX.Y.Z-macos-universal.sha256
```

```powershell
# Windows (PowerShell)
Get-FileHash .\BBD-Chorus-1-vX.Y.Z-windows-x86_64.zip -Algorithm SHA256
Get-Content .\BBD-Chorus-1-vX.Y.Z-windows-x86_64.sha256
```

## Building from Source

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

The built plugins are written to `build/BBDChorus1_artefacts/Release/`. To automatically copy plugins to your plugin directories after building (including VST3 into `.../VST3/Haba the Jut/`), add `-DPLUGIN_COPY_AFTER_BUILD=ON`.

---

## Credits & Third-Party Libraries

- **[JUCE Framework](https://juce.com/) ([GitHub](https://github.com/juce-framework/JUCE))**  
  Cross-platform C++ audio plugin and GUI framework by Raw Material Software Limited.  
  *License: GNU General Public License v3.0 (GPL-3.0) / JUCE Commercial License.*

- **[Steinberg VST3 Interface](https://www.steinberg.net/)**  
  VST is a registered trademark of Steinberg Media Technologies GmbH.

---

## License

Because this project uses the open-source edition of the **JUCE** framework, it is distributed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**.

---

## Author

**Hagen Barz** – [hagenbarz.de](https://hagenbarz.de)
