; SPDX-License-Identifier: AGPL-3.0-or-later
; Inno Setup 6 script: Windows 10/11 x64 installer.
;
; Wizard: language selection -> terms of use (must be accepted) -> install folder
;         -> components (application, VST3, CLI, OBS Studio filter) -> VST3 folder -> install.
; The application and the CLI include the bundled FFmpeg folder; the licence texts of the
; ADM renderer libraries and of the embedded fonts are copied to {app}\legal\third-party.
; Uninstaller: after removing the program it offers (unticked) to delete the settings and the
; generated files (measurement logs, reports in the default folder).
;
; Build the Release configuration first (cmake --build --preset windows-release), then:
;   iscc packaging\windows\installer.iss
; Optional: iscc /DBuildDir=<path to Release artefacts> /DAppVersion=x.y.z installer.iss

; ---- Product identity (keep in sync with cmake/ProjectInfo.cmake) -------------------------
#define AppName      "LOUDNA"
#define AppPublisher "LOUDNA Project"
#define AppExeName   "LOUDNA.exe"
#define AppId        "{{97CD2EC4-1D88-4BA0-9D68-C4E2D1AC5A0D}"
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef BuildDir
  #define BuildDir "..\..\build\windows"
#endif
#define Artefacts BuildDir + "\src\app\Loudna_artefacts\Release"
#define CliExe    BuildDir + "\src\cli\lm_analyze_artefacts\Release\loudna-analyze.exe"
#define ObsFilter BuildDir + "\src\obs\Release\loudna-obs.dll"
#ifndef DepsDir
  #define DepsDir "..\..\build\_deps"
#endif

