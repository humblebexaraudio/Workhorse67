# Workhorse 67 — variable-mu limiter by Humble Bexar Audio (AU / VST3 / AUv3 for macOS, Windows and iOS)

An original two-channel tube limiter modelled on the behaviour of the classic late-1950s variable-mu limiter: a feedback side-chain biasing remote-cutoff tubes towards cut-off, so the ratio rises smoothly with level. It has the original's six Time Constants (including the two program-dependent ones), DC Threshold (bias), Lat/Vert (mid/side) operation and stereo link. A **Character** switch adds three more gain cells: **Normal**, **Optical**, **FET** and **Insane**.

![Workhorse 67, Silver finish](docs/images/silver.png)

## How it works
- **Feedback side-chain, solved every sample.** The side-chain listens to the gain cell's *output*, like the hardware. Instead of a one-sample-delayed loop (which can go unstable at fast attack), the cap-voltage equation is solved implicitly with Newton iteration each sample, so the loop is zero-delay and stable at any setting and sample rate.
- **Gain law:** an exponential (remote-cutoff) law with a soft knee. The DC Threshold control changes the law's steepness and knee width the way the bias trim does on the hardware.
- **Release networks:** TC 1–4 are single RC networks; TC 5 and 6 add one and two slow caps that only charge during sustained limiting, so short peaks recover fast and long passages recover slowly.
- **Colour:** input-transformer saturation that affects the low end first; push-pull gain-cell harmonics (mostly 3rd, growing with gain reduction, with a little 2nd from imbalance); a soft output shoulder, slight HF roll-off and DC blocking. Everything runs at 2× oversampling.
- **Characters** swap the gain law, time-constant tables and colour:
  - **Normal:** variable-mu, ~2:1 near threshold rising to hard limiting.
  - **Optical:** 5–20 ms attack, quick release to about half, then a slow memory tail; ~3:1; mostly 2nd harmonic.
  - **FET:** 20 µs–0.8 ms attack, 50 ms–1.1 s release, ~8:1, hard knee, brighter, odd harmonics.
  - **Insane:** steep law plus a feed-forward stage outside the loop that over-compresses (louder input comes out quieter), hot drive into the output stage.

## Controls
| Control | Range | What it does |
|---|---|---|
| **INPUT GAIN** (per channel) | −20 to +20 dB | Level into the limiter. |
| **THRESHOLD** (per channel) | 0 to 10 | Side-chain gain: onset at about +2 dBFS at 0, −14 dBFS at 5, −30 dBFS at 10. |
| **TIME CONSTANT** (per channel) | 1–6 | Attack/release network. The readout shows the times for the current Character. |
| **DC THRESHOLD** (per channel) | 0 to 10 | Bias: low = softer knee, gentler; high = harder, sooner. 5 is centre. |
| **CHARACTER** | Normal, Optical, FET, Insane | Gain-cell type, with an LED on each button. |
| **AGC** | L/R, LAT/VERT | Left/right or mid/side (Channel 1 = lateral/mid, Channel 2 = vertical/side). |
| **STEREO LINK** | on/off | Shares one control voltage between channels. |
| **OUTPUT** | −24 to +24 dB | Make-up gain. |
| **MIX** | Dry–Wet | Parallel limiting, time-aligned. |
| **POWER** | on/off | Bat-handle switch and red pilot jewel; click-free bypass at constant latency. |
| **GR meters** | 0–20 dB | Back-lit needle meters, red zone from 10 dB. |

Normal time constants: 1 = 0.2 ms / 0.3 s, 2 = 0.2 ms / 0.8 s, 3 = 0.4 ms / 2 s, 4 = 0.8 ms / 5 s, 5 = 0.4 ms / 2 s → 10 s, 6 = 0.4 ms / 0.3 s → 10 s → 25 s.

