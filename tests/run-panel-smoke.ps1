param(
    [string]$WindhawkRoot = (Join-Path $env:ProgramFiles 'Windhawk'),
    [string[]]$Arguments = @()
)
$ErrorActionPreference = 'Stop'
$compilerRoot = Join-Path $WindhawkRoot 'Compiler'
$compiler = Join-Path $compilerRoot 'bin\clang++.exe'
$outputDirectory = Join-Path $PSScriptRoot '..\build-panel-smoke'
New-Item -ItemType Directory -Force -Path $outputDirectory | Out-Null
$output = Join-Path $outputDirectory 'panel-smoke.exe'
$source = Join-Path $PSScriptRoot 'panel-smoke.cpp'
Push-Location $compilerRoot
try {
    & $compiler '-std=c++23' '-O2' '-static' '-DUNICODE' '-D_UNICODE' `
        '-DWH_MOD' '-DWH_EDITING' '-DWIN32_LEAN_AND_MEAN' `
        '-DWINVER=0x0A00' '-D_WIN32_WINNT=0x0A00' '-D_WIN32_IE=0x0A00' `
        '-target' 'x86_64-w64-mingw32' $source '-o' $output `
        '-lole32' '-loleaut32' '-lruntimeobject' '-lpdh' '-ldxgi' '-lcomctl32' '-lgdi32' '-lgdiplus' '-liphlpapi' '-lws2_32' '-ldwmapi' '-lversion'
    if ($LASTEXITCODE -ne 0) { throw "Panel smoke-test build failed: $LASTEXITCODE" }
} finally {
    Pop-Location
}
& $output @Arguments
if ($LASTEXITCODE -ne 0) { throw "Panel smoke-test failed: $LASTEXITCODE" }
