# Puts everything that is shipped into a new or empty folder, from a Release build.
param([Parameter(Mandatory)][string]$To)
$ErrorActionPreference = 'Stop'
$base = (Resolve-Path "$PSScriptRoot\..").Path
if (!$env:Qt6_ROOT -or !$env:VCToolsRedistDir) { . "$base\..\local.ps1" }
$bin = "$base\build\windows-msvc-release\bin"
New-Item -ItemType Directory -Force -Path "$To\licences" | Out-Null
if (Get-ChildItem -LiteralPath $To -File) { throw "$To is not empty." }
Copy-Item -LiteralPath "$bin\OfflineMapsC17.exe", "$bin\offline-maps-cli.exe" -Destination $To
Copy-Item -LiteralPath "$base\content\world-overview.mbtiles" -Destination $To
Copy-Item -LiteralPath "$base\LICENSE" -Destination "$To\licences\LICENSE.txt"
Copy-Item -LiteralPath "$base\NOTICE.md" -Destination "$To\licences"
Copy-Item -Path "$base\installer\licences\*.txt" -Destination "$To\licences"
$crt = @(Get-ChildItem "$env:VCToolsRedistDir\x64\Microsoft.VC*.CRT" -Directory)
if ($crt.Count -ne 1) { throw 'Expected one folder of runtime files.' }
Copy-Item "$($crt[0].FullName)\*.dll" -Destination $To
# The window is drawn without Direct3D, and there are no picture files.
& "$env:Qt6_ROOT\bin\windeployqt.exe" --release --no-translations --no-compiler-runtime --no-opengl-sw --no-system-d3d-compiler `
    --no-system-dxc-compiler --no-svg --skip-plugin-types 'generic,networkinformation,imageformats,iconengines,styles' "$To\OfflineMapsC17.exe" | Out-Null
if ($LASTEXITCODE) { throw 'Qt could not be copied.' }
# Downloads are encrypted by Windows itself.
Get-ChildItem -LiteralPath "$To\tls" -File | Where-Object Name -ne 'qschannelbackend.dll' | Remove-Item
if (!(Test-Path -LiteralPath "$To\tls\qschannelbackend.dll")) { throw 'Encryption is missing.' }
