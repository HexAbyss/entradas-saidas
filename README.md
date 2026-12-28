<p align="center"><img src="art/icon.png" alt="" width="96"></p>

<h1 align="center">Entradas x Saídas</h1>

<p align="center">A Windows desktop app that records what each company bought and billed every month, and shows whether sales cover purchases plus 25%.</p>

<p align="center"><a href="https://github.com/HexAbyss/entradas-saidas/actions/workflows/tests.yml"><img src="https://github.com/HexAbyss/entradas-saidas/actions/workflows/tests.yml/badge.svg" alt="tests"></a></p>

**English** · [Português (Brasil)](docs/translations/pt-BR/README.md)

It was made to replace a spreadsheet with macros in an accounting office, where the people who use it needed to add and remove companies without touching formulas. The interface is in Brazilian Portuguese.

![Printable report of one company](art/report.png)

![Summary of all companies](art/summary.png)

The companies and values in these pictures are made up.

## What it does

- Keeps the purchases (Entradas) and billing (Saídas) of each company for the twelve months of each year. You type in a grid, can paste a block copied from Excel, and can undo.
- Computes the difference, Saídas − (Entradas + 25%), for each month and for the year, and marks the companies whose year is negative.
- Exports the report of one company, of all of them or only of the negative ones, as a single PDF or as one file per company.
- Exports the whole Entradas, Saídas and summary tables as landscape PDF.
- Registers companies with name, state registration and CNPJ. You type only the digits and the punctuation is added for you; CNPJ check digits are verified.
- Removing a company keeps its history, and it can be brought back.
- Imports a list of companies from CSV.
- Follows the Windows light or dark mode, and switches while open.
- Updates itself when a new version is released, after asking.

The state registration is formatted as `##.######-#`, the format used in Ceará.

## Installing

1. Download [EntradasSaidas-Instalador.exe](https://github.com/HexAbyss/entradas-saidas/releases/latest/download/EntradasSaidas-Instalador.exe) and run it.
2. Windows may warn that it does not know the publisher, because the installer is not code-signed. Choose "More info", then "Run anyway".

It installs for your own user in `%LOCALAPPDATA%\Programs\EntradasSaidas`, needs no administrator password, and creates Start menu and Desktop shortcuts. It needs 64-bit Windows 10 or 11. Later versions arrive on their own: the program offers them when it opens ([docs/UPDATING.md](docs/UPDATING.md)). Uninstalling from Windows Settings keeps your data.

To run it without installing, extract [EntradasSaidas.zip](https://github.com/HexAbyss/entradas-saidas/releases/latest/download/EntradasSaidas.zip) into a folder you can write to and open `EntradasSaidas.exe`.

## Your data

Everything stays on the computer, in `%LOCALAPPDATA%\EntradasSaidas\dados.db` (SQLite). The only thing the app does over the network is ask GitHub for a new version; none of your data is sent.

- Each day of use leaves a copy in the `copias` folder next to it. The 30 most recent are kept.
- "Salvar cópia" saves a copy wherever you choose.
- To restore a copy, or to move to another computer, close the app and put the file in that folder with the name `dados.db`.
- It is made for one computer and one user at a time, and refuses to open twice.
- The `ENTRADAS_SAIDAS_DADOS` environment variable points the app to another data folder.

The data is not encrypted. Anyone who can use your Windows account can read it.

## Starting with a list of companies

Use "Importar empresas" with a CSV file in this shape:

```
Nome;Inscrição Estadual;CNPJ
Empresa Modelo LTDA;061234567;11222333000181
```

A file named `empresas.csv` next to the program is also loaded on the first run, while the database is empty. If it sits next to the installer, the installer copies it there.

## Build

You need Visual Studio 2022 (or the Build Tools) with "Desktop development with C++", and Qt 6.8 for MSVC 2022 64-bit. CMake and Ninja come with Visual Studio.

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

The installer is built from `installer/EntradasSaidas.iss` with [Inno Setup 6](https://jrsoftware.org/isinfo.php). The script looks for Qt in `C:\Qt\6.8.3\msvc2022_64`; set `QT_DIR` if yours is somewhere else. It builds, runs the tests and leaves the program in `dist\EntradasSaidas`. The tests also write screenshots and sample PDFs to `build\capturas`.

| File | What is in it |
| --- | --- |
| `src/dados.*` | money, CNPJ, formatting and the database |
| `src/relatorio.*` | the report and the tables, drawn the same way on screen and in PDF |
| `src/janela.*` | the window and its pages |
| `src/atualizacao.*` | the updates |
| `src/estilo.h`, `src/icones.h` | look of the app |
| `installer/` | the installer |
| `tests/testes.cpp` | tests |

## Contributing

Open an issue or send a pull request; [CONTRIBUTING.md](CONTRIBUTING.md) explains how. See also [SUPPORT.md](SUPPORT.md), [SECURITY.md](SECURITY.md) and the [Code of Conduct](CODE_OF_CONDUCT.md).

## Licence

MIT, see [LICENSE](LICENSE). The program uses [Qt](https://www.qt.io/) under the LGPL v3 and links to it dynamically.
