# Matrix-Simulator

Version: 1.4.0  
Changelog: [CHANGELOG.md](CHANGELOG.md)  
License: [LICENSE](LICENSE)  
User manuals: English and French PDFs (Typst sources under `Documentation/Manuals/`; compiled PDFs ship in GitHub Release ZIPs)  
Manufacturer: Ten Square Software  
Type: Standalone GUI app (`juce_add_gui_app`) — not an AU/VST3 plugin

Answers Universal Device Inquiry as a Matrix-1000, Matrix-6/6R (provisional
inquiry), or Unknown Device over MIDI (IAC / OS MIDI). The realistic Matrix-6/6R
profile stays silent on Inquiry and answers a Master-parameters request with a
discovery-grade dump (Matrix-Control fallback path). Useful for development and
travel without Matrix hardware.

Scaffold follows Luthier-style multi-platform CMake (public presets,
`.luthier.json` sidecar). Product code remains a GUI app.

## First clone

A stranger should be able to configure this tree without the maintainer disk.

1. Install the prerequisites for your OS (below).
2. Set `JUCE_DIR` if JUCE 9 is not in a standard location (`/Applications/JUCE`, `C:/Program Files/JUCE`, `/usr/local/JUCE`).
3. Configure and build with a public preset from `CMakePresets.json`.
4. Run CTest.
5. Run the quality gate: `bash Scripts/quality/run_quality_gate.sh`.

`CMakeUserPresets.json` stays local and is not in Git. Artefact copies are **opt-in and OFF by default**. Enable them only in a local user preset (`USER_COPY_TO_ARTEFACTS_DIR` and `ARTEFACTS_DIR` when copies are ON).

Apple Silicon Debug example:

```bash
export JUCE_DIR=/path/to/JUCE
cmake --preset macos-debug-arm64 && cmake --build --preset macos-debug-arm64
ctest --test-dir Builds/macOS/ARM/Debug --output-on-failure
bash Scripts/quality/run_quality_gate.sh
```

Install gate dependencies once: `python3 -m pip install -r Scripts/quality/requirements.txt`.

## Build Instructions

### Prerequisites

#### Windows

- Windows 10 or later
- **Cursor** or **VS Code** with **CMake Tools** (and C/C++ debugging if you use **F5**)
- **CMake 4.2+** (required for the default `windows-debug` / `windows-release` presets targeting **Visual Studio 2026**)
- **Visual Studio 2026** with **Desktop development with C++** workload (default presets)
- **Legacy:** if you only have **Visual Studio 2022**, use CMake 3.22+ and select `windows-debug-vs2022` / `windows-release-vs2022`
- JUCE 9 installed at `C:/Program Files/JUCE` (or set `JUCE_DIR` if elsewhere)
- Keep the project on an **ASCII-only** path (no accented or special characters in folder names). MSVC and JUCE's `.rc` resource step often fail on non-ASCII paths.

#### macOS

- macOS 13 or later
- **Cursor** or **VS Code** with **CMake Tools**
- CMake 3.22+, Ninja
- JUCE 9 installed at `/Applications/JUCE` (or set `JUCE_DIR` if elsewhere)

#### Linux

- Linux (e.g. Ubuntu 22.04)
- **Cursor** or **VS Code** with **CMake Tools**
- CMake 3.22+, Ninja, GDB-capable toolchain (example: `sudo apt install ninja-build build-essential gdb`)
- JUCE 9 installed at `/usr/local/JUCE` (or set `JUCE_DIR` if elsewhere)

### Environment Setup

JUCE is resolved in order: CMake cache / `-DJUCE_DIR`, env `JUCE_DIR`, then
platform defaults (`/Applications/JUCE`, `C:/Program Files/JUCE`, `/usr/local/JUCE`).

### Build

Build directories are separated by platform and architecture
(`Builds/Windows`, `Builds/macOS/ARM`, `Builds/macOS/Intel`,
`Builds/macOS/Universal`, `Builds/Linux`) to avoid mixing outputs.

Public presets live in `CMakePresets.json`.

#### macOS Apple Silicon

```bash
cmake --preset macos-debug-arm64
cmake --build --preset macos-debug-arm64
```

App:

`Builds/macOS/ARM/Debug/Matrix-Simulator_artefacts/Debug/Matrix-Simulator.app`

#### macOS Intel

These presets are native on Mac Intel. On Apple Silicon, configure is rejected;
use an ARM preset (`macos-debug-arm64` / `macos-release-arm64`) or Universal.
On Mac Intel, the Apple Silicon (ARM) presets are rejected at configure — stay
on this Intel native flow.

```bash
cmake --preset macos-debug-x86_64
cmake --build --preset macos-debug-x86_64
```

