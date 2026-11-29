---
id: application-updates
title: Updates with CyInstaller
description: Use GitHub-verified installed and portable updates while preserving data and recovery.
section: Get started
parent: getting-started
order: 45
revision: 5
---

## Releases only {#releases-only}
CyRevision delegates application updates to the CyInstaller engine in this installation or portable copy. Version 0.1.38 explicitly uses GitHub-only verification: **MrMybal/CyRevision**, HTTPS and SHA-256 file hashes. There is no independent publisher signature. Git project exchange signatures are a separate feature and do not authenticate application releases.

## Update prompt {#update-prompt}
Help > Check for updates asks CyInstaller immediately. Automatic checks respect its interval. Choose **Open CyInstaller** to review the notes, then download/apply in that window. Opening it keeps CyRevision running; **Later** leaves the current version usable. An error does not mean “up to date”.

## Platform package {#platform-package}
Windows x64 includes Native V2, Classic, CLI, agents and the offline manual. Ubuntu 24.04 Linux x64 uses Classic and provides `.run`, `.deb` and portable ZIP packages. The Debian package downloads its verified replacement from GitHub and asks APT to install the local file; no publisher APT repository is added. macOS/ARM64 packages are not supplied by this release.

Use the complete `*-portable.zip` for a portable application. `*-portable-payload.zip` belongs to the updater and is not a standalone user distribution. Keep `_cyinstall/`, `CyInstallerUpdate` and all runtimes beside the program. A source/development build without engine metadata asks for setup/repair instead of using a second updater; `--disable-update-check` disables automatic development checks.

## Safe installation {#safe-installation}
Save your work before accepting an update. CyInstaller requests normal closure; CyRevision follows its quit/save flow even with close-to-tray enabled. Linux termination requests also enter that flow. If you cancel or an operation prevents closing, leave the application running and retry after saving and stopping active work.

The engine waits for the application and backend before replacing files. CyRevision records startup and confirms only after services and the project catalogue initialize. After repeated unconfirmed starts, CyInstaller can offer rollback. Relaunches carry `--cy-updated-from` and are logged. A missing engine/receipt needs repair or a fresh complete portable archive.

## First installation or migration {#first-installation}
Quit the old application and its background services. Back up installed configuration/data outside both program folders: `%APPDATA%/CyRevision` and `%LOCALAPPDATA%/CyRevision` on Windows; the application's existing XDG configuration/data locations on Linux. Keep personal repositories at their existing locations and test restoration before removing anything.

New installed copies propose a folder named **CyRevision** in the normal parent location. You may choose another destination with the necessary permissions; Program Files is only the default parent for machine-wide Windows installs. Shortcuts and the uninstall entry use the product name. The Debian package keeps its package-managed location; use the Linux `.run` setup when you need a custom destination.

For the first migration from Inno or the legacy updater, use the trusted offline setup in the normal program folder when it is empty. If that destination is occupied, back up the data and run the verified old uninstaller while retaining configuration/data before starting the new setup. An initial setup refuses a nonempty destination; never add an installer suffix to bypass it. Installed data/settings keep their locations. After setup, inspect projects and preferences before removing your backup.

An existing managed installation keeps its registered location, including an earlier `CyRevision-CyInstaller` folder. Corrected 0.1.38 packages reuse the same application binaries and version: the updater may correctly report “up to date”. Changing defaults does not move a folder. To use the normal name, back up configuration/data outside the program folder, close the app and updater, uninstall with **configuration and data retained**, then install the corrected setup in the desired empty folder with the same user/machine scope. Verify projects, settings and updates before discarding the backup. Do not rename an installed folder or edit its receipt/registry. Portable movement remains a separate supported operation.

Earlier private CyInstaller copies using Ed25519/root cannot switch to GitHub-only mode through an ordinary update, repair or edited receipt. Preserve a data backup, uninstall only that program with data retained, then explicitly install the new GitHub-mode version afresh. Public releases through 0.1.36 used the legacy installer. Never bypass a trust-policy refusal by editing `_cyinstall` state.

## Portable copies and moving a folder {#portable-copies}
Extract the complete portable ZIP into a separate folder. Configuration, data, cache and logs use `UserData/config`, `UserData/data`, `UserData/cache` and `UserData/logs` inside that copy. `profiles` and `.cyrevision` are also preserved. Native and Classic use the same local configuration. The configured portable cache follows the moved copy rather than an old absolute preference.

Close the application and updater before moving its **whole** folder, including `UserData` and `_cyinstall`. Open the moved executable or its local `CyInstallerUpdate`; its relative receipt keeps updates, rollback and data in that copy. Another portable copy or installed version remains independent. Projects stored outside the portable folder are still external paths and must remain accessible.

An old unmanaged portable used the normal per-user data locations. Extract the new format separately and explicitly copy the needed settings/data after backing them up; it does not silently move a shared installed profile into one portable copy.

[See also](doc:tray-and-startup)
