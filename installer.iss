[Setup]
AppName=ENGO Melody Generator
AppVersion=1.0.0
AppPublisher=ENGO
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
UninstallFilesDir={commonpf64}\ENGO
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=installer
OutputBaseFilename=ENGO-Melody-Generator-Setup

[Files]
Source: "build\EngoMelody_artefacts\Release\VST3\ENGO Melody Generator.vst3\*"; DestDir: "{commoncf64}\VST3\ENGO Melody Generator.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