#### macOS Universal

```bash
cmake --preset macos-debug-universal
cmake --build --preset macos-debug-universal
```

#### Windows

```powershell
cmake --preset windows-debug
cmake --build --preset windows-debug --config Debug
```

App:

`Builds/Windows/Matrix-Simulator_artefacts/Debug/Matrix-Simulator.exe`

#### Linux

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
```

App:

`Builds/Linux/Debug/Matrix-Simulator_artefacts/Debug/Matrix-Simulator`

### Artefacts copy

Copies are **OFF** by default. When `USER_COPY_TO_ARTEFACTS_DIR` is ON and
`ARTEFACTS_DIR` is set locally (not in Git), the built app is copied after
build under `{ARTEFACTS_DIR}/{OS}/…/Standalone/`, for example:

- macOS ARM: `…/macOS/ARM/Standalone/Matrix-Simulator.app`
- Windows: `…/Windows/Standalone/Matrix-Simulator.exe`
- Linux: `…/Linux/Standalone/Matrix-Simulator`

If copies are ON and `ARTEFACTS_DIR` is empty, configure fails.

### Unit tests

Console target `Matrix-Simulator_Tests` (JUCE `UnitTest`). Public build presets
build the app and the test binary. Example on macOS Apple Silicon:

```bash
cmake --build --preset macos-debug-arm64
ctest --test-dir Builds/macOS/ARM/Debug --output-on-failure
```

GUI layout and IAC / OS MIDI ports stay manual checks.

### Tagged release gate

A tag `X.Y.Z` (no `v` prefix) runs `.github/workflows/release.yml`. The tag must equal the CMake version in `CMakeLists.txt`. The tagged commit must be on `main` with green `ci-success`. CI then rebuilds the public Release presets, replays CTest, packs one ZIP per OS, and creates a public GitHub Release.

Release assets for version `X.Y.Z`:

- `Matrix-Simulator-X.Y.Z-macOS.zip` — Universal build (Apple Silicon and Intel)
- `Matrix-Simulator-X.Y.Z-Windows.zip`
- `Matrix-Simulator-X.Y.Z-Linux.zip`
- `SHA256SUMS.txt`

Each ZIP contains the platform app, `LICENSE`, a short `README.txt`, and the English and French user manuals under `Documentation/`.

Verify one downloaded ZIP against its line in `SHA256SUMS.txt`. On macOS:

```bash
grep 'Matrix-Simulator-X.Y.Z-macOS.zip' SHA256SUMS.txt | shasum -a 256 -c
```

On Linux, `sha256sum -c` is equivalent. On Windows:

```powershell
certutil -hashfile Matrix-Simulator-X.Y.Z-Windows.zip SHA256
Get-FileHash Matrix-Simulator-X.Y.Z-Windows.zip -Algorithm SHA256
```

Compare the printed digest with the matching `SHA256SUMS.txt` line.

Local one-machine Release builds use the public presets. CI is the three-OS path.

macOS Apple Silicon (or Universal on either Mac):

```bash
cmake --preset macos-release-universal && cmake --build --preset macos-release-universal
```

Windows:

```powershell
cmake --preset windows-release
cmake --build --preset windows-release --config Release
```

Linux:

```bash
cmake --preset linux-release && cmake --build --preset linux-release
```

Keep `macos-release-arm64` and `macos-release-x86_64` for local single-architecture builds.

First open after download:

- **macOS:** extract with Finder, Archive Utility, or `ditto -x -k`. Do not use the `unzip` CLI; it can break the ad-hoc signature. The app is not notarized. If Gatekeeper blocks it, open **System Settings → Privacy & Security**, then choose **Open Anyway**.
- **Windows:** enter the extracted `Matrix-Simulator-X.Y.Z-Windows` folder, then run `Matrix-Simulator.exe`. If SmartScreen warns, choose **More info**, then **Run anyway**.
- **Linux:** enter the extracted `Matrix-Simulator-X.Y.Z-Linux` folder, then `chmod +x Matrix-Simulator` and `./Matrix-Simulator`.

### Quality gate

From the repo root:

```bash
bash Scripts/quality/run_quality_gate.sh
```

### User manuals

Typst sources live under `Documentation/Manuals/`. Compile the English and French PDFs with:

```bash
bash Documentation/Manuals/compile-en.sh
bash Documentation/Manuals/compile-fr.sh
```

Requires [Typst](https://typst.app/docs/). GitHub Release ZIPs include both PDFs under `Documentation/`. The compiled PDFs are generated and are not stored in Git.

## Usage

1. Enable a virtual MIDI path (macOS: **IAC Driver** in Audio MIDI Setup).
2. Launch **Matrix-Simulator**. Choose **Synth Profile**:
   - **Matrix-1000** — Device Inquiry reply member `02 00`
   - **Matrix-6/6R (realistic)** — ignore Inquiry; answer Master-parameters request (Control discovery fallback)
   - **Matrix-6/6R (provisional inquiry)** — Device Inquiry reply member `01 00` (no Master dump)
   - **Unknown Device** — Device Inquiry reply member `00 00`
3. Select **MIDI From** then **MIDI To**.
4. Optional: **Options → Active MIDI Ports…** — checkboxes filter which ports appear in the combos.
5. Point a host editor’s MIDI output at the simulator’s **MIDI From**, and its MIDI input at the simulator’s **MIDI To**.
   (With Matrix-Control, whose From/To labels stay synth-centric, that means crossing the port picks between the two apps.)
6. Discovery with Matrix-Control:
   - Inquiry-capable profiles (Matrix-1000, provisional 6/6R, Unknown): send Universal Device Inquiry; expect a Device ID reply matching the profile.
   - Realistic Matrix-6/6R: Inquiry stays silent; after Control’s Inquiry timeout it requests Master parameters; the simulator replies with a 478-byte discovery Master dump so Control unlocks the Matrix-6 family (empty firmware version from Inquiry).

```
Host editor Out  -->  Simulator "MIDI From"
Host editor In   <--  Simulator "MIDI To"
```

Prefer distinct virtual buses for From vs To when possible.

After an IAC / Virtual MIDI disconnect–reconnect (or similar OS MIDI topology
change), **MIDI From** / **MIDI To** should restore the last remembered ports
automatically. Matching uses the stable endpoint unique-id token inside JUCE’s
`deviceUID endpointUID` identifier string, so a changed deviceUID prefix does
not wipe the selection to `(none)`.

## Protocol

### Device Inquiry

- Request: `F0 7E 7F 06 01 F7`
- Reply: `F0 7E <chan> 06 02 10 06 00 <memb-lo> <memb-hi> <rev0..3> F7`
- Manufacturer `10`, family `06 00` for Inquiry replies. Member bytes by **Synth Profile**:
  - Matrix-1000 → `02 00`
  - Matrix-6/6R (provisional inquiry) → `01 00`
  - Unknown Device → `00 00` (Oberheim-family reply that is neither Matrix model)
  - Matrix-6/6R (realistic) → **no Identity Reply** (Inquiry ignored; see Master below)
- `<rev0..3>` = up to 4 ASCII digits, **right-justified** with leading spaces (no decimal
  point). UI stores unpadded digits (default `111` = human 1.11); wire example
  `111` → `20 31 31 31` (` 111`). Older simulator builds that sent a dotted string
  (e.g. `1.11`) are intentionally incompatible with this hardware-accurate packing.
- Member / family bytes are defined only in `Source/DeviceInquiry.h`.
  Update them here if the Matrix Device Inquiry protocol bytes change.

### Master parameters (realistic Matrix-6/6R only)

- Request (Control discovery fallback): `F0 10 06 04 03 00 F7`
- Reply: Oberheim Master dump `F0 10 06 03 … F7`, fixed wire length **478** (zero-filled
  discovery stub; Control’s filter checks manufacturer `10`, device `06`, opcode `03H`,
  EOX, and length — it does not decode Master content for identity).
- Constants live in `Source/MatrixMaster.h` (not folded into Device Inquiry).
- Other profiles ignore this Master request (same as other non-inquiry SysEx).

## Out of scope (for now)

- Full Master parameter semantics, patch dumps, Remote Parameter Edit, or MASTER EDIT / SPLIT
  (discovery-grade Master dump for realistic 6/6R is in scope above)
- Distinct Matrix-6R Device Inquiry member or separate product type from Master alone
- Virtual MIDI setup beyond standard OS ports (IAC, loopMIDI, ALSA/JACK buses, etc.)
- Shipping as a plugin or inside another product’s AU / VST3 / Standalone binary

## License

Matrix-Simulator source code is licensed under the
[PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0),
with an **additional end-user grant** for official binaries. See [`LICENSE`](LICENSE).

In plain terms:

- **Official binaries** (website / GitHub Releases) are **free to use**, including for commercial music production, performance, teaching, and content creation.
- **Source code** is public so others can learn from the project (students, hobbyists, non-commercial experiments).
- **Commercial reuse of the source**, commercial redistribution, or competing products based on this work require a **separate agreement** with Ten Square Software.
- Optional support via [GitHub Sponsors](https://github.com/sponsors/tensquaresoftware) / donations is welcome and does not change these terms.

This is **source-available**, not OSI open source.
