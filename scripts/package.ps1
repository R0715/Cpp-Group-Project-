# Run in an x64 Visual Studio developer shell with Ninja and CMake on PATH.
param([Parameter(Mandatory)][string]$QtRoot)
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot
$work = Join-Path $root ("out/release-" + [guid]::NewGuid().ToString("N"))
$build = Join-Path $work "build"
$stage = Join-Path $work "Arena"
New-Item -ItemType Directory -Path $stage | Out-Null
cmake -S $root -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$QtRoot" -DCMAKE_CXX_COMPILER=cl
if ($LASTEXITCODE) { throw "Configuration failed" }
cmake --build $build --parallel 6
if ($LASTEXITCODE) { throw "Build failed" }
$exe = "PokemonBattleSimulator.exe"
Copy-Item "$build/$exe" $stage
New-Item -ItemType Directory "$stage/resources" | Out-Null
Copy-Item "$root/resources/images" "$stage/resources" -Recurse
foreach ($file in "pokemon_data","item_data","move_data","type_chart") {
    Copy-Item "$root/resources/$file.json" "$stage/resources"
}
& "$QtRoot/bin/windeployqt.exe" --release --no-compiler-runtime --no-translations --no-opengl-sw "$stage/$exe"
if ($LASTEXITCODE) { throw "Qt deployment failed" }
if (!$env:VCToolsRedistDir) { throw "Open an x64 VS developer shell" }
Copy-Item "$env:VCToolsRedistDir/x64/Microsoft.VC*.CRT/*.dll" $stage
$zip = Join-Path $work "Arena-Windows.zip"
Compress-Archive -Path $stage -DestinationPath $zip
Expand-Archive $zip "$work/check"
$check = "$work/check/Arena"
foreach ($file in "platforms/qwindows.dll","imageformats/qgif.dll","sqldrivers/qsqlite.dll","vcruntime140.dll") {
    if (!(Test-Path "$check/$file")) { throw "Missing $file" }
}
$start = [Diagnostics.ProcessStartInfo]::new("$check/$exe","--self-test")
$start.WorkingDirectory = $check
$start.UseShellExecute = $false
$start.EnvironmentVariables["PATH"] = "$env:SystemRoot\System32;$env:SystemRoot"
$start.EnvironmentVariables["QT_FORCE_STDERR_LOGGING"]="1"
foreach ($key in "QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QT_QPA_PLATFORM") {
    $start.EnvironmentVariables.Remove($key)
}
$p = [Diagnostics.Process]::Start($start)
if (!$p.WaitForExit(30000)) { $p.Kill(); throw "Timed out" }
if ($p.ExitCode) { throw "Smoke test failed" }
Write-Output "Verified $zip"
