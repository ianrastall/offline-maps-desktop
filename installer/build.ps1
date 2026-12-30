# Makes OfflineMapsC17Setup.exe from a Release build that passed its tests.
# -Trial uses the build that is there and makes an installer with a name and identity of its own, for installer\test.ps1.
[CmdletBinding()]
param([switch]$Trial, [string]$Out)
$ErrorActionPreference = 'Stop'
$base = (Resolve-Path "$PSScriptRoot\..").Path
if (!$Out) { $Out = $base }
if (!$Trial) {
    if (Test-Path -LiteralPath "$base\..\local.ps1") { . "$base\..\local.ps1" }        # where Visual Studio and Qt are
    Push-Location $base
    try {
        foreach ($step in { cmake --preset windows-msvc-release }, { cmake --build --preset windows-msvc-release }, { ctest --preset windows-msvc-release }) {
            & $step
            if ($LASTEXITCODE) { throw 'The build or its tests failed.' }
        }
    } finally { Pop-Location }
}
$version = (Get-Item -LiteralPath "$base\build\windows-msvc-release\bin\OfflineMapsC17.exe").VersionInfo.ProductVersion
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'No version.' }
$stage = "$base\build\payload-$([guid]::NewGuid())"
try {
    & "$PSScriptRoot\stage.ps1" -To $stage
    $iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe") |
        Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if (!$iscc) { throw 'Inno Setup 6 is needed.' }
    $defines = @("/DVersion=$version", "/DPayload=$stage")
    if ($Trial) { $defines += '/DTest' }
    & $iscc /Q "/O$Out" @defines "$PSScriptRoot\OfflineMaps.iss"
    if ($LASTEXITCODE) { throw 'The installer could not be made.' }
} finally {
    if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse }
}
if ($Trial) { "$Out\OfflineMapsC17TestSetup.exe" } else { "$Out\OfflineMapsC17Setup.exe" }
