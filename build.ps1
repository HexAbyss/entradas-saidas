# Compila, testa e monta a pasta pronta para copiar em dist\EntradasSaidas.
$ErrorActionPreference = 'Stop'
$qt = if ($env:QT_DIR) { $env:QT_DIR } else { 'C:\Qt\6.8.3\msvc2022_64' }
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
$env:PATH = "$qt\bin;$env:PATH"

cmake -S $PSScriptRoot -B "$PSScriptRoot\build" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$qt"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build "$PSScriptRoot\build"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
ctest --test-dir "$PSScriptRoot\build" --output-on-failure
if ($LASTEXITCODE) { exit $LASTEXITCODE }

$dist = "$PSScriptRoot\dist\EntradasSaidas"
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
New-Item -ItemType Directory -Force $dist | Out-Null
Copy-Item "$PSScriptRoot\build\EntradasSaidas.exe" $dist
windeployqt --release --no-compiler-runtime --no-translations --no-system-d3d-compiler --no-system-dxc-compiler --no-opengl-sw `
    --skip-plugin-types generic,networkinformation,tls --exclude-plugins qsqlmimer,qsqlodbc,qsqlpsql "$dist\EntradasSaidas.exe" | Out-Null
if ($LASTEXITCODE) { exit $LASTEXITCODE }
New-Item -ItemType Directory -Force "$dist\translations" | Out-Null
Copy-Item "$qt\translations\qtbase_pt_BR.qm" "$dist\translations"
# DLLs do Visual C++, para rodar em um computador sem o Visual Studio.
Copy-Item "$env:VCToolsRedistDir\x64\Microsoft.VC*.CRT\*.dll" $dist
if (Test-Path "$PSScriptRoot\dados-iniciais\empresas.csv") {
    Copy-Item "$PSScriptRoot\dados-iniciais\empresas.csv" $dist
}
Write-Host "Pronto: $dist"
