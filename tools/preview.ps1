# Puts the built program with everything it needs into build\preview, to be started by a double-click.
$ErrorActionPreference = 'Stop'
$to = Join-Path (Split-Path $PSScriptRoot) 'build\preview'
if (Test-Path -LiteralPath $to) { Remove-Item -LiteralPath $to -Recurse }
& "$PSScriptRoot\..\installer\stage.ps1" -To $to
