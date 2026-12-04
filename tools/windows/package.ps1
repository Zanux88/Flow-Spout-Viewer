# © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
# Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
# È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
# Rilasciato sotto Licenza Commerciale Proprietaria.

# Puts Flow Spout Viewer together in dist\Flow Spout Viewer (the program, Qt
# next to it, the licences), zips it and makes the installer.
#
#   tools\windows\package.ps1 -Build build [-Redist vc_redist.x64.exe]
#
# windeployqt and iscc (Inno Setup 6.6 or later) must be on the PATH, or
# Inno Setup in its usual folder.

param(
    [string]$Build = "build",
    [string]$Redist = "",
    [string]$Out = "dist"
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location $root

$version = (Select-String -Path CMakeLists.txt -Pattern 'VERSION (\d+\.\d+\.\d+)').Matches[0].Groups[1].Value
$dist = Join-Path $Out "Flow Spout Viewer"
if (Test-Path $dist) { Remove-Item -Recurse -Force $dist }
New-Item -ItemType Directory -Force $dist | Out-Null

$exe = Get-ChildItem -Recurse -Path $Build -Filter "flow-spout-viewer.exe" | Select-Object -First 1
if (-not $exe) { throw "flow-spout-viewer.exe not found in $Build" }
Copy-Item $exe.FullName $dist
$pdb = [IO.Path]::ChangeExtension($exe.FullName, ".pdb")
if (Test-Path $pdb) { Copy-Item $pdb $dist }
windeployqt --release --no-translations --no-system-d3d-compiler --compiler-runtime "$dist\flow-spout-viewer.exe"
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }
if ($Redist) { Remove-Item -Force -ErrorAction SilentlyContinue "$dist\vc_redist.x64.exe" }

New-Item -ItemType Directory -Force "$dist\licenses" | Out-Null
Copy-Item licenses\* "$dist\licenses"
Copy-Item README.md "$dist\README.txt"

New-Item -ItemType Directory -Force $Out | Out-Null
Compress-Archive -Force -Path "$dist\*" -DestinationPath (Join-Path $Out "FlowSpoutViewer-$version-windows-x64-portable.zip")

if (-not (Get-Command iscc -ErrorAction SilentlyContinue)) {
    $iscc = "${env:ProgramFiles(x86)}\Inno Setup 6"
    if (-not (Test-Path "$iscc\iscc.exe")) { $iscc = "$env:ProgramFiles\Inno Setup 6" }
    $env:Path += ";$iscc"
}
$isccArgs = @("/DAppVersion=$version", "/DSourceDir=$((Resolve-Path $dist).Path)", "/DOutputDir=$((Resolve-Path $Out).Path)")
if ($Redist) { $isccArgs += "/DRedistFile=$((Resolve-Path $Redist).Path)" }
iscc @isccArgs installer\flow-spout-viewer.iss
if ($LASTEXITCODE -ne 0) { throw "iscc failed" }
"VERSION=$version"
