---
name: capture-preview
description: Capture UI screenshots of all 4 overlay states after any UI/visual improvement and archive them under docs/preview/<version>/.
---

# Capture Preview Screenshots

Run this workflow after every UI or visual improvement:

1. Build and run the native test suite with `CAPTURE_UI_DIR` pointing to a versioned folder under `docs/preview/` (for example, `v2.1.0`):

```powershell
$version = "v2.1.0"
$previewDir = "$PWD\docs\preview\$version"
New-Item -ItemType Directory -Force -Path $previewDir | Out-Null

$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.6.0\mingw_64\bin;C:\Qt\Tools\CMake_64\bin;" + $env:PATH
cmake --build production\build --parallel
if ($LASTEXITCODE -eq 0) {
    $env:CAPTURE_UI_DIR = $previewDir
    & .\production\build\tst_production_suite.exe
}
```

2. Verify `state_0.png` through `state_3.png` exist in `docs/preview/<version>/` and inspect them.
