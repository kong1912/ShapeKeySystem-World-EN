# Building and packaging from source

> English translation of [docs/BUILD.md](../../docs/BUILD.md). The Chinese original is the reference. File and folder names stay in Chinese because they are the real names in the repository (for example `发布/` = "release").

## Requirements

Windows x64 with Visual Studio 2022 or the Build Tools (MSVC x64, Desktop C++ and the Windows SDK). You need `vswhere.exe`, `cl.exe`, `rc.exe`, `fxc.exe` and Windows PowerShell 5.1. Releases are built with MSVC 14.43. Work in a folder where UTF-8 and Chinese file names work normally.

SafetyHook, the amalgamated Zydis source and the Hub SDK header are already in the repository. A normal build and the tests below need no internet, no game folder, no user settings and no admin rights. The build script does not install the plugin.

## Building the release

Run these one line at a time from a Command Prompt in the repository root. If a step fails, read its output first.

```bat
build.cmd
tools\test-offline.cmd
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File tools\package.ps1
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File tools\package.ps1 -VerifyOnly
```

| Location | Contents |
| --- | --- |
| `build/WorldShapeKeys.dll` | The x64 plugin with its embedded panel resources |
| `build/tests/` | Synthetic mesh test programs and temporary profiles |
| `发布/nativePC/plugins/` | File tree for merge-installing; the DLL comes from your local build |
| `发布/SHA256.txt` | Per-file hashes of the install files |
| `dist/ShapeKeySystem-World-v1.1.3.zip` | The release download; only `nativePC` at the top |
| `dist/SHA256SUMS-v1.1.3.txt` | SHA-256 of the whole ZIP |

`build.cmd --dll-only` only compiles and doesn't refresh the release folder. A normal build calls `tools/package.ps1 -StageOnly`. Packaging writes to `dist` by default, or an absolute path given with `-OutputDirectory`. `-VerifyOnly` doesn't package again.

The scripts check dependency hashes, the DLL's architecture and version, copy outputs from an explicit file list, and reopen the ZIP to check each path and its content. The build uses `/Brepro`, with fixed archive order and times. A different compiler, SDK or zip implementation may give different binaries and archives. Check a download with the checksum file on the release page first, then check the unzipped content against `发布/SHA256.txt` from the same tag.

## Checking a release package

Put both release files in one folder and run this in PowerShell in that folder. It prints `True` when they match.

```powershell
$zip = 'ShapeKeySystem-World-v1.1.3.zip'
$expected = (Get-Content -LiteralPath 'SHA256SUMS-v1.1.3.txt' -Raw).Split(' ')[0]
(Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -eq $expected
```

## Maintaining releases

1. Update `SKS_VERSION` in the [version header](../../src/版本.hpp). The build passes it to the Windows file resource, the runtime log, the panel and the packaging script. Update the version in the README, user guide and changelog too.
2. Rebuild and re-run the tests from a clean checkout, and check the docs, licences and hashes in `发布/`. Game resources, personal settings, binaries and local replay recordings are not committed to Git.
3. Tag the checked commit like `v1.1.3`. Create a draft on GitHub Releases with the install ZIP and SHA-256 file of the same version. Check the files, publish, then download again from the public link to re-check.

For build problems, include your tool versions and the first error message. Test coverage is in [Validation](VALIDATION.md).