## The panel
The faceplate is drawn live in code: an eggshell-enamel plate with a fine orange-peel texture and satin sheen, four rack-slot Phillips screws, two back-lit needle meters in chrome-lipped bezels, fluted black bakelite knobs, chicken-head selectors for Time Constant and AGC, push buttons with LEDs, a chrome bat-handle power switch, a faceted red pilot jewel, amber readouts, and the **Humble Bexar** circle badge (on a white disc) at the bottom right with HUMBLE BEXAR AUDIO printed beneath it.

### Faceplate finishes
Choose a finish with the **FINISH** swatches at the **bottom left of the faceplate**, laid out as on SoftSpoken: the selected swatch has an amber ring and its name is shown beside the FINISH label. Right-clicking the faceplate or clicking the WORKHORSE 67 logo gives the same choices. All three are **eggshell enamel**:

| Finish | Look | Lettering |
|---|---|---|
| **Silver** (default) | Silver-grey enamel with a faint metallic flake | Black |
| **Olive** | Olive-green enamel | Cream |
| **Aged Copper** | Copper enamel, softly darkened and mottled with age, a hint of patina at the edges | Cream |

| Olive | Aged Copper |
|---|---|
| ![](docs/images/olive.png) | ![](docs/images/aged-copper.png) |

The finish is saved with the session, and the last one picked becomes the default for new instances (`~/Library/Application Support/Humble Bexar Audio/Workhorse67.settings`, or `%APPDATA%\Humble Bexar Audio\Workhorse67.settings` on Windows).

- **Knobs:** drag; double-click resets.
- **Resizing:** drag the corner, 50 % to 150 % of 1200 × 600.
- **Changing the look:** colours are in `ui::palette()` in `PluginEditor.cpp`; the enamel texture is in `Panel::renderBackground()`; positions are in namespace `geo` and `knobSpecs()`. The badge is `geo::badge`; its artwork is `Resources/badge.png`.
- **Fonts:** Liberation Sans/Serif (SIL OFL) and DejaVu Sans Condensed are embedded from `Resources/fonts` (see `LICENSES.txt`), so the panel looks the same everywhere.

## User guide
`docs/Workhorse 67 User Guide.pdf` follows the Frazzler guide's structure: installing on macOS, Windows and iOS, quick start, every control, time constants and characters, finishes, starting settings, troubleshooting and uninstalling. Both installers include it (macOS: `/Applications/Humble Bexar Audio/`; Windows: `C:\Program Files\Humble Bexar Audio\Workhorse 67\` plus a Start menu shortcut).

Rebuild it with `python3 docs/make_user_guide.py` (needs `pip install reportlab pillow`). Its screenshots in `docs/images` are rendered by the real editor code: build with `-DWORKHORSE_SNAPSHOT=ON` and run `workhorse_snapshot docs/images 2`.

## Build (macOS)
Requirements: Xcode, CMake 3.22+ (`brew install cmake`), and internet access the first time (JUCE 8.0.4 is downloaded automatically).

```bash
cd Workhorse
cmake -B build -G Xcode
cmake --build build --config Release
```

The build copies `Workhorse 67.component` (AU) and `Workhorse 67.vst3` into `~/Library/Audio/Plug-Ins/`. The standalone app is in `build/Workhorse_artefacts/Release/Standalone/`. The binary is universal (Apple Silicon + Intel) and runs on **macOS 12.7 (Monterey) or later**.

**Windows:** `cmake -B build` then `cmake --build build --config Release` with Visual Studio 2022 or newer builds the VST3 and standalone app. Pick formats with `-DWORKHORSE_FORMATS="VST3;Standalone"`.

### Validate and load in Logic
```bash
auval -v aufx Wh67 Hmbx
```
Then **Audio FX → Audio Units → Humble Bexar Audio → Workhorse 67**. If it's missing: **Logic Pro → Settings → Plug-in Manager → Reset & Rescan Selection**.

## Building for iPhone and iPad (AUv3)
Requirements: a Mac with Xcode and an Apple account in **Xcode › Settings › Accounts** (free for your own devices; TestFlight/App Store need the paid program). Runs on **iOS / iPadOS 13 or later**.

