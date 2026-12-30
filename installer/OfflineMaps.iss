; Installs Offline Maps C17 for the current user. Made by build.ps1, which supplies Version and Payload.
; With /DTest it has a name and identity of its own and keeps its shortcut in its own folder,
; so that a trial never touches the real one or the Start menu.
#ifdef Test
  #define Name "Offline Maps C17 Test"
  #define Id "21B1F963-513F-4927-9A4E-1F8923F7D0B0"
  #define Model "Oberon.OfflineMaps.C17.Test"
  #define Start "{app}\start"
  #define Lists "{app}\..\profile\Offline Maps C17\places"
#else
  #define Name "Offline Maps C17"
  #define Id "16CE8E68-0031-4456-83AA-A418E10F16FE"
  #define Model "Oberon.OfflineMaps.C17"
  #define Start "{userprograms}"
  #define Lists "{localappdata}\Offline Maps C17\places"
#endif

[Setup]
; The AppId never changes, so that a new version updates the one that is there.
AppId={{{#Id}}
AppName={#Name}
AppVersion={#Version}
AppVerName={#Name} {#Version}
AppPublisher=Oberon
VersionInfoVersion={#Version}
UninstallDisplayName={#Name}
UninstallDisplayIcon={app}\OfflineMapsC17.exe
DefaultDirName={localappdata}\Programs\{#Name}
DisableProgramGroupPage=yes
DisableDirPage=auto
DisableReadyPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.18362
OutputBaseFilename={#StringChange(Name, " ", "")}Setup
SetupIconFile=..\app\AppIcon.ico
WizardStyle=modern dark windows11
; The program holds this while it is open. Setup and removal ask to close it first.
AppMutex={#Model}
CloseApplications=no
SolidCompression=yes
Compression=lzma2/max

; What an earlier version had and this one has not
[InstallDelete]
Type: filesandordirs; Name: "{app}\licences"

[Files]
Source: "{#Payload}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{#Start}\{#Name}"; Filename: "{app}\OfflineMapsC17.exe"; WorkingDir: "{app}"; AppUserModelID: "{#Model}"; Comment: "Maps of the world without internet"

[Run]
Filename: "{app}\OfflineMapsC17.exe"; Description: "Open {#Name}"; Flags: postinstall nowait skipifsilent

; Settings and saved places stay in %LOCALAPPDATA%\Offline Maps C17 when the program is removed.
; Only the lists of towns go, which it makes again when it needs them.
[UninstallDelete]
Type: files; Name: "{#Lists}\*.towns"
Type: files; Name: "{#Lists}\*.towns.part"
Type: dirifempty; Name: "{#Lists}"
