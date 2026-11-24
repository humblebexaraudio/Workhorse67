; Inno Setup 6 script. Run after a Release build:  iscc installer\windows\Workhorse67.iss
#define AppName "Workhorse 67"
#define AppVersion "1.0.0"
#define Company "Humble Bexar Audio"
#define Art "..\..\build\Workhorse_artefacts\Release"

[Setup]
AppId={{48E0B121-957E-4798-BC20-2DA7FAA15C54}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#Company}
DefaultDirName={commonpf64}\{#Company}\{#AppName}
DefaultGroupName={#Company}\{#AppName}
DisableDirPage=yes
OutputDir=..\..\dist
OutputBaseFilename=Workhorse67-{#AppVersion}-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
InfoBeforeFile=before.txt
InfoAfterFile=after.txt
UninstallDisplayName={#AppName} ({#Company})

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plug-in (Ableton Live, Cubase, Reaper, Studio One, FL Studio, Bitwig...)"; Types: full custom; Flags: fixed
Name: "app";  Description: "Standalone app"; Types: full
Name: "guide"; Description: "User guide (PDF)"; Types: full

[Files]
Source: "{#Art}\VST3\Workhorse 67.vst3\*"; DestDir: "{commoncf64}\VST3\Workhorse 67.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "{#Art}\Standalone\Workhorse 67.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "..\..\docs\Workhorse 67 User Guide.pdf"; DestDir: "{app}"; Components: guide; Flags: ignoreversion

[Icons]
Name: "{group}\Workhorse 67"; Filename: "{app}\Workhorse 67.exe"; Components: app
Name: "{group}\Workhorse 67 User Guide"; Filename: "{app}\Workhorse 67 User Guide.pdf"; Components: guide
Name: "{group}\Uninstall Workhorse 67"; Filename: "{uninstallexe}"
