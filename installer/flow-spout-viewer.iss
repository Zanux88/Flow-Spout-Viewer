; © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
; Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
; È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
; Rilasciato sotto Licenza Commerciale Proprietaria.

; Flow Spout Viewer installer (Inno Setup 6.6 or later), with the look of Flow's.
;
; Built from the files tools\windows\package.ps1 puts in dist\Flow Spout Viewer:
;   iscc /DAppVersion=0.1.0 /DSourceDir=..\dist\Flow Spout Viewer /DOutputDir=..\dist
;        /DRedistFile=vc_redist.x64.exe installer\flow-spout-viewer.iss
;
; Spout is compiled into the program: nothing else to install. No network,
; no firewall rules: Spout works on the graphics card of this computer.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\dist\Flow Spout Viewer"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{3B8E5C21-7A4D-4F6B-9C2E-5D1A8F0B6E47}
AppName=Flow Spout Viewer
AppVersion={#AppVersion}
AppVerName=Flow Spout Viewer {#AppVersion}
AppPublisher=Luca Zanutto x FLOW
AppPublisherURL=https://www.flowlive.it
AppSupportURL=https://www.flowlive.it
AppCopyright=Copyright (C) 2026 Luca Zanutto x FLOW
VersionInfoCompany=Luca Zanutto x FLOW
VersionInfoProductName=Flow Spout Viewer
VersionInfoVersion={#AppVersion}
DefaultDirName={autopf}\Flow Spout Viewer
DefaultGroupName=Flow
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir={#OutputDir}
OutputBaseFilename=FlowSpoutViewer-Setup-{#AppVersion}
SetupIconFile=..\resources\flow-spout-viewer.ico
UninstallDisplayIcon={app}\flow-spout-viewer.exe
UninstallDisplayName=Flow Spout Viewer
; Flow's dark look: background #0D1117.
WizardStyle=modern dark
WizardBackColor=$17110D
WizardImageFile=graphics\wizard-164x314.bmp,graphics\wizard-205x392.bmp,graphics\wizard-246x471.bmp,graphics\wizard-287x549.bmp,graphics\wizard-328x628.bmp,graphics\wizard-410x785.bmp
WizardSmallImageFile=graphics\small-55.bmp,graphics\small-69.bmp,graphics\small-83.bmp,graphics\small-97.bmp,graphics\small-110.bmp,graphics\small-138.bmp
Compression=lzma2/max
SolidCompression=yes
CloseApplications=yes
RestartApplications=no

[Messages]
WelcomeLabel1=Welcome to Flow Spout Viewer [ver]
WelcomeLabel2=Flow Spout Viewer shows the Spout senders of this computer and makes virtual screens: Flow lists them among its outputs and sends its picture there, to look at in a window or full screen on a monitor.%n%nSpout is built in: nothing else to install.
FinishedHeadingLabel=Flow Spout Viewer is ready
FinishedLabelNoIcons=Flow Spout Viewer is installed on this computer.
FinishedLabel=Flow Spout Viewer is installed on this computer. Open it from the Start menu.

[Tasks]
Name: "desktopicon"; Description: "Desktop shortcut"; Flags: unchecked
Name: "autostart"; Description: "Start Flow Spout Viewer with Windows (the virtual screens shown full screen come back)"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
#ifdef RedistFile
Source: "{#RedistFile}"; DestDir: "{tmp}"; DestName: "vc_redist.x64.exe"; Flags: deleteafterinstall; Check: NeedsVcRedist
#endif

[Icons]
Name: "{group}\Flow Spout Viewer"; Filename: "{app}\flow-spout-viewer.exe"
Name: "{group}\Uninstall Flow Spout Viewer"; Filename: "{uninstallexe}"
Name: "{autodesktop}\Flow Spout Viewer"; Filename: "{app}\flow-spout-viewer.exe"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "Flow Spout Viewer"; ValueData: """{app}\flow-spout-viewer.exe"""; Flags: uninsdeletevalue; Tasks: autostart

[Run]
#ifdef RedistFile
Filename: "{tmp}\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "Installing the Microsoft Visual C++ runtime..."; Flags: waituntilterminated skipifdoesntexist; Check: NeedsVcRedist
#endif
Filename: "{app}\flow-spout-viewer.exe"; Description: "Open Flow Spout Viewer"; Flags: nowait postinstall skipifsilent runasoriginaluser

[UninstallRun]
Filename: "{sys}\taskkill.exe"; Parameters: "/f /im flow-spout-viewer.exe"; Flags: runhidden waituntilterminated; RunOnceId: "KillViewer"

[Code]
function NeedsVcRedist: Boolean;
var
  Installed: Cardinal;
begin
  Result := not (RegQueryDWordValue(HKLM64, 'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64', 'Installed', Installed)
                 and (Installed = 1));
end;
