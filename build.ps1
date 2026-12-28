# Builds DriveView into dist\. Needs LLVM-MinGW (https://github.com/mstorsjo/llvm-mingw) and Windows.
#   .\build.ps1 -Toolchain C:\llvm-mingw\bin [-Test] [-Game <game_scarlett_master.exe>]
param(
    [string]$Toolchain = $env:LLVM_MINGW_BIN,
    [switch]$Test,
    [string]$Game      # your own copy of the game file: also runs the finished plugin in a pretend game
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$out = Join-Path $root 'build'
$dist = Join-Path $root 'dist'
New-Item -ItemType Directory -Force $out, $dist | Out-Null

function Find-Tool([string]$name) {
    if ($Toolchain) { $p = Join-Path $Toolchain "$name.exe"; if (Test-Path $p) { return $p } }
    $c = Get-Command $name -ErrorAction SilentlyContinue
    if ($c) { return $c.Source }
    throw "$name not found. Pass -Toolchain <llvm-mingw>\bin."
}
function Invoke-Tool([string]$exe, [string[]]$arguments) {
    & $exe @arguments
    if ($LASTEXITCODE -ne 0) { throw "$(Split-Path $exe -Leaf) failed ($LASTEXITCODE)" }
}

$cc = Find-Tool 'x86_64-w64-mingw32-clang'
$cxx = Find-Tool 'x86_64-w64-mingw32-clang++'
$rc = Find-Tool 'x86_64-w64-mingw32-windres'
$src = Join-Path $root 'src'
$mh = Join-Path $root 'third_party\minhook'

$version = [regex]::Match((Get-Content "$src\state.h" -Raw), 'DV_VERSION "([^"]+)"').Groups[1].Value
Write-Host "DriveView $version"

$objects = @()
foreach ($f in 'buffer', 'hook', 'trampoline', 'hde\hde64') {
    $o = Join-Path $out ((Split-Path $f -Leaf) + '-mh.o')
    Invoke-Tool $cc @('-c', '-O2', '-DWIN32_LEAN_AND_MEAN', "-I$mh\include", "$mh\src\$f.c", '-o', $o)
    $objects += $o
}
$flags = @('-std=c++17', '-O2', '-mcx16', '-Wall', '-Wextra', '-Wno-cast-function-type-mismatch', '-Wno-unused-parameter',
    '-Wno-missing-field-initializers', '-fno-exceptions', '-fno-rtti', '-DUNICODE', '-D_UNICODE', "-I$mh\include", "-I$root\third_party\vise", "-I$src")
foreach ($f in 'main', 'game', 'hook', 'filters', 'menu', 'text', 'ui') {
    $o = Join-Path $out "$f.o"
    Invoke-Tool $cxx ($flags + @('-c', "$src\$f.cpp", '-o', $o))
    $objects += $o
}
$libs = @('-lgdiplus', '-lgdi32', '-luser32', '-lhid', '-lole32')
Invoke-Tool $rc @('-i', "$src\version.rc", '-o', "$out\version.o")
$asi = Join-Path $dist 'DriveView.asi'
Invoke-Tool $cxx (@('-shared', '-static', '-s', '-o', $asi) + $objects + @("$out\version.o") + $libs)

if ($Test) {
    Invoke-Tool $cxx ($flags + @("$root\tests\test_camera.cpp", '-static', '-o', "$out\test_camera.exe"))
    Invoke-Tool "$out\test_camera.exe" @()
    Invoke-Tool $cxx ($flags + @("$root\tests\test_menu.cpp") + $objects + @('-municode', '-static', '-o', "$out\test_menu.exe") + $libs)
    $d = Join-Path $out 'run-menu'
    if (Test-Path $d) { Remove-Item $d -Recurse -Force }
    New-Item -ItemType Directory -Force $d | Out-Null
    Invoke-Tool "$out\test_menu.exe" @($d)
    Invoke-Tool $cxx ($flags + @("$root\tests\test_loaders.cpp", '-municode', '-static', '-o', "$out\test_loaders.exe", '-luser32'))
    Invoke-Tool $cxx ($flags + @('-shared', "$root\tests\fake_vicehook.cpp", '-static', '-o', "$out\ViceHook.dll"))
    Invoke-Tool $cxx ($flags + @('-shared', "$root\tests\fake_sdl3.cpp", '-static', '-o', "$out\SDL3.dll"))
    if (-not $Game) { Write-Host 'the pretend game was not run: -Game says where your copy of the game file is' }
    else { foreach ($mode in 'vise', 'vicehook', 'off') {
        $d = Join-Path $out "run-$mode"
        if (Test-Path $d) { Remove-Item $d -Recurse -Force }
        New-Item -ItemType Directory -Force $d | Out-Null
        Copy-Item $asi $d
        if ($mode -eq 'vise') { Copy-Item "$out\SDL3.dll" $d }
        if ($mode -eq 'vicehook') { Copy-Item "$out\ViceHook.dll" $d }
        Invoke-Tool "$out\test_loaders.exe" @($mode, $d, $Game)
    } }
}

# Zip laid out like VISE's folder: extract it next to vise_core.dll. The pages go in DriveView's own folder, so that
# they never replace the launcher's README or LICENSE.
$stage = Join-Path $out 'zip'
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force "$stage\plugins\DriveView" | Out-Null
Copy-Item $asi "$stage\plugins\"
foreach ($f in 'README.md', 'README.fr.md', 'LICENSE', 'THIRD-PARTY-NOTICES.md', 'CHANGELOG.md') { Copy-Item "$root\$f" "$stage\plugins\DriveView" }
Get-ChildItem $dist -Filter 'DriveView-*.zip' | Remove-Item -Force
$zip = Join-Path $dist "DriveView-$version.zip"
Compress-Archive -Path "$stage\*" -DestinationPath $zip

Get-ChildItem $dist -File | Where-Object Name -ne 'SHA256SUMS.txt' | Sort-Object Name | ForEach-Object {
    "$((Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.Name)"
} | Set-Content (Join-Path $dist 'SHA256SUMS.txt') -Encoding ascii
Get-Content (Join-Path $dist 'SHA256SUMS.txt')
