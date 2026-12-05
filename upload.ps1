# Builds the robot code and uploads it to the V5 brain (plugged in by USB,
# or through the controller plugged in by USB with the robot on and paired).
# Run from this folder:  powershell -ExecutionPolicy Bypass -File .\upload.ps1

$ErrorActionPreference = 'Stop'
$env:PATH = @(
    "$env:APPDATA\Python\Python312\Scripts",
    'C:\Program Files\Git\usr\bin',
    "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\ezwinports.make_Microsoft.Winget.Source_8wekyb3d8bbwe\bin",
    'C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin',
    $env:PATH
) -join ';'
$env:PYTHONWARNINGS = 'ignore'

# Build from a short drive letter: the long folder path breaks the build (Windows path limit).
$proj = $PSScriptRoot
subst R: /D 2>$null | Out-Null
subst R: "$proj"
try {
    Push-Location R:\
    pros mu --slot 1 --name "Nameless"
} finally {
    Pop-Location
    subst R: /D | Out-Null
}
