<#
.SYNOPSIS
  Publica uma versão: compila, testa, gera o instalador, assina e cria a release que os programas instalados vão baixar.

.EXAMPLE
  scripts\publicar.ps1 -NovaChave
  Uma única vez: cria a chave privada e mostra a pública, que vai em src\atualizacao.cpp.

.EXAMPLE
  scripts\publicar.ps1 -Notas "Novo filtro por ano.`nCorrige a exportação."
  Publica a versão que está em CMakeLists.txt. As notas aparecem para quem for atualizar.
#>
param(
    [switch]$NovaChave,
    [string]$Notas,
    [string]$Chave = $(if ($env:ENTRADAS_SAIDAS_KEY_FILE) { $env:ENTRADAS_SAIDAS_KEY_FILE } else { Join-Path $env:USERPROFILE 'entradas-saidas-key.json' })
)
$ErrorActionPreference = 'Stop'
$raiz = Split-Path $PSScriptRoot
$curva = [System.Security.Cryptography.ECCurve]::CreateFromFriendlyName('nistP256')
function ParaHex([byte[]]$b) { ($b | ForEach-Object { $_.ToString('x2') }) -join '' }
function DeHex([string]$s) { , [byte[]]($s -split '(?<=\G..)(?=.)' | ForEach-Object { [Convert]::ToByte($_, 16) }) }

if ($NovaChave) {
    if (Test-Path $Chave) { throw "$Chave já existe. Trocar a chave impede os programas já instalados de atualizar." }
    $p = ([System.Security.Cryptography.ECDsa]::Create($curva)).ExportParameters($true)
    New-Item -ItemType Directory -Force (Split-Path $Chave) | Out-Null
    @{ d = ParaHex $p.D; x = ParaHex $p.Q.X; y = ParaHex $p.Q.Y } | ConvertTo-Json | Set-Content -Encoding ascii $Chave
    Write-Host "Chave privada em $Chave. Faça cópia de segurança e nunca a coloque em um repositório."
    Write-Host "Chave pública: $(ParaHex $p.Q.X)$(ParaHex $p.Q.Y)"
    return
}

if (-not $Notas) { throw 'Informe -Notas com o que mudou nesta versão.' }
$k = Get-Content $Chave -Raw | ConvertFrom-Json
if (-not (Select-String -Path "$raiz\src\atualizacao.cpp" -SimpleMatch "$($k.x)$($k.y)" -Quiet)) {
    throw 'A chave deste computador não é a que o programa conhece: quem já instalou não conseguiria atualizar.'
}
if (-not ((Get-Content "$raiz\CMakeLists.txt" -Raw) -match 'project\(EntradasSaidas VERSION (\d+\.\d+\.\d+)')) { throw 'Versão não encontrada no CMakeLists.txt.' }
$versao = $Matches[1]
$iscc = "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Falta o Inno Setup 6: winget install JRSoftware.InnoSetup' }

# Só se publica o que está na main, igual ao GitHub.
if ((git -C $raiz branch --show-current) -ne 'main') { throw 'Publique a partir da main.' }
if (git -C $raiz status --porcelain) { throw 'Há alterações sem commit.' }
git -C $raiz fetch -q origin main
if ((git -C $raiz rev-parse HEAD) -ne (git -C $raiz rev-parse origin/main)) { throw 'A main local não é igual à do GitHub.' }
if (git -C $raiz ls-remote --tags origin "v$versao") { throw "A versão $versao já foi publicada. Aumente a versão no CMakeLists.txt." }

& "$raiz\build.ps1"
if ($LASTEXITCODE) { throw 'A compilação ou os testes falharam.' }

$saida = "$raiz\dist\release"
$pacote = "$saida\pacote"
if (Test-Path $saida) { Remove-Item -Recurse -Force $saida }
New-Item -ItemType Directory -Force $pacote | Out-Null
Copy-Item "$raiz\dist\EntradasSaidas\*" $pacote -Recurse
# A lista de empresas e qualquer banco são dados de clientes: nunca vão para a release.
Get-ChildItem $pacote -Recurse -File -Include *.csv, *.db, *.pdf | Remove-Item -Force
if (Get-ChildItem $pacote -Recurse -File -Include *.csv, *.db, *.pdf) { throw 'Sobrou arquivo de dados no pacote.' }

$zip = "$saida\EntradasSaidas.zip"
& "$env:SystemRoot\System32\tar.exe" -a -c -f $zip -C $pacote .
if ($LASTEXITCODE) { throw 'Falha ao compactar.' }

& $iscc /Qp "/DVersao=$versao" "/DOrigem=$pacote" "/O$saida" "$raiz\installer\EntradasSaidas.iss"
if ($LASTEXITCODE) { throw 'Falha ao gerar o instalador.' }

$manifesto = [ordered]@{
    programa = 'EntradasSaidas'; versao = $versao; notas = $Notas
    sha256 = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower(); tamanho = (Get-Item $zip).Length
} | ConvertTo-Json
$bytes = (New-Object System.Text.UTF8Encoding($false)).GetBytes($manifesto)
[IO.File]::WriteAllBytes("$saida\update.json", $bytes)

$parametros = New-Object System.Security.Cryptography.ECParameters
$parametros.Curve = $curva
$parametros.D = DeHex $k.d
$ponto = New-Object System.Security.Cryptography.ECPoint   # é um struct: preencher antes de atribuir
$ponto.X = DeHex $k.x
$ponto.Y = DeHex $k.y
$parametros.Q = $ponto
$resumo = [System.Security.Cryptography.SHA256]::Create().ComputeHash($bytes)
$assinatura = ([System.Security.Cryptography.ECDsa]::Create($parametros)).SignHash($resumo)
if ($assinatura.Length -ne 64) { throw "Assinatura com tamanho inesperado: $($assinatura.Length)" }
[IO.File]::WriteAllBytes("$saida\update.json.sig", $assinatura)

gh release create "v$versao" $zip "$saida\EntradasSaidas-Instalador.exe" "$saida\update.json" "$saida\update.json.sig" --target main --title "Entradas x Saídas $versao" --notes $Notas
if ($LASTEXITCODE) { throw 'A release não foi criada.' }
Write-Host "Versão $versao publicada."
