# Installs, starts, updates and removes a trial version in a scratch folder. Nothing appears on the screen or in the Start menu.
$ErrorActionPreference = 'Stop'
$base = (Resolve-Path "$PSScriptRoot\..").Path
if (!$env:Qt6_ROOT) { . "$base\..\local.ps1" }
$offscreen = "$env:Qt6_ROOT\plugins\platforms"
$work = "$base\build\trial-$([guid]::NewGuid())"
New-Item -ItemType Directory -Path "$work\profile\Offline Maps C17" -Force | Out-Null
$app = "$work\app"
$key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{21B1F963-513F-4927-9A4E-1F8923F7D0B0}_is1'
$script:bad = 0
function Assert($what, [bool]$ok) { if ($ok) { "ok    $what" } else { $script:bad++; "FAIL  $what" } }
function Invoke-Quietly($program, $arguments) { (Start-Process $program $arguments -PassThru -Wait -WindowStyle Hidden).ExitCode }
$setup = & "$PSScriptRoot\build.ps1" -Trial -Out $work
$quiet = "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /DIR=`"$app`""
try {
    # Open: nothing is changed.
    $mutex = [Threading.Mutex]::new($false, 'Oberon.OfflineMaps.C17.Test')
    $code = Invoke-Quietly $setup $quiet
    Assert 'refuses while the program is open' ($code -ne 0 -and !(Test-Path "$app\OfflineMapsC17.exe"))
    $mutex.Dispose()

    Assert 'installs' ((Invoke-Quietly $setup $quiet) -eq 0 -and (Test-Path "$app\OfflineMapsC17.exe"))
    Assert 'the map of the world is there' ((Get-FileHash "$app\world-overview.mbtiles").Hash -eq (Get-FileHash "$base\content\world-overview.mbtiles").Hash)
    foreach ($f in 'LICENSE.txt', 'NOTICE.md', 'LGPL-3.0-only.txt', 'GPL-3.0-only.txt', 'Qt-third-party.txt') {
        Assert "licences\$f" (Test-Path "$app\licences\$f")
    }
    $entry = Get-ItemProperty $key
    $version = (Get-Item "$app\OfflineMapsC17.exe").VersionInfo.ProductVersion
    Assert 'is listed among the installed apps' ($entry.DisplayName -eq 'Offline Maps C17 Test' -and $entry.DisplayVersion -eq $version)
    $link = (New-Object -ComObject WScript.Shell).CreateShortcut("$app\start\Offline Maps C17 Test.lnk")
    Assert 'the shortcut opens it' ($link.TargetPath -eq "$app\OfflineMapsC17.exe" -and $link.WorkingDirectory -eq $app)
    $folder = (New-Object -ComObject Shell.Application).Namespace("$app\start")
    Assert 'the shortcut has its identity' ($folder.ParseName('Offline Maps C17 Test.lnk').ExtendedProperty('System.AppUserModel.ID') -eq 'Oberon.OfflineMaps.C17.Test')

    # Without developer tools, as on another computer. Only the off-screen part of Qt comes from outside.
    $before = $env:Path, $env:LOCALAPPDATA
    try {
        $env:Path = "$env:SystemRoot\System32;$env:SystemRoot"
        $env:QT_QPA_PLATFORM_PLUGIN_PATH = $offscreen
        $env:QT_QPA_PLATFORM = 'offscreen:configfile=screen.json'
        $env:QT_QPA_FONTDIR = "$base\build\windows-msvc-release\fonts"
        $env:LOCALAPPDATA = "$work\profile"
        New-Item -ItemType Directory "$work\pictures" | Out-Null
        $p = Start-Process "$app\OfflineMapsC17.exe" "--smoke-test maps `"$work\pictures`"" -WorkingDirectory "$base\tests" -PassThru -Wait
        Assert 'works, off screen, with nothing else on the path' ($p.ExitCode -eq 0)
        Assert 'a check leaves the settings alone' (!(Get-ChildItem "$work\profile\Offline Maps C17"))
        $places = "$work\profile\Offline Maps C17\places"
        $found = & "$app\offline-maps-cli.exe" "$app\world-overview.mbtiles" "$base\tests\maps" find $places boulder -105.28 40.013 12 2>$null
        Assert 'the command line works' ("$found" -match 'Colorado' -and @(Get-ChildItem "$places\*.towns").Count -eq 3)
    } finally { $env:Path, $env:LOCALAPPDATA = $before; Remove-Item Env:QT_QPA_PLATFORM_PLUGIN_PATH, Env:QT_QPA_PLATFORM, Env:QT_QPA_FONTDIR }
    Assert 'has the part of Qt for a real window' (Test-Path "$app\platforms\qwindows.dll")
    Assert 'has what downloads need' ((Test-Path "$app\Qt6Network.dll") -and (Test-Path "$app\tls\qschannelbackend.dll"))
    if (Test-Path "$base\build\installed") { Remove-Item "$base\build\installed" -Recurse }
    Copy-Item "$work\pictures" "$base\build\installed" -Recurse

    # An update repairs what is damaged and clears out what is old.
    Set-Content "$work\profile\Offline Maps C17\settings.ini" '[General]' 
    Set-Content "$work\profile\Offline Maps C17\saved-places.json" '{}'
    Remove-Item "$app\Qt6Core.dll"
    Set-Content "$app\licences\old.txt" 'x'
    Assert 'updates' ((Invoke-Quietly $setup $quiet) -eq 0 -and (Test-Path "$app\Qt6Core.dll") -and !(Test-Path "$app\licences\old.txt"))

    $mutex = [Threading.Mutex]::new($false, 'Oberon.OfflineMaps.C17.Test')
    Invoke-Quietly "$app\unins000.exe" '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' | Out-Null
    Assert 'is not removed while it is open' (Test-Path "$app\OfflineMapsC17.exe")
    $mutex.Dispose()
    Invoke-Quietly "$app\unins000.exe" '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' | Out-Null
    for ($i = 0; $i -lt 50 -and (Test-Path $app); $i++) { Start-Sleep -Milliseconds 200 }
    Assert 'is removed completely' (!(Test-Path $app) -and !(Test-Path $key))
    Assert 'settings and saved places stay' ((Test-Path "$work\profile\Offline Maps C17\settings.ini") -and (Test-Path "$work\profile\Offline Maps C17\saved-places.json"))
    Assert 'the lists of towns are gone' (!(Test-Path "$work\profile\Offline Maps C17\places"))
} finally {
    if (Test-Path "$app\unins000.exe") { Invoke-Quietly "$app\unins000.exe" '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' | Out-Null; Start-Sleep 2 }
    Remove-Item -LiteralPath $work -Recurse -ErrorAction SilentlyContinue
}
if ($script:bad) { throw "$($script:bad) failed." }
'All as expected.'
