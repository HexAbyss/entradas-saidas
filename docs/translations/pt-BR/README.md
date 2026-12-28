<p align="center"><img src="../../../art/icon.png" alt="" width="96"></p>

<h1 align="center">Entradas x Saídas</h1>

<p align="center">Programa para Windows que registra o que cada empresa comprou e faturou em cada mês e mostra se as vendas cobrem as compras mais 25%.</p>

[English](../../../README.md) · **Português (Brasil)**

Foi feito para substituir uma planilha com macros num escritório de contabilidade, em que as pessoas precisavam incluir e remover empresas sem mexer em fórmulas.

![Relatório de uma empresa para impressão](../../../art/report.png)

![Resumo de todas as empresas](../../../art/summary.png)

As empresas e os valores das imagens são inventados.

## O que faz

- Guarda as entradas e as saídas de cada empresa nos doze meses de cada ano. A digitação é em grade, aceita colar um bloco copiado do Excel e permite desfazer.
- Calcula a diferença, Saídas − (Entradas + 25%), por mês e no ano, e marca as empresas com o ano negativo.
- Exporta o relatório de uma empresa, de todas ou só das negativas, em um PDF único ou um arquivo por empresa.
- Exporta as tabelas inteiras de Entradas, Saídas e Relatório Geral em PDF deitado.
- Cadastra empresas com nome, Inscrição Estadual e CNPJ. Você digita só os números e a pontuação entra sozinha; os dígitos do CNPJ são conferidos.
- Remover uma empresa guarda o histórico, e ela pode ser reativada.
- Importa uma lista de empresas em CSV.
- Acompanha o modo claro ou escuro do Windows, inclusive com o programa aberto.
- Atualiza sozinho quando sai uma versão nova, depois de perguntar.

A Inscrição Estadual segue o formato `##.######-#`, usado no Ceará.

## Como instalar

1. Baixe o [EntradasSaidas-Instalador.exe](https://github.com/HexAbyss/entradas-saidas/releases/latest/download/EntradasSaidas-Instalador.exe) e abra.
2. O Windows pode avisar que não conhece o fornecedor, porque o instalador não tem assinatura digital. Escolha "Mais informações" e depois "Executar assim mesmo".

A instalação é só para o seu usuário, em `%LOCALAPPDATA%\Programs\EntradasSaidas`, não pede senha de administrador e cria atalhos no menu Iniciar e na Área de Trabalho. Funciona no Windows 10 ou 11 de 64 bits. As próximas versões chegam sozinhas: o programa oferece a atualização ao abrir ([como funciona](../../UPDATING.md), em inglês). Desinstalar pelas Configurações do Windows mantém os dados.

Para usar sem instalar, extraia o [EntradasSaidas.zip](https://github.com/HexAbyss/entradas-saidas/releases/latest/download/EntradasSaidas.zip) numa pasta em que você possa gravar e abra o `EntradasSaidas.exe`.

## Seus dados

Tudo fica no computador, em `%LOCALAPPDATA%\EntradasSaidas\dados.db` (SQLite). A única coisa que o programa faz pela rede é perguntar ao GitHub se há versão nova; nenhum dado seu é enviado.

- Cada dia de uso deixa uma cópia na pasta `copias`, ao lado do banco. Ficam as 30 mais recentes.
- "Salvar cópia" grava uma cópia onde você escolher.
- Para restaurar uma cópia ou mudar de computador, feche o programa e coloque o arquivo nessa pasta com o nome `dados.db`.
- É feito para um computador e um usuário por vez, e não abre duas vezes.
- A variável de ambiente `ENTRADAS_SAIDAS_DADOS` aponta o programa para outra pasta de dados.

Os dados não são criptografados. Quem usa a sua conta do Windows consegue lê-los.

## Começar com uma lista de empresas

Use "Importar empresas" com um arquivo CSV neste formato:

```
Nome;Inscrição Estadual;CNPJ
Empresa Modelo LTDA;061234567;11222333000181
```

Um arquivo `empresas.csv` ao lado do programa também é carregado na primeira abertura, enquanto o banco está vazio. Se ele estiver ao lado do instalador, o instalador o copia para lá.

## Compilar

É preciso o Visual Studio 2022 (ou o Build Tools) com "Desenvolvimento para desktop com C++" e o Qt 6.8 para MSVC 2022 de 64 bits. O CMake e o Ninja vêm com o Visual Studio.

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

O script procura o Qt em `C:\Qt\6.8.3\msvc2022_64`; defina `QT_DIR` se o seu estiver em outro lugar. Ele compila, roda os testes e deixa o programa em `dist\EntradasSaidas`.

## Licença

MIT, veja [LICENSE](../../../LICENSE). O programa usa o [Qt](https://www.qt.io/) sob a LGPL v3, ligado dinamicamente.
