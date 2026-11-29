# CyRevision 0.1.38 Alpha

This release includes Windows x64 and Ubuntu 24.04 Linux x64 builds from the current sources.

The corrected packages keep the same validated 0.1.38 application binaries. New setup destinations end in **CyRevision**, custom folders remain available, and shortcuts/uninstall entries use the product name. Existing installations keep their recorded location; changing it requires a backup and controlled uninstall/reinstall with configuration/data retained. The same-version repack is not an automatic relocation or a newer application update.

- Replace the former update path with the official CyInstaller 0.1.0 release engine, pinned by SHA-256.
- Use explicit GitHub-only verification: the configured repository, HTTPS and file hashes, with no independent publisher signature.
- Supply offline and web setups, complete autonomous portable archives and portable update payloads on Windows and Linux, plus a managed Debian package. No publisher APT repository is configured.
- Keep installed configuration/data locations and application ID `mrmybal.cyrevision`. Portable copies use local `UserData` paths, their own updater and relative receipts after moving the folder.
- Delegate application update checks, download, replacement, relaunch, startup confirmation and rollback to the local engine. Normal shutdown preserves the application's quit/save flow.
- Include CyUI 1.3.0, CyMCPSDK 0.7.5, improved backup ordering and the bilingual CyDoc 0.2.0 manual with task paths and clearer troubleshooting.

## Migration and limits

Use the trusted offline setup for the first migration from Inno/legacy updates, or extract the complete portable archive separately and explicitly copy the data you need. An old signed CyInstaller installation refuses a switch to GitHub-only mode through ordinary update. Back up its data, remove only that program while retaining data, then install afresh; do not edit its trust receipt.

Native V2 requires Windows and Direct3D 11. Linux targets Ubuntu 24.04 x64 and uses Classic; other distributions, ARM64 and macOS packages are not supplied by this release. Git workflows remain Beta; V2, Sync, Backup and plugins remain Alpha. Windows packages have no Authenticode signature. Keep independent backups and test recovery.

Historical checksum documents are preserved in the [trust-document archive](https://github.com/MrMybal/CyRevision/releases/download/v0.1.38/CyRevision-0.1.38-legacy-trust-documents.zip). Git tags and source history remain available.

[Downloads](https://github.com/MrMybal/CyRevision/releases/tag/v0.1.38) · [Français](https://github.com/MrMybal/CyRevision/blob/main/docs/release-0.1.38.fr.md) · [Update and migration guide](https://github.com/MrMybal/CyRevision/blob/main/docs/cyinstaller-integration.md)
