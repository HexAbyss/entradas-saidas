# Updating

The program updates itself from this repository's releases. It asks first.

## What the user sees

On opening, the program looks for a newer release. If there is one, a box shows the version and the release notes:

- **Atualizar agora** downloads it, puts the new files in place and reopens the program.
- **Depois** closes the box. It asks again the next time the program is opened.

Without an internet connection, nothing happens and the program works as usual.

The data is in another folder (`%LOCALAPPDATA%\EntradasSaidas`) and is not touched. Before updating, a copy of the database is saved there as `copias\antes-de-<version>.db`.

The only requests are to GitHub, so GitHub sees the computer's IP address and the generic client name `EntradasSaidas`. Nothing else is sent.

## How it works

1. The latest release has `update.json` (the manifest), `update.json.sig` and `EntradasSaidas.zip`. The manifest holds the version, the notes, and the size and SHA-256 of the zip.
2. The program checks the signature against the public key built into it, and ignores the release if the signature is wrong or the version is not higher than its own.
3. On yes, it downloads the zip and compares its size and SHA-256 with the manifest.
4. It unpacks the zip with Windows' own `tar.exe`. A file in use cannot be overwritten on Windows, but it can be renamed, so each old file becomes `<name>.old` and the new one takes its place. If any step fails, the steps already done are undone. The `.old` files are deleted the next time the program opens.

The signature is ECDSA P-256 over the manifest's SHA-256, checked with Windows' own crypto. Taking over the GitHub account is not enough to push a program to users: the private key is on the maintainer's computer and not on GitHub.

The program folder must be writable by the user. The installer uses `%LOCALAPPDATA%\Programs\EntradasSaidas`; if you extract the zip yourself, use somewhere like the Desktop or Documents, not `Program Files`.

## Releasing (maintainers)

Once: `scripts\publicar.ps1 -NovaChave` creates the private key, in `%USERPROFILE%\entradas-saidas-key.json` or in the file named by `ENTRADAS_SAIDAS_KEY_FILE`, and prints the public key for `src/atualizacao.cpp`. **Back the private key up and keep it out of every repository.** If it is lost, installed copies can never be updated again, because they only trust the old public key.

Releasing also needs Inno Setup 6 (`winget install JRSoftware.InnoSetup`), which builds the installer attached to each release.

For each release:

1. Raise `VERSION` in `CMakeLists.txt` in the same pull request as the change, and merge it.
2. On an up to date `main`, run:

```powershell
scripts\publicar.ps1 -Notas "O que mudou, em português, como o usuário vai ler."
```

The script refuses to run outside a clean `main`, builds and tests, builds the installer, leaves any company list or database out of the package, signs it and creates the release. The release must not be a pre-release: GitHub's "latest" skips those.
