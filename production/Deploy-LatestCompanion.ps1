# Deploy-LatestCompanion.ps1
# Builds, stages, installs, and updates the Desktop shortcut for human testing.

$ErrorActionPreference = "Stop"

$workspaceRoot = "c:\Users\travi\.gemini\antigravity-ide\scratch\therapist-documentation-tool"
$installDir = "C:\Users\travi\AppData\Local\Therapist Documentation Companion"
$stagingDir = "$workspaceRoot\production\staging"
$buildDir = "$workspaceRoot\production\build"
$desktop = [Environment]::GetFolderPath("Desktop")
$shortcutPath = Join-Path $desktop "Therapist Documentation Companion.lnk"

Write-Host ">>> Updating Therapist Documentation Companion..." -ForegroundColor Cyan

# 1. Ensure build toolchain is in PATH
$env:PATH = "C:\msys64\mingw64\bin;C:\Qt\6.6.0\mingw_64\bin;C:\Program Files\CMake\bin;" + $env:PATH

# 2. Compile latest source
cmake --build $buildDir --parallel
if ($LASTEXITCODE -ne 0) {
    Write-Error "Build failed with exit code $LASTEXITCODE"
    exit $LASTEXITCODE
}

# 3. Run test suite
& "$buildDir\tst_production_suite.exe"
if ($LASTEXITCODE -ne 0) {
    Write-Error "Test suite failed with exit code $LASTEXITCODE"
    exit $LASTEXITCODE
}

# 4. Copy to staging and local app installation directory
$buildExe = "$buildDir\appTherapistDocumentationTool_Production.exe"
$installedExe = "$installDir\TherapistDocumentationCompanion.exe"
$stagingExe = "$stagingDir\TherapistDocumentationCompanion.exe"
$qmlSrc = "$workspaceRoot\production\src\ui\MainScene.qml"

if (!(Test-Path $installDir)) {
    New-Item -ItemType Directory -Path $installDir -Force | Out-Null
}
if (!(Test-Path $stagingDir)) {
    New-Item -ItemType Directory -Path $stagingDir -Force | Out-Null
}

Copy-Item $buildExe -Destination $stagingExe -Force
Copy-Item $buildExe -Destination $installedExe -Force
Copy-Item $qmlSrc -Destination "$stagingDir\MainScene.qml" -Force
Copy-Item $qmlSrc -Destination "$installDir\MainScene.qml" -Force

# 5. Verify and ensure Desktop shortcut points directly to installed executable
$WshShell = New-Object -ComObject WScript.Shell
$Shortcut = $WshShell.CreateShortcut($shortcutPath)
$Shortcut.TargetPath = $installedExe
$Shortcut.WorkingDirectory = $installDir
$Shortcut.Description = "Clinical Documentation Companion (Native Production)"
$Shortcut.IconLocation = "$installedExe,0"
$Shortcut.Save()

# 6. Run quick smoke test verification
& $installedExe --smoke-test
if ($LASTEXITCODE -ne 0) {
    Write-Error "Smoke test failed with exit code $LASTEXITCODE"
    exit $LASTEXITCODE
}

Write-Host ">>> Successfully deployed and verified latest version to Desktop shortcut." -ForegroundColor Green

