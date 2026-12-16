# Run in an x64 Visual Studio developer shell with Qt and Vulkan SDK installed.
param([ValidateRange(1, 64)][int]$Jobs = 4)
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)

function Invoke-Checked {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Command failed with exit code $LASTEXITCODE"
    }
}

if (-not $env:VSCMD_VER) {
    throw 'Open an x64 Visual Studio developer shell first.'
}
Invoke-Checked python @('scripts/prepare.py')
Invoke-Checked python @('scripts/prepare_randomizer.py')
Invoke-Checked java @('-Djava.awt.headless=true', '--class-path', 'build/randomizer/PokeRandoZX.jar',
                     'tests/RandomizerSmoke.java')
Invoke-Checked ./build/randomizer/runtime/bin/java.exe @('-jar', 'build/randomizer/PokeRandoZX.jar', 'cli', '--help')
Invoke-Checked python @('-m', 'unittest', 'discover', '-s', 'tests', '-p', 'test_native_bridge.py', '-v')
Invoke-Checked cmake @('-S', 'tests/native', '-B', 'build/native-tests', '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release')
Invoke-Checked cmake @('--build', 'build/native-tests', '--parallel', '2')
$previousQpa = $env:QT_QPA_PLATFORM
try {
    $env:QT_QPA_PLATFORM = 'offscreen'
    Invoke-Checked ./build/NativeRandomizerTest.exe @()
} finally {
    $env:QT_QPA_PLATFORM = $previousQpa
}
Invoke-Checked cl @('/nologo', '/std:c++20', '/EHsc', '/Zs',
                    '/I.cache/azahar/src', 'tests/artic_header.cpp')
Invoke-Checked cmake @(
    '-S', '.cache/azahar', '-B', 'build/windows-msvc', '-G', 'Ninja',
    '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_POLICY_VERSION_MINIMUM=3.5',
    '-DENABLE_QT=ON', '-DUSE_SYSTEM_QT=ON', '-DENABLE_QT_TRANSLATION=ON',
    '-DENABLE_QT_UPDATE_CHECKER=OFF', '-DENABLE_TESTS=ON',
    '-DUSE_SYSTEM_OPENSSL=OFF', '-DENABLE_ROOM_STANDALONE=OFF',
    '-DUSE_DISCORD_PRESENCE=OFF', '-DENABLE_LTO=OFF',
    '-DCITRA_WARNINGS_AS_ERRORS=OFF'
)
Invoke-Checked cmake @('--build', 'build/windows-msvc', '--parallel', "$Jobs")
Invoke-Checked ctest @('--test-dir', 'build/windows-msvc', '-C', 'Release',
                      '--output-on-failure', '--no-tests=error')
Invoke-Checked cmake @('--build', 'build/windows-msvc', '--target', 'bundle',
                      '--parallel', "$Jobs")
Invoke-Checked python @('scripts/package.py', '--toolchain', 'msvc')