[Setup]
AppId={#AppId}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
PrivilegesRequired=admin
ShowLanguageDialog=yes
UsePreviousLanguage=no
WizardStyle=modern
Compression=lzma2/max
SolidCompression=yes
OutputDir=..\..\build\installer
OutputBaseFilename=LOUDNA-{#AppVersion}-windows-x64-setup
UninstallDisplayIcon={app}\{#AppExeName}
SetupIconFile=..\..\resources\icons\loudna.ico
UninstallDisplayName={#AppName} {#AppVersion}

[Languages]
Name: "en";   MessagesFile: "compiler:Default.isl";                     LicenseFile: "..\..\legal\TERMS_OF_USE.en.md"
Name: "ptBR"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"; LicenseFile: "..\..\legal\TERMS_OF_USE.pt-BR.md"
Name: "es";   MessagesFile: "compiler:Languages\Spanish.isl";             LicenseFile: "..\..\legal\TERMS_OF_USE.es.md"

[CustomMessages]
en.CompApp=Standalone application
ptBR.CompApp=Aplicativo independente
es.CompApp=Aplicación independiente
en.CompVst3=VST3 plug-in
ptBR.CompVst3=Plug-in VST3
es.CompVst3=Plug-in VST3
en.CompCli=Command-line analyser
ptBR.CompCli=Analisador de linha de comando
es.CompCli=Analizador de línea de comandos
en.Vst3DirTitle=VST3 plug-in folder
ptBR.Vst3DirTitle=Pasta do plug-in VST3
es.Vst3DirTitle=Carpeta del plug-in VST3
en.Vst3DirSubtitle=Where should the VST3 plug-in be installed?
ptBR.Vst3DirSubtitle=Onde o plug-in VST3 deve ser instalado?
es.Vst3DirSubtitle=¿Dónde debe instalarse el plug-in VST3?
en.Vst3DirPrompt=The standard folder is recommended; most hosts scan it automatically.
ptBR.Vst3DirPrompt=A pasta padrão é recomendada; a maioria dos programas a verifica automaticamente.
es.Vst3DirPrompt=Se recomienda la carpeta estándar; la mayoría de los programas la examinan automáticamente.
en.CompObs=OBS Studio filter (sends a source's audio to the application)
ptBR.CompObs=Filtro do OBS Studio (envia o áudio de uma fonte para o aplicativo)
es.CompObs=Filtro de OBS Studio (envía el audio de una fuente a la aplicación)
en.TaskDesktop=Create a desktop shortcut
ptBR.TaskDesktop=Criar atalho na área de trabalho
es.TaskDesktop=Crear un acceso directo en el escritorio
; Uninstaller: optional removal of the user's data.
en.DataTitle=Remove your data too?
ptBR.DataTitle=Remover também os seus dados?
es.DataTitle=¿Quitar también sus datos?
en.DataIntro=The program was removed. These files stay on the computer unless you select them. Deleted files cannot be recovered.
ptBR.DataIntro=O programa foi removido. Estes arquivos continuam no computador, a menos que você os selecione. Arquivos apagados não podem ser recuperados.
es.DataIntro=El programa se ha quitado. Estos archivos permanecen en el equipo salvo que los seleccione. Los archivos borrados no se pueden recuperar.
en.DataSettings=Settings, saved standards and diagnostic log
ptBR.DataSettings=Configurações, normas salvas e log de diagnóstico
es.DataSettings=Ajustes, normas guardadas y registro de diagnóstico
en.DataFiles=Generated files: measurement logs (CSV) and reports saved in the default folder
ptBR.DataFiles=Arquivos gerados: logs de medição (CSV) e relatórios salvos na pasta padrão
es.DataFiles=Archivos generados: registros de medición (CSV) e informes guardados en la carpeta predeterminada
en.DataChosen=and the measurement logs (live-*.csv) in:
ptBR.DataChosen=e os logs de medição (live-*.csv) em:
es.DataChosen=y los registros de medición (live-*.csv) en:
en.DataRemove=Remove selected
ptBR.DataRemove=Remover selecionados
es.DataRemove=Quitar seleccionados
en.DataKeep=Keep everything
ptBR.DataKeep=Manter tudo
es.DataKeep=Conservar todo

[Types]
Name: "full";   Description: "{code:TypeFull}"
Name: "custom"; Description: "{code:TypeCustom}"; Flags: iscustom

[Components]
Name: "app";  Description: "{cm:CompApp}";  Types: full custom
Name: "vst3"; Description: "{cm:CompVst3}"; Types: full
Name: "cli";  Description: "{cm:CompCli}";  Types: full
#ifexist ObsFilter
Name: "obs";  Description: "{cm:CompObs}";  Types: full
#endif

[Tasks]
Name: "desktopicon"; Description: "{cm:TaskDesktop}"; Components: app; Flags: unchecked

[Files]
Source: "{#Artefacts}\Standalone\{#AppExeName}"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "{#Artefacts}\VST3\{#AppName}.vst3\*"; DestDir: "{code:GetVst3Dir}\{#AppName}.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#CliExe}"; DestDir: "{app}"; Components: cli; Flags: ignoreversion
#ifexist ObsFilter
; OBS Studio 28+ loads per-machine plug-ins from this folder.
Source: "{#ObsFilter}"; DestDir: "{commonappdata}\obs-studio\plugins\loudna-obs\bin\64bit"; Components: obs; Flags: ignoreversion
#endif
; FFmpeg (LGPL, separate programs) used by the application and the CLI to decode video and codecs.
Source: "{#Artefacts}\Standalone\ffmpeg\*"; DestDir: "{app}\ffmpeg"; Components: app cli; Flags: ignoreversion recursesubdirs
Source: "..\..\docs\USER_GUIDE.md"; DestDir: "{app}\docs"; DestName: "USER_GUIDE.txt"; Flags: ignoreversion
Source: "..\..\docs\GUIA_DO_USUARIO.md"; DestDir: "{app}\docs"; DestName: "GUIA_DO_USUARIO.txt"; Flags: ignoreversion
Source: "..\..\docs\GUIA_DEL_USUARIO.md"; DestDir: "{app}\docs"; DestName: "GUIA_DEL_USUARIO.txt"; Flags: ignoreversion
Source: "..\..\LICENSE"; DestDir: "{app}\legal"; DestName: "LICENSE.txt"; Flags: ignoreversion
Source: "..\..\THIRD_PARTY_NOTICES.md"; DestDir: "{app}\legal"; DestName: "THIRD_PARTY_NOTICES.txt"; Flags: ignoreversion
Source: "..\..\legal\TERMS_OF_USE.*.md"; DestDir: "{app}\legal"; Flags: ignoreversion
; Fonts embedded in the program (SIL Open Font License 1.1).
Source: "..\..\resources\fonts\Inter-OFL.txt"; DestDir: "{app}\legal\third-party"; Flags: ignoreversion
Source: "..\..\resources\fonts\FiraCode-OFL.txt"; DestDir: "{app}\legal\third-party"; Flags: ignoreversion
; Licence texts of the libraries compiled into the ADM renderer (fetched at configure time).
#ifexist DepsDir + "\lm_libear-src\LICENSE"
Source: "{#DepsDir}\lm_libbw64-src\LICENSE"; DestDir: "{app}\legal\third-party"; DestName: "libbw64-LICENSE.txt"; Flags: ignoreversion
Source: "{#DepsDir}\lm_libadm-src\LICENSE"; DestDir: "{app}\legal\third-party"; DestName: "libadm-LICENSE.txt"; Flags: ignoreversion
Source: "{#DepsDir}\lm_libear-src\LICENSE"; DestDir: "{app}\legal\third-party"; DestName: "libear-LICENSE.txt"; Flags: ignoreversion
Source: "{#DepsDir}\lm_libear-src\submodules\eigen\COPYING.MPL2"; DestDir: "{app}\legal\third-party"; DestName: "Eigen-COPYING.MPL2.txt"; Flags: ignoreversion
Source: "{#DepsDir}\lm_libear-src\submodules\xsimd\LICENSE"; DestDir: "{app}\legal\third-party"; DestName: "xsimd-LICENSE.txt"; Flags: ignoreversion
Source: "{#DepsDir}\lm_libear-src\submodules\kissfft\COPYING"; DestDir: "{app}\legal\third-party"; DestName: "kissfft-COPYING.txt"; Flags: ignoreversion
Source: "{#DepsDir}\lm_boost-src\LICENSE_1_0.txt"; DestDir: "{app}\legal\third-party"; DestName: "Boost-LICENSE_1_0.txt"; Flags: ignoreversion
#endif

[Registry]
; UI language chosen in this wizard; read by the application and plug-in on first start.
Root: HKCU; Subkey: "Software\{#AppName}"; ValueType: string; ValueName: "Language"; ValueData: "{code:GetLanguageCode}"; Flags: uninsdeletekey

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExeName}"; Components: app
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExeName}"; Description: "{cm:LaunchProgram,{#AppName}}"; Components: app; Flags: nowait postinstall skipifsilent

[Code]
var
  Vst3DirPage: TInputDirWizardPage;

function TypeFull(Param: String): String;
begin
  Result := SetupMessage(msgFullInstallation);
end;

function TypeCustom(Param: String): String;
begin
  Result := SetupMessage(msgCustomInstallation);
end;

procedure InitializeWizard;
begin
  Vst3DirPage := CreateInputDirPage(wpSelectComponents,
    CustomMessage('Vst3DirTitle'), CustomMessage('Vst3DirSubtitle'),
    CustomMessage('Vst3DirPrompt'), False, '');
  Vst3DirPage.Add('');
  Vst3DirPage.Values[0] := GetPreviousData('Vst3Dir', ExpandConstant('{commoncf64}\VST3'));
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := (PageID = Vst3DirPage.ID) and not WizardIsComponentSelected('vst3');
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
begin
  SetPreviousData(PreviousDataKey, 'Vst3Dir', Vst3DirPage.Values[0]);
end;

function GetVst3Dir(Param: String): String;
begin
  Result := Vst3DirPage.Values[0];
end;

function GetLanguageCode(Param: String): String;
begin
  if ActiveLanguage = 'ptBR' then
    Result := 'pt-BR'
  else if ActiveLanguage = 'es' then
    Result := 'es-ES'
  else
    Result := 'en';
end;

// ---- Uninstaller: optional removal of the user's data -----------------------------------
// Nothing is removed unless the user ticks it (and nothing in a silent uninstall).
//   Settings:        %APPDATA%\LOUDNA (preferences, saved standards, diagnostic log)
//   Generated files: Documents\LOUDNA (measurement logs, default report folder) and,
//                    when the user chose another log folder, only the live-*.csv files there.
var
  ChosenLogFolder: String;
  RemoveSettings, RemoveFiles: Boolean;

function SettingsDir(): String;
begin
  Result := ExpandConstant('{userappdata}\{#AppName}');
end;

function FilesDir(): String;
begin
  Result := ExpandConstant('{userdocs}\{#AppName}');
end;

function AskDataRemoval(): Boolean;
var
  Form: TSetupForm;
  Intro, SettingsPath, FilesPath: TNewStaticText;
  SettingsBox, FilesBox: TNewCheckBox;
  RemoveButton, KeepButton: TNewButton;
  Y, W: Integer;
  HaveSettings, HaveFiles: Boolean;
begin
  Result := False;
  HaveSettings := DirExists(SettingsDir());
  HaveFiles := DirExists(FilesDir()) or ((ChosenLogFolder <> '') and DirExists(ChosenLogFolder));
  if not HaveSettings and not HaveFiles then
    Exit;

  Form := CreateCustomForm(ScaleX(520), ScaleY(300), False, True);
  try
    Form.Caption := CustomMessage('DataTitle');
    W := Form.ClientWidth - ScaleX(32);

    Intro := TNewStaticText.Create(Form);
    Intro.Parent := Form;
    Intro.AutoSize := False;
    Intro.WordWrap := True;
    Intro.SetBounds(ScaleX(16), ScaleY(14), W, ScaleY(44));
    Intro.Caption := CustomMessage('DataIntro');
    Y := Intro.Top + Intro.Height + ScaleY(10);

    SettingsBox := TNewCheckBox.Create(Form);
    SettingsBox.Parent := Form;
    SettingsBox.SetBounds(ScaleX(16), Y, W, ScaleY(18));
    SettingsBox.Caption := CustomMessage('DataSettings');
    SettingsBox.Enabled := HaveSettings;
    SettingsPath := TNewStaticText.Create(Form);
    SettingsPath.Parent := Form;
    SettingsPath.SetBounds(ScaleX(34), Y + ScaleY(20), W - ScaleX(18), ScaleY(16));
    SettingsPath.Caption := SettingsDir();
    Y := Y + ScaleY(48);

    FilesBox := TNewCheckBox.Create(Form);
    FilesBox.Parent := Form;
    FilesBox.SetBounds(ScaleX(16), Y, W, ScaleY(18));
    FilesBox.Caption := CustomMessage('DataFiles');
    FilesBox.Enabled := HaveFiles;
    FilesPath := TNewStaticText.Create(Form);
    FilesPath.Parent := Form;
    FilesPath.AutoSize := False;
    FilesPath.WordWrap := True;
    FilesPath.SetBounds(ScaleX(34), Y + ScaleY(20), W - ScaleX(18), ScaleY(48));
    FilesPath.Caption := FilesDir();
    if ChosenLogFolder <> '' then
      FilesPath.Caption := FilesPath.Caption + #13#10 + CustomMessage('DataChosen') + ' ' + ChosenLogFolder;

    KeepButton := TNewButton.Create(Form);
    KeepButton.Parent := Form;
    KeepButton.SetBounds(Form.ClientWidth - ScaleX(16 + 130), Form.ClientHeight - ScaleY(16 + 25), ScaleX(130), ScaleY(25));
    KeepButton.Caption := CustomMessage('DataKeep');
    KeepButton.ModalResult := mrCancel;
    KeepButton.Cancel := True;
    KeepButton.Default := True;

    RemoveButton := TNewButton.Create(Form);
    RemoveButton.Parent := Form;
    RemoveButton.SetBounds(KeepButton.Left - ScaleX(10 + 150), KeepButton.Top, ScaleX(150), ScaleY(25));
    RemoveButton.Caption := CustomMessage('DataRemove');
    RemoveButton.ModalResult := mrOk;

    Form.ActiveControl := KeepButton;
    if Form.ShowModal() = mrOk then
    begin
      RemoveSettings := SettingsBox.Checked;
      RemoveFiles := FilesBox.Checked;
      Result := RemoveSettings or RemoveFiles;
    end;
  finally
    Form.Free();
  end;
end;

procedure DeleteLiveLogs(Folder: String);
var
  Rec: TFindRec;
begin
  if (Folder = '') or not DirExists(Folder) then
    Exit;
  if FindFirst(AddBackslash(Folder) + 'live-*.csv', Rec) then
  begin
    try
      repeat
        if Rec.Attributes and FILE_ATTRIBUTE_DIRECTORY = 0 then
          DeleteFile(AddBackslash(Folder) + Rec.Name);
      until not FindNext(Rec);
    finally
      FindClose(Rec);
    end;
  end;
  RemoveDir(Folder); // only when it is empty now
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
  begin
    // Read before the registry key is removed.
    if not RegQueryStringValue(HKCU, 'Software\{#AppName}', 'LogFolder', ChosenLogFolder) then
      ChosenLogFolder := '';
  end
  else if (CurUninstallStep = usPostUninstall) and not UninstallSilent() then
  begin
    if AskDataRemoval() then
    begin
      if RemoveSettings then
        DelTree(SettingsDir(), True, True, True);
      if RemoveFiles then
      begin
        DeleteLiveLogs(ChosenLogFolder);
        DelTree(FilesDir(), True, True, True);
      end;
    end;
  end;
end;
