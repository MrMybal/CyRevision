# CyInstaller integration and local releases

CyRevision keeps application ID `mrmybal.cyrevision` and its normal installed data paths. The official CyInstaller **0.1.0** release is pinned at commit `410d520f2f7298f61f8046b27d1e7ce0f338a37a`. Windows/Linux archives and individual CLI/UI SHA-256 values are recorded in `.cyinstaller/engine*.lock.json`.

The manifest is shared byte-for-byte by Windows and Linux. Keep UTF-8 with LF line endings on both hosts: SHA-256 checks the exact bytes. Packaging rejects CRLF before generating the archives.

## Installation name and destinations

The corrected 0.1.38 manifest keeps `app.name: CyRevision`, ID `mrmybal.cyrevision`, and the same data paths. Defaults are `{programs}/{app.name}` for user installs and `{programfiles}/{app.name}` for machine installs; only the final folder loses the incorrect suffix. `install.allow_custom_dir` stays `true`. Windows shortcuts and uninstall DisplayName use **CyRevision**. The `.run` installer also accepts a custom folder; native Debian packages keep the engine-managed `/opt/mrmybal.cyrevision` identity/location rather than inventing a second package layout.

Existing managed installations keep their recorded folder. A corrected default is not an automatic relocation, and repackaging unchanged 0.1.38 binaries does not create a newer version for the update checker. Keep a verified backup outside the program folder, close the app/updater, uninstall through the existing engine with configuration/data retained, then run the corrected setup with the same scope in an empty canonical or custom destination. Verify settings, projects and updates before discarding the backup. Never rename an installed directory or rewrite a receipt/registry. A legacy uninstaller must make an occupied canonical destination available before the new setup starts; adding a suffix is not a migration.

This correction follows CyInstaller main's `AGENTS.md` and the [updated French integration guide](https://github.com/MrMybal/CyInstaller/blob/main/Documentation/DocData/guides/CYINSTALLER-INTEGRATION.fr.md). Engine interfaces such as `_cyinstall/` and `CyInstallerUpdate` keep their technical names.

## Verification policy

The common manifest explicitly selects `"signing": {"mode":"github"}`. Releases trust the configured `MrMybal/CyRevision` repository via HTTPS and verify SHA-256 hashes. This is not an independent publisher signature or Authenticode. There is no private-key parameter, key generation, remote signer or signing workflow. The engine repository may require maintainer access to download build tools; its binaries are included in application distributions. Application online updates require publicly readable release assets; no GitHub token is included in the application.

Public versions through 0.1.36 used the legacy installer. Earlier private 0.1.37 CyInstaller experiments used Ed25519. Those copies refuse an ordinary downgrade to GitHub trust. Keep a verified external backup, uninstall only their program with configuration/data retained, then perform an explicit fresh setup. An unmanaged portable migrates by extracting the new complete archive separately and deliberately copying needed data. Never edit trust receipts or downgrade policy through repair.

## Runtime and portable layout

`ApplicationUpdateService` is the sole update adapter. It uses the current root's `_cyinstall/cyinstall` and `cyinstall-ui`, adding `.exe` on Windows. It parses final JSON events and codes 0/100/102/103, serializes commands and preserves failures. The UI owns download, replacement, relaunch and rollback. Opening it keeps the app alive. Windows close requests and Linux SIGTERM enter the application's normal quit/save flow. Startup confirmation follows successful service/catalogue initialization; relaunch logs `--cy-updated-from`.

The engine creates portable markers and relative receipts. `ApplicationPaths.ReadPortable` and the Native frontend validate their identity and resolve local paths from the actual application root, rejecting traversal and escaping links. Configuration/data/cache/logs use `UserData/{config,data,cache,logs}`. The portable cache does not reuse an old absolute preference. `profiles` and `.cyrevision` are additionally preserved. The engine owns its state and updater; application build inputs never manufacture `_cyinstall`.

## Local packaging

Download `cyinstall-win-x64.zip` and `cyinstall-linux-x64.zip` from CyInstaller v0.1.0 using an authorized maintainer account when necessary. Verify the release SHA256SUMS and the independent lock values before extraction/execution. Extract to `.tools/cyinstaller-0.1.0/cyinstall-PLATFORM/`. No runtime account credential belongs in a payload.

```powershell
./scripts/build-release.ps1 -Version 0.1.38
```

```sh
bash scripts/build-linux-release.sh 0.1.38 linux-x64
```

Linux needs .NET SDK 9, .NET runtime 8 for tests, Node.js 22+, CMake, C++20, libcurl development files and dpkg-deb. Run in an existing WSL/Linux environment. `CYREVISION_COMPILE_ONLY=1` and Windows `-CompileOnly` produce checked payloads for a combined local release. `scripts/package-cyinstaller.py` drives the official target engine for installed and portable outputs. `package-cyinstaller.ps1` and `package-cyinstaller-linux.py` are platform entry points. The former Linux signing script refuses use.

The shared manifest enables Linux `.run` and `.deb`, with native dependencies and publisher APT explicitly disabled. The `.deb` contains the engine and machine package receipt; update installs a verified GitHub local file through APT. Per-user data continues to use normal XDG paths. Keep Windows/Linux application manifests byte-identical, collect their assets and run `release-manifest` once over the combined directory. Publish `cyinstaller.json`, `update.json`, engines, setups, complete `*-portable.zip`, updater-only `*-portable-payload.zip`, application payloads and `SHA256SUMS.txt`. Do not publish reports, test profiles or candidate releases.

## Checks and publication

For a packaging-only correction, reuse the verified release's normal application payload on each platform, refresh only packaged documentation/resources, and compare every application executable/library hash before and after. Do not compile or change the application version when those binaries are unchanged. Generate fresh target packages with `scripts/package-cyinstaller.py`, combine with `scripts/finalize-cyinstaller-release.py`, regenerate checksums, and replace the assets of the existing release after isolated default/custom installation and migration checks. Keep the existing tag/history; the correction commit on `main` records the new packaging source.

Run the .NET, native, documentation and packaging tests, real isolated setup/update/rollback checks and two moved portable copies. Verify preserved data, wrong-copy rejection, corrupt payload refusal, normal closure and startup confirmation. Linux GUI checks use Xvfb; actual package lifecycle checks require an isolated root filesystem for APT/dpkg.

Scan sources, pushed history and extracted deliveries with Gitleaks plus the repository privacy tools. Keep results private in ignored artifacts. Commit with the maintainer's GitHub noreply identity and `[skip ci]`. Before push/tag/publication, record and temporarily disable only this repository's matching active workflows; restore their exact initial state afterward. Build locally, upload a draft, verify GitHub asset digests, publish, then remove the explicitly requested obsolete releases while retaining any still-required trust documents and all Git history.
