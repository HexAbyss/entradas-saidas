# Contributing

Thanks for helping.

## Never publish real data

This is the one rule with no exceptions. Do not put real company names, CNPJ or state registration numbers, values, databases, CSV lists or exported PDFs in the code, tests, screenshots, issues or pull requests. This repository is public. Use made-up names and numbers.

## Before you start

1. Look at the [open issues](https://github.com/HexAbyss/entradas-saidas/issues). If your idea is not there, open one and say what you plan to do.
2. Work on a branch named `feat/...` or `fix/...`. Do not commit to `main`.
3. Keep the pull request small and about one thing.

## Code

Identifiers, comments and everything the user reads are in Portuguese. Documentation and commit messages are in English, following [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `chore:`).

Money is stored as whole cents, never as floating point.

## Building and testing

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

The [README](README.md#build) lists what you need. The script runs the tests; add one in `tests/testes.cpp` for the behaviour you change, and look at the screenshots in `build\capturas` if you changed something visible.

## Pull requests

Say what changed, why, and how you tried it. Link the issue with `Closes #N`. A maintainer reviews and merges.

By contributing you agree your work is released under the [MIT licence](LICENSE), and that you follow the [Code of Conduct](CODE_OF_CONDUCT.md).
