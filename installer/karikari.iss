; karikari Inno Setup Script
; v1.9.5

#define MyAppName "karikari"
#define MyAppVersion "1.9.5"
#define MyAppPublisher "megamega39"
#define MyAppURL "https://github.com/megamega39/karikari"
#define MyAppExeName "karikari.exe"

[Setup]
AppId={{B8E3F2A1-4C7D-4A9E-B6F0-1234567890AB}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
OutputDir=..\dist
OutputBaseFilename=karikari-{#MyAppVersion}-setup
Compression=lzma2/ultra64
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
UninstallDisplayIcon={app}\{#MyAppExeName}
PrivilegesRequired=lowest

[Languages]
; The names are kept across versions (the previous choice is stored by name)
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "chinesesimplified"; MessagesFile: "Languages\ChineseSimplified.isl"
Name: "chinesetraditional"; MessagesFile: "Languages\ChineseTraditional.isl"
Name: "korean"; MessagesFile: "compiler:Languages\Korean.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "vietnamese"; MessagesFile: "Languages\Vietnamese.isl"
Name: "thai"; MessagesFile: "compiler:Languages\Thai.isl"

; Passed to the app as its initial language
[CustomMessages]
japanese.AppLang=ja
english.AppLang=en
chinesesimplified.AppLang=zh-CN
chinesetraditional.AppLang=zh-TW
korean.AppLang=ko
spanish.AppLang=es
brazilianportuguese.AppLang=pt-BR
french.AppLang=fr
german.AppLang=de
russian.AppLang=ru
vietnamese.AppLang=vi
thai.AppLang=th

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "..\build\Release\karikari.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\third_party\libmpv-2.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\third_party\7z.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\third_party\karikari_ai.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\ai\LICENSE.txt"; DestDir: "{app}"; DestName: "LICENSE-AI.txt"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[UninstallDelete]
Type: files; Name: "{app}\install_language.txt"

[Code]
procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
    SaveStringToFile(ExpandConstant('{app}\install_language.txt'), ExpandConstant('{cm:AppLang}'), False);
end;

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
