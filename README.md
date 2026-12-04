# Therapist Documentation Companion

Always-on-top native clinical note builder, floating companion overlay, and hybrid intervention search engine for **Liz Wegner Proprietary Software Collective**. Indexes **1,308 clinical interventions across 20 therapeutic modalities**, **160 session themes**, **12 clinical safety indicators**, and **12 care-plan statements**—running 100% locally with zero network requests.

> **Note on HTML Version:** The standalone HTML-only web version has been **completely mothballed** and archived (see [MOTHBALLED_HTML.md](file:///c:/Users/travi/.gemini/antigravity-ide/scratch/therapist-documentation-tool/MOTHBALLED_HTML.md)). All production development and distribution is centered on the native C++20 / Qt 6 Windows desktop companion.

---

## Production Release & Installation

### Windows Single-Click Setup (Recommended)
Download and run the installer from the release directory or GitHub Releases:
- **Installer Path:** [`release/TherapistDocumentationCompanion-Setup.exe`](file:///c:/Users/travi/.gemini/antigravity-ide/scratch/therapist-documentation-tool/release/TherapistDocumentationCompanion-Setup.exe)
- **Direct Download:** `https://github.com/travishulse/therapist-documentation-tool/releases/latest/download/TherapistDocumentationCompanion-Setup.exe`
- **Installation:** Per-user installation (`PrivilegesRequired=lowest`), requires no administrative rights, places a desktop shortcut, and runs immediately.

---

## Native Architecture & Capabilities

1. **4-State Kinematic Overlay:** Seamlessly transitions between `Orbital Puck` (72px), `Quick Strip` (single-line omnibar), `2×2 Matrix Sheet` (4-item Cowan working memory view), and `Full Clinical Studio`.
2. **True OS Drag-and-Drop:** Native Win32 / standard OS `QDrag` payload transfers clinical statements directly into any EHR browser form field (Chrome, Edge, Epic, Cerner, SimplePractice).
3. **Sub-Millisecond Search:** Okapi BM25 inverted index paired with TF-IDF Cosine Vector projections with zero runtime garbage collection pauses.
4. **Temporal Scaffolding:** Circadian ambient background drift, peripheral buoyancy reminders on idle, and return-to-window luminance cues.
5. **100% Local & Private:** Zero network telemetry, zero telemetry endpoints, strict air-gap compliance.

---

## Building the Native Companion from Source

```powershell
# Set up toolchain paths
$env:PATH = "C:\msys64\mingw64\bin;C:\Qt\6.6.0\mingw_64\bin;C:\Program Files\CMake\bin;" + $env:PATH

# Configure and compile release build
cmake -B production/build -S production -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:\Qt\6.6.0\mingw_64"
cmake --build production/build --parallel

# Run automated test suite
& .\production\build\tst_production_suite.exe

# Launch native application
& .\production\build\appTherapistDocumentationTool_Production.exe
```
