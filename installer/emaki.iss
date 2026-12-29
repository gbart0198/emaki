; Inno Setup script: builds release\emaki-setup-<version>.exe. release.sh runs it and passes the defines.
; For one person, without admin rights, into %LOCALAPPDATA%\Programs\Emaki. The app updates itself by running a newer one.

#ifndef AppVersion
  #error Pass /DAppVersion=x.y.z (release.sh does)
#endif
#ifndef From
  #error Pass /DFrom=folder with the files (release.sh does)
#endif

[Setup]
; Never change AppId: updates and the uninstall entry go by it.
AppId={{B0C7A3D2-5E41-4F0B-9A6D-3E8F1C2A7D54}
AppName=Emaki
AppVersion={#AppVersion}
AppVerName=Emaki {#AppVersion}
AppPublisher=Garrett Bartley
AppPublisherURL=https://github.com/gbart0198/emaki
AppSupportURL=https://github.com/gbart0198/emaki/issues
AppComments=Notes and storyboards
VersionInfoVersion={#AppVersion}
VersionInfoProductName=Emaki
PrivilegesRequired=lowest
DefaultDirName={autopf}\Emaki
DisableDirPage=auto
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
WizardStyle=modern
SetupIconFile=emaki.ico
UninstallDisplayIcon={app}\Emaki.exe
UninstallDisplayName=Emaki
OutputDir=..\release
OutputBaseFilename=emaki-setup-{#AppVersion}
Compression=lzma2/max
SolidCompression=yes
; [Code] closes Emaki the way its window does, so that everything is saved.
CloseApplications=no
ChangesEnvironment=yes
; One setup at a time.
SetupMutex=Local\emaki-setup

[Tasks]
Name: command; Description: "Let agents in a terminal use the emaki command (adds it to your PATH)"
Name: desktop; Description: "Put Emaki on the desktop"; Flags: unchecked

[Files]
Source: "{#From}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Emaki"; Filename: "{app}\Emaki.exe"; WorkingDir: "{app}"; Comment: "Notes and storyboards"
Name: "{autodesktop}\Emaki"; Filename: "{app}\Emaki.exe"; WorkingDir: "{app}"; Tasks: desktop

[Run]
Filename: "{app}\Emaki.exe"; WorkingDir: "{app}"; Description: "Open Emaki"; Flags: postinstall nowait skipifsilent
; An update begun in Emaki runs without questions, and opens it again with the same note.
Filename: "{app}\Emaki.exe"; Parameters: "{code:Note}"; WorkingDir: "{app}"; Flags: nowait; Check: IsUpdate

[Code]
function IsUpdate(): Boolean;
var I: Integer;
begin
  Result := False;
  for I := 1 to ParamCount do
    if CompareText(ParamStr(I), '/UPDATE') = 0 then Result := True;
end;

function Note(Param: String): String;
begin
  Result := ExpandConstant('{param:NOTE|}');
  if Result <> '' then Result := '"' + Result + '"';
end;

{ Whether a program cannot be written to, because it runs. }
function InUse(Name: String): Boolean;
var F: TFileStream;
begin
  Result := False;
  if FileExists(Name) then
    try
      F := TFileStream.Create(Name, fmOpenReadWrite or fmShareExclusive);
      F.Free;
    except
      Result := True;
    end;
end;

{ How many programs of this folder are running: Emaki and its command. Ask closes their windows as the person would. }
function StillOpen(Ask: Boolean): Integer;
var
  Locator, Wmi, Found, One: Variant;
  I, Rc: Integer;
  Path: String;
begin
  Result := 0;
  try
    Locator := CreateOleObject('WbemScripting.SWbemLocator');
    Wmi := Locator.ConnectServer('.', 'root\CIMV2');
    Found := Wmi.ExecQuery('SELECT ProcessId, ExecutablePath FROM Win32_Process WHERE Name = "emaki.exe"');
    for I := 0 to Found.Count - 1 do
    begin
      One := Found.ItemIndex(I);
      if not VarIsNull(One.ExecutablePath) then
      begin
        Path := One.ExecutablePath;
        if Pos(Lowercase(AddBackslash(ExpandConstant('{app}'))), Lowercase(Path)) = 1 then
        begin
          Result := Result + 1;
          if Ask then
            Exec(ExpandConstant('{sys}\taskkill.exe'), '/PID ' + IntToStr(One.ProcessId), '', SW_HIDE, ewWaitUntilTerminated, Rc);
        end;
      end;
    end;
  except
    Log('Could not list running programs: ' + GetExceptionMessage);
  end;
  { Whatever the list says or does not say, the files have the last word. }
  if (Result = 0) and (InUse(ExpandConstant('{app}\Emaki.exe')) or InUse(ExpandConstant('{app}\bin\emaki.exe'))) then Result := 1;
end;

{ Waits until Emaki has saved and closed. It is never killed. }
function Closed(): Boolean;
var I: Integer;
begin
  Result := StillOpen(True) = 0;
  I := 0;
  while not Result and (I < 40) do
  begin
    Sleep(500);
    Result := StillOpen(I mod 10 = 9) = 0;
    I := I + 1;
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not Closed() then Result := 'Emaki is still open. Close it and try again; nothing was changed.';
end;

{ The person's PATH with Dir added, or every copy of it taken out. }
function EditedPath(Path, Dir: String; Add: Boolean): String;
var
  Rest, Entry: String;
  P: Integer;
begin
  Result := '';
  Rest := Path;
  while Rest <> '' do
  begin
    P := Pos(';', Rest);
    if P = 0 then begin Entry := Rest; Rest := ''; end
    else begin Entry := Copy(Rest, 1, P - 1); Delete(Rest, 1, P); end;
    if (Entry <> '') and (CompareText(RemoveBackslashUnlessRoot(Entry), Dir) <> 0) then
    begin
      if Result <> '' then Result := Result + ';';
      Result := Result + Entry;
    end;
  end;
  if Add then
  begin
    if Result <> '' then Result := Result + ';';
    Result := Result + Dir;
  end;
end;

procedure SetUserPath(Add: Boolean);
var Path, Now: String;
begin
  { A PATH that is there but cannot be read is left alone. }
  if not RegQueryStringValue(HKCU, 'Environment', 'Path', Path) then
  begin
    if RegValueExists(HKCU, 'Environment', 'Path') then Exit;
    Path := '';
  end;
  Now := EditedPath(Path, ExpandConstant('{app}\bin'), Add);
  if Now <> Path then RegWriteExpandStringValue(HKCU, 'Environment', 'Path', Now);
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then SetUserPath(WizardIsTaskSelected('command'));
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var Dir: String;
begin
  if CurUninstallStep = usUninstall then
  begin
    if not Closed() then
    begin
      SuppressibleMsgBox('Emaki is still open. Close it and try again.', mbError, MB_OK, IDOK);
      Abort();
    end;
    SetUserPath(False);
  end;
  if (CurUninstallStep = usPostUninstall) and not UninstallSilent() then
  begin
    Dir := ExpandConstant('{userappdata}\emaki');
    if DirExists(Dir) then
      if MsgBox('Also delete your Emaki settings and keybinds?' + #13#10 + 'Your notes stay either way.', mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then
      begin
        { Only what Emaki made itself. Rescued notes and anything else stay, and then the folder does too. }
        DeleteFile(Dir + '\settings.json'); DeleteFile(Dir + '\keys.vim'); DeleteFile(Dir + '\update.json');
        RemoveDir(Dir);
      end;
  end;
end;
