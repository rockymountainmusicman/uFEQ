; Inno Setup script, built by the CI workflow (see .github/workflows/build.yml)
[Setup]
AppId={{3F9C51A7-D86E-4B20-A5C3-7E14F0B28D6E}
AppName=uFEQ
AppVersion=0.1.0
AppPublisher=uFx
DefaultDirName={autopf}\uFEQ
DisableProgramGroupPage=yes
SourceDir=..
OutputDir=installer\Output
OutputBaseFilename=uFEQ-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone application"; Types: full

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut for the standalone app"; Components: standalone

[Files]
Source: "dist\VST3\uFEQ.vst3\*"; DestDir: "{commoncf64}\VST3\uFEQ.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion; Components: vst3
Source: "dist\Standalone\uFEQ.exe"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist; Components: standalone

[Icons]
Name: "{autoprograms}\uFEQ"; Filename: "{app}\uFEQ.exe"; Components: standalone
Name: "{autodesktop}\uFEQ"; Filename: "{app}\uFEQ.exe"; Components: standalone; Tasks: desktopicon