```bash
cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS
open build-ios/Workhorse.xcodeproj
```
1. Set your team under **Signing & Capabilities** for **Workhorse_Standalone** and **Workhorse_AUv3** (if the bundle ID is taken, change `BUNDLE_ID` in `CMakeLists.txt`).
2. Run **Workhorse_Standalone** on your device, open it once, then add it in GarageBand, Logic Pro for iPad, AUM or Cubasis (**Audio Units › Humble Bexar Audio › Workhorse 67**).

Or: `TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh` (add `METHOD=app-store` for TestFlight/App Store).

## Tests
The DSP core (`Source/WorkhorseDSP.h`) is plain C++ with its own tests: static curves for all four characters, threshold and bias behaviour, attack times, TC 1→4 release ordering, program-dependent release on TC 5/6, the Optical two-stage release, harmonic content, Insane over-compression, bit-exact Mix 0 and Power off, Lat/Vert mono integrity, link, and stability at extreme settings from 88.2 to 384 kHz (oversampled rates).

```bash
cmake -B build-tests -DWORKHORSE_TESTS_ONLY=ON
cmake --build build-tests
./build-tests/workhorse_tests
```

## Installers
- **macOS:** after a Release build, `./installer/macos/make_installer.sh` → `dist/Workhorse67-1.0.0-macOS.pkg` (AU, VST3 and guide for all users, with Customize). Unsigned works but needs Control-click → Open or **Open Anyway** in Privacy & Security (Security & Privacy on macOS 12). For no warnings set `APP_CERT`, `INST_CERT` and `NOTARY_PROFILE` (see the script header).
- **Windows:** `iscc installer\windows\Workhorse67.iss` ([Inno Setup 6](https://jrsoftware.org/isinfo.php)) → `dist\Workhorse67-1.0.0-Windows-Setup.exe` (VST3, standalone, guide, Start menu shortcuts, uninstaller).
- **GitHub (no Mac or PC needed):** push this folder; `.github/workflows/build.yml` runs the tests, builds the guide, then the macOS `.pkg` (checked with auval), the Windows setup `.exe`, and an unsigned iOS compile check. Download from the run's **Artifacts**. Signing secrets are listed at the top of the workflow.

## Customizing
Manufacturer code `Hmbx`, plug-in code `Wh67`, bundle ID `com.humblebexaraudio.workhorse67` (all in `CMakeLists.txt`). Keep them unchanged in future versions so sessions keep loading.

Sound tuning is in `Source/WorkhorseDSP.h`:
- `characterSpec()`: gain law, knee, time-constant tables and colour amounts for each character
- `thresholdDb()`: how the Threshold and DC Threshold knobs map to the onset level
- `shoulder()`: the output stage

## Source layout
| File | Purpose |
|---|---|
| `Source/WorkhorseDSP.h` | Gain cells, implicit feedback solver, RC networks, colour, Lat/Vert, link, mix (no JUCE) |
| `Source/PluginProcessor.*` | Parameters, 2× oversampling, latency, mono/stereo, state, finish default |
| `Source/PluginEditor.*` | Enamel faceplate, knobs, meters, LEDs, switches, screws, finish swatches |
| `Resources/badge.png` | Humble Bexar circle badge on the faceplate and guide cover (replace it to update the badge) |
| `Resources/fonts/` | Embedded fonts and their licences |
| `tools/snapshot.cpp` | Renders faceplate screenshots and runs an end-to-end audio check |
| `docs/make_user_guide.py` | Builds the user guide |
| `installer/macos`, `installer/windows`, `installer/ios` | Installers and iOS export |
| `tests/core_test.cpp` | DSP tests |

## A note on naming and accuracy
"Fairchild" is a trademark of its owner. Workhorse 67 is an independent design inspired by that style of limiter; it doesn't use the name, faceplate or any code, and isn't affiliated with them. Keep it that way if you release it publicly. The Normal mode follows the original's published time constants and documented circuit behaviour, but it was not calibrated against measurements of a real unit, so treat it as a faithful model rather than a null-test match.
