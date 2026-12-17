<#
.SYNOPSIS
Builds the tests in Debug and runs them with CTest.

.DESCRIPTION
Debug links the MSVC debug runtime, whose STL checks abort on an empty std::optional
dereference or an out-of-range index. Release builds keep these checks off, so such a
bug passes there. Needs Visual Studio with the C++ workload and Qt with its debug
libraries. CMake comes from PATH or from Visual Studio; no developer shell is needed.

.EXAMPLE
powershell -NoProfile -ExecutionPolicy Bypass -File tests\run_debug.ps1
#>
param(
    # Qt prefix such as C:\Qt\6.12.0\msvc2022_64 (default: QT_DIR, then the newest in C:\Qt).
    [string]$QtDir = $env:QT_DIR,
    # Build tree of the Debug tests, reused between runs.
    [string]$BuildDir = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build\debug')
)
$ErrorActionPreference = 'Stop'

if (-not $QtDir) {
    $QtDir = Get-ChildItem 'C:\Qt\*\msvc*_64' -Directory -ErrorAction SilentlyContinue |
        Sort-Object { [version]$_.Parent.Name } -Descending |
        Select-Object -First 1 -ExpandProperty FullName
}
if (-not $QtDir -or -not (Test-Path (Join-Path $QtDir 'bin\Qt6Cored.dll'))) {
    throw "Qt with debug libraries was not found (QtDir: '$QtDir'); pass -QtDir or set QT_DIR"
}

$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $studio = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $cmake = Join-Path "$studio" 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
}
if (-not (Test-Path $cmake)) { throw 'CMake was not found on PATH or in Visual Studio' }
$ctest = Join-Path (Split-Path $cmake -Parent) 'ctest.exe'

$source = Split-Path $PSScriptRoot -Parent
Write-Host "Qt: $QtDir"
& $cmake -S $source -B $BuildDir "-DCMAKE_PREFIX_PATH=$QtDir"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& $cmake --build $BuildDir --config Debug --parallel
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& $ctest --test-dir $BuildDir -C Debug --output-on-failure --timeout 300
exit $LASTEXITCODE
