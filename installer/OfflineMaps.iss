; Installs Offline Maps for the current user. Made by build.ps1, which supplies Version and Payload.
; With /DTest it has a name and identity of its own and keeps its shortcut in its own folder,
; so that a trial never touches the real one or the Start menu.
#ifdef Test
  #define Name "Offline Maps Test"
  #define Id "21B1F963-513F-4927-9A4E-1F8923F7D0B0"
  #define Model "Oberon.OfflineMaps.Test"
  #define Former "Oberon.OfflineMaps.C17.Test"
  #define Start "{app}\start"
  #define Lists "{app}\..\profile\Offline Maps\places"
#else
  #define Name "Offline Maps"
  #define Id "16CE8E68-0031-4456-83AA-A418E10F16FE"
  #define Model "Oberon.OfflineMaps"
  #define Former "Oberon.OfflineMaps.C17"
  #define Start "{userprograms}"
  #define Lists "{localappdata}\Offline Maps\places"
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
UninstallDisplayIcon={app}\OfflineMaps.exe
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
AppMutex={#Model},{#Former}
CloseApplications=no
SolidCompression=yes
Compression=lzma2/max

; What an earlier version had and this one has not
[InstallDelete]
Type: filesandordirs; Name: "{app}\licences"

[Files]
Source: "{#Payload}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{#Start}\{#Name}"; Filename: "{app}\OfflineMaps.exe"; WorkingDir: "{app}"; AppUserModelID: "{#Model}"; Comment: "Maps of the world without internet"

[Run]
Filename: "{app}\OfflineMaps.exe"; Description: "Open {#Name}"; Flags: postinstall nowait skipifsilent

; Settings and saved places stay in %LOCALAPPDATA%\Offline Maps when the program is removed.
; Only the lists of towns go, which it makes again when it needs them.
[UninstallDelete]
Type: files; Name: "{#Lists}\*.towns"
Type: files; Name: "{#Lists}\*.towns.part"
Type: dirifempty; Name: "{#Lists}"

[Code]
const
  Listed = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\';
  Own = '{{#Id}}_is1';
#ifndef Test
  Original = '{F91032A7-031E-4B0C-926B-ABE6EA3E12CB}_is1';
#endif
function Removed(Which: String): Boolean;
var
  Program_: String;
  Code, I: Integer;
begin
  Result := True;
  if not RegQueryStringValue(HKCU, Listed + Which, 'UninstallString', Program_) then exit;
  Program_ := RemoveQuotes(Program_);
  if not FileExists(Program_) then exit;
  Exec(Program_, '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '', SW_HIDE, ewWaitUntilTerminated, Code);
  { It ends a moment before its own file is gone. }
  for I := 1 to 100 do
    if FileExists(Program_) then Sleep(100);
  Result := not RegKeyExists(HKCU, Listed + Which);
end;

#ifndef Test
{ Two programs of the same name would share a folder and a place in the Start menu. }
function InitializeSetup: Boolean;
begin
  Result := not RegKeyExists(HKCU, Listed + Original) or
    (SuppressibleMsgBox('This replaces the Offline Maps that is installed now, which will be removed.' + #13#10#13#10 +
      'Your maps, saved places and settings stay and are used by the new one. It cannot yet remove maps, import or export them, or save a picture of the map.',
      mbConfirmation, MB_OKCANCEL, IDCANCEL) = IDOK);
end;
#endif

{ Up to 0.7.1 the program was called "Offline Maps C17", and so was its folder. }
procedure InitializeWizard;
var
  Folder: String;
begin
  Folder := ExtractFileName(RemoveBackslash(WizardForm.DirEdit.Text));
  if StringChangeEx(Folder, 'Offline Maps C17', 'Offline Maps', True) > 0 then
    WizardForm.DirEdit.Text := AddBackslash(ExtractFileDir(RemoveBackslash(WizardForm.DirEdit.Text))) + Folder;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Called: String;
begin
  Result := '';
#ifndef Test
  if RegKeyExists(HKCU, Listed + Original) and not Removed(Original) then
  begin
    Result := 'The earlier Offline Maps could not be removed. Please close it, then try again.';
    exit;
  end;
#endif
  if RegQueryStringValue(HKCU, Listed + Own, 'DisplayName', Called) and (Pos(' C17', Called) > 0) and not Removed(Own) then
    Result := 'The earlier version could not be removed. Please remove it under Installed apps in Windows Settings, then try again.';
end;
