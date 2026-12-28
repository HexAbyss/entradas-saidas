; Instalador por usuário, sem pedir administrador. Gerado por scripts\publicar.ps1:
;   ISCC /DVersao=1.2.3 /DOrigem=<pasta do programa> /O<saída> EntradasSaidas.iss
; /DTeste gera uma variante com outro nome e identificador, para testar sem tocar na instalação real.
#ifdef Teste
  #define Id "HexAbyss.EntradasSaidas.Teste"
  #define Nome "Entradas x Saídas (teste)"
#else
  #define Id "HexAbyss.EntradasSaidas"
  #define Nome "Entradas x Saídas"
#endif

[Setup]
AppId={#Id}
AppName={#Nome}
; Sem AppVersion: o programa se atualiza sozinho e a lista de aplicativos do Windows mostraria a versão antiga.
AppVerName={#Nome}
AppPublisher=HexAbyss
VersionInfoVersion={#Versao}
; A atualização automática precisa gravar na pasta do programa, por isso ela não vai para Arquivos de Programas.
DefaultDirName={localappdata}\Programs\EntradasSaidas
PrivilegesRequired=lowest
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
CloseApplications=yes
WizardStyle=modern
SetupIconFile=..\src\icone.ico
UninstallDisplayIcon={app}\EntradasSaidas.exe
OutputBaseFilename=EntradasSaidas-Instalador

[Languages]
Name: "ptbr"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "atalho"; Description: "{cm:CreateDesktopIcon}"

[Files]
; Nenhum dado entra no instalador.
Source: "{#Origem}\*"; DestDir: "{app}"; Excludes: "*.csv,*.db,*.pdf"; Flags: ignoreversion recursesubdirs createallsubdirs
; Uma lista empresas.csv ao lado do instalador (num pendrive, por exemplo) vai junto e é importada na primeira abertura.
Source: "{src}\empresas.csv"; DestDir: "{app}"; Flags: external skipifsourcedoesntexist

[Icons]
Name: "{userprograms}\{#Nome}"; Filename: "{app}\EntradasSaidas.exe"
Name: "{userdesktop}\{#Nome}"; Filename: "{app}\EntradasSaidas.exe"; Tasks: atalho

[Run]
Filename: "{app}\EntradasSaidas.exe"; Description: "{cm:LaunchProgram,{#Nome}}"; Flags: nowait postinstall skipifsilent

; As atualizações criam arquivos que o instalador não conhece. Os dados, em {localappdata}\EntradasSaidas, ficam.
[UninstallDelete]
Type: files; Name: "{app}\*.dll"
Type: files; Name: "{app}\*.old"
Type: files; Name: "{app}\atualizacao-antigos.txt"
Type: filesandordirs; Name: "{app}\imageformats"
Type: filesandordirs; Name: "{app}\platforms"
Type: filesandordirs; Name: "{app}\sqldrivers"
Type: filesandordirs; Name: "{app}\styles"
Type: filesandordirs; Name: "{app}\translations"
Type: dirifempty; Name: "{app}"
