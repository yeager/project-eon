; The CI job fills dist/ with executable, SDL runtime and Project Eon's own
; cards. Original Millennium/Deuteros archives are intentionally excluded.
#ifndef MyAppVersion
  #define MyAppVersion "0.1.11"
#endif
#define StagingDir "..\..\dist"

[Setup]
AppId={{0B67A8E0-3C32-4694-9866-AD5A7C9A7562}
AppName=Project Eon
AppVersion={#MyAppVersion}
AppPublisher=Project Eon contributors
AppPublisherURL=https://github.com/yeager/project-eon
DefaultDirName={autopf}\Project Eon
DefaultGroupName=Project Eon
OutputDir=..\..\installer
OutputBaseFilename=Project-Eon-{#MyAppVersion}-windows-x64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2
SolidCompression=yes
SetupIconFile={#StagingDir}\assets\branding\project-eon-v2.ico
UninstallDisplayIcon={app}\project-eon.exe

[Files]
Source: "{#StagingDir}\project-eon.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StagingDir}\SDL3.dll"; DestDir: "{app}"; Flags: ignoreversion
; These are load-time dependencies of the supplied executable.  Do not make
; them optional: a missing runtime must fail the package build rather than
; produce an installer that succeeds but cannot start Project Eon.
Source: "{#StagingDir}\SDL3_image.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StagingDir}\SDL3_ttf.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StagingDir}\libpng*.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StagingDir}\zlib*.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StagingDir}\assets\*"; DestDir: "{app}\assets"; Flags: recursesubdirs ignoreversion
Source: "{#StagingDir}\po\*"; DestDir: "{app}\po"; Flags: recursesubdirs ignoreversion
Source: "{#StagingDir}\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#StagingDir}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Project Eon"; Filename: "{app}\project-eon.exe"
Name: "{autodesktop}\Project Eon"; Filename: "{app}\project-eon.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"

[Run]
Filename: "{app}\project-eon.exe"; Description: "Launch Project Eon"; Flags: nowait postinstall skipifsilent
