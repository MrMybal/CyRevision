<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="#about-cyrevision">About CyRevision</a><br>
      <a href="https://mrmybal.github.io/CyRevision/">Application showcase</a><br>
      <a href="https://mrmybal.github.io/CyRevision/manual/Documentation.html#/en/getting-started">Documentation · English</a><br>
      <a href="https://github.com/MrMybal/CyRevision">Source repository</a><br>
      <a href="https://github.com/MrMybal/CyRevision/issues">Issue tracker</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle">
      <img src="src/CyRevision.Desktop/Assets/Branding/cyrevision-cy-simple-badge-transparent.png" alt="CyRevision logo" width="128">
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>Application license</sub><br><a href="LICENSE"><strong>AGPL-3.0</strong></a></p>
      <p><sub>Version</sub><br><a href="docs/release-0.1.39.md"><strong>0.1.39</strong></a><br><strong>ALPHA</strong></p>
      <p><a href="https://github.com/MrMybal/CyRevision/releases/tag/v0.1.39"><strong>Download CyRevision</strong></a><br><sub>Windows x64 · Linux x64</sub></p>
    </td>
  </tr>
</table>

<h1 align="center">CyRevision</h1>

A revision-control, synchronization and backup client for large projects, especially Unreal Engine productions. Work with local Git and Git LFS, review changes and pull requests, or enable independent backup and peer-to-peer services when a project needs them. GitHub is optional.

> **ALPHA · 0.1.39**
>
> Published for testing and feedback; features, interfaces and storage formats can still change. Git workflows are **Beta**; Native V2, Sync, Git + Sync, Lore, Backup and plugins remain **Alpha**. Keep independent backups and test recovery before production use. Read the [version notes and documented limitations](docs/release-0.1.39.md).

[![CyRevision Windows V2 with grouped projects, change preparation and a syntax-highlighted C++ comparison](docs/images/workspace-v2.png)](docs/images/workspace-v2.png)

The screenshots show the Windows V2 interface captured in 0.1.32 with the AuroraFlight sample project. The current published version is 0.1.39; Classic Avalonia remains available on Windows, Linux and macOS.

## About CyRevision

The sidebar contains projects; each project has its own workspaces and settings. Choose **Git**, **Git + Sync**, **Sync**, **Sync + Versions** or **Backup** without automatically starting every optional service. Plugins can contribute additional project-scoped modes.

Prepare changes, inspect file and Git LFS history, compare revisions and review GitHub pull requests and CI results. Detach workspaces for multi-monitor review. Multi Restore and the cherry-pick composer let you prepare recovery or branch changes with previews and explicit confirmation.

[![Git history showing revisions, files in the selected commit and the selected file difference](docs/images/history-v2.png)](docs/images/history-v2.png)

In **Git + Sync**, peers exchange signed Git bundles and content-addressed LFS objects; the working tree and active `.git` directory stay local. **Sync without Git** synchronizes the selected project folder. SHA-256 snapshots and cold archives provide a separate backup workflow.

Syncthing uses a dedicated profile for each CyRevision project. CyRevision never configures or stops an existing personal Syncthing instance; it stops only the child process it started. VPN, remote builds and editor integrations are optional and configured separately.

<details>
<summary>Side-by-side configuration comparison</summary>

[![CyRevision light theme comparing two INI versions with aligned lines, additions and removals](docs/images/split-diff-v2.png)](docs/images/split-diff-v2.png)

Text comparisons support unified and side-by-side views. Image comparisons, heatmaps, OBJ geometry and simplified Unreal-package inspection serve different asset types; an offline package preview is not an Unreal Editor rendering.

</details>

## Features

- **Git and Git LFS:** status, staging, commits, branches, merges, remotes, annotations, history, A ↔ B comparisons, file locks, Git graphs and per-file/LFS history.
- **Recovery and branch composition:** select file versions with Multi Restore; prepare ordered cherry-picks, identify equivalent patches and update inactive local branches through temporary worktrees. Local-change protection and recovery copies accompany restore operations.
- **Pull requests and CI:** GitHub/GitHub Enterprise requests, creation, reviews, conversations, files/diffs, ownership and state indicators, conflict inspection, confirmed merging and local branch cleanup. Read complete CI logs, search/filter errors and warnings, rerun workflows or cancel eligible runs.
- **P2P collaboration:** signed Git exchange, LFS inventories, resumable transfers, role-based peer admission, verification codes and revocation. Git exchange does not synchronize the active `.git` directory.
- **Backups and optional storage:** deduplicated snapshots, retention and cold-archive copies; safe LFS storage relocation/classification. The optional **Git + CyStore — Alpha** mode captures hydrated LFS data in verified, deduplicated 1–8 MiB chunks without rewriting Git pointers.
- **Code and assets:** project tree, Ctrl+Shift+F search, file patterns, symbol outline, text preview, selected-line history and engine-independent asset comparisons.
- **AI and MCP:** streaming CyMCPSDK assistant, CLI companion and local MCP with four access profiles sharing real operations; 264 reviewed desktop actions with argument and target validation. Existing Codex CLI, **OpenCode CLI**, API/local-model integrations and project MCP profiles remain available.
- **Editor and task integrations:** optional Unreal, Unity and Godot companions, project-scoped Perforce `p4` workflows, and Jira Cloud, ClickUp and CyTask links/transitions. Task completion after merge can require confirmation or follow an explicitly configured policy.
- **Network and agents:** optional WireGuard tunnels, Unreal Swarm tools, VPN file inbox/folder sharing, allowlisted remote-build recipes and an integrated or autonomous Discord agent. A separate optional Linux server provides an API, scheduling and a protected web dashboard.
- **Workspace and help:** detachable views, resizable/reorderable tables where offered, themes, keyboard preferences, tray residence and launch-at-login controls. English is the default; French is included.
- **Local documentation:** 87 pages in each language with CyDoc 0.2.0, contextual F1 links, section search (Ctrl+K), breadcrumbs, task paths, six themes, screenshots, a gallery and localized diagrams/graphs with text alternatives.
- **Application updates:** check published releases at startup or from Help, review release notes and choose download/install. CyInstaller owns verification, channels, installation, relaunch and rollback, with normal application shutdown.

---

## Installation

[Download release 0.1.39 Alpha](https://github.com/MrMybal/CyRevision/releases/tag/v0.1.39). Desktop packages are self-contained: installing the .NET SDK or runtime is not required to run them.

**Available packages:** this release includes Windows x64 and Ubuntu 24.04 Linux x64. macOS and Linux ARM64 remain source targets; no new packages are provided for them.

| Platform | Published packages | Start |
| --- | --- | --- |
| Windows 10/11 x64 · Direct3D 11 for V2 | [Offline setup](https://github.com/MrMybal/CyRevision/releases/download/v0.1.39/CyRevision-0.1.39-win-x64-setup.exe) · [Portable ZIP](https://github.com/MrMybal/CyRevision/releases/download/v0.1.39/CyRevision-0.1.39-win-x64-portable.zip) | Run `CyRevision.Native.exe`; use `CyRevision.Desktop.exe --classic` for Classic. |
| Ubuntu 24.04 Linux x64 | [Offline setup](https://github.com/MrMybal/CyRevision/releases/download/v0.1.39/CyRevision-0.1.39-linux-x64-setup.run) · [Debian package](https://github.com/MrMybal/CyRevision/releases/download/v0.1.39/CyRevision-0.1.39-linux-x64.deb) · [Portable ZIP](https://github.com/MrMybal/CyRevision/releases/download/v0.1.39/CyRevision-0.1.39-linux-x64-portable.zip) | Run the setup or install the downloaded `.deb` with `sudo apt install ./FILE.deb`; portable: `./CyRevision.Desktop`. |

1. Choose the package for your platform. Keep the **entire** portable folder, including `Documentation`, plugins, agents and runtime directories.
2. Install/extract the application and open an existing repository, clone a repository, create one or add a folder.
3. Select a project mode and enable only the services it needs.

Git and Git LFS are required for Git workflows. Syncthing is used only by Sync modes; official runtimes are included in release packages. WireGuard and provider/editor tools are needed only when their integrations are enabled. See the [published SHA-256 sums](https://github.com/MrMybal/CyRevision/releases/download/v0.1.39/SHA256SUMS.txt) and [package/trust limitations](docs/release-0.1.39.md#migration-and-limits). Use **Help > Check for updates** for later releases.

CyInstaller verifies releases from **MrMybal/CyRevision over HTTPS with SHA-256**. This distribution uses explicit `signing.mode: github`; it has no independent publisher signature or Windows Authenticode signature. All updates use the engine in this installation's or portable copy's `_cyinstall/` folder. Portable configuration, data, cache and logs stay in `UserData/`; keep the complete extracted folder and use the user-facing `*-portable.zip`, not `*-portable-payload.zip`.

The corrected 0.1.39 packages propose a program folder named **CyRevision**, with the existing parent location retained, and let you choose another writable destination. Shortcuts and the uninstall entry display **CyRevision**. Existing installations keep their registered folder, including an earlier `CyRevision-CyInstaller` location; a default-path correction does not move them or trigger a new application version. To change that location, back up data outside the program folder, uninstall with configuration/data retained, then reinstall in the desired empty folder. Do not rename an installed folder or edit its receipt.

For the first migration from the old updater, preserve configuration/data and close its processes. If the normal program destination is occupied, use its verified uninstaller before running the trusted CyInstaller setup; never add an installer suffix to bypass an occupied folder. Extract an unmanaged portable into a separate folder instead. Existing installed configuration/data and external projects keep their paths. An earlier private CyInstaller copy using Ed25519/root cannot downgrade to GitHub mode through an ordinary update: retain a data backup, uninstall only the program while keeping data, then explicitly install afresh. See [migration and recovery](docs/cyinstaller-integration.md).

### Documentation

Read the [English online manual](https://mrmybal.github.io/CyRevision/manual/Documentation.html#/en/getting-started) or [French edition](https://mrmybal.github.io/CyRevision/manual/Documentation.html#/fr/getting-started). Both open the complete CyDoc HTML reader with navigation, search, images and diagrams.

The application also includes the same reader **offline**: open **Help > User guide** or press **F1** for the active workspace. Keep the whole `Documentation` folder, including `DocData`, or open `Documentation/Documentation.html` from the extracted package. No server, CDN, Node.js runtime or connection is required for local reading. `DocAI.md` remains a separate agent-oriented sidecar, outside human navigation.

The manual in this repository uses **CyDoc 0.2.0** with 87 complete pages per language. Start with [your first session](https://mrmybal.github.io/CyRevision/manual/Documentation.html#/en/getting-started/first-session), [a local commit](https://mrmybal.github.io/CyRevision/manual/Documentation.html#/en/git-workflow/create-a-revision), [snapshot recovery](https://mrmybal.github.io/CyRevision/manual/Documentation.html#/en/backups/restore) or [troubleshooting](https://mrmybal.github.io/CyRevision/manual/Documentation.html#/en/troubleshooting). Previous/Next follows each task path; the topic tree remains available. Published application packages and the independently deployed online reader may contain an earlier documentation revision.

### Assistant, CLI and MCP

Enable **AI Workspace** in Plugins, then open **Code & Assets > AI Assistant > CyMCPSDK**.

1. List providers and models, choose their exact IDs, configure the provider and connect.
2. Choose the local access profile: **Free** is the default, allowing exposed operations without a token or extra confirmation. Local controlled, Token only and Protected remain available; explicit choices are preserved.
3. In controlled profiles, enable the required grants and approve exact mutations in the global confirmation window. Argument validation and stale-target checks apply in every profile. Start local MCP displays its loopback URL directly.

The live registry covers PR/CI, Sync/VPN, task links, plugins, builds, preferences and other existing workflows. Git/LFS, files, search and backups are also available headlessly. Credential enrollment, arbitrary shell execution and executable installation remain host-owned. Open the **CyMCPSDK assistant, CLI and MCP** chapter in the bundled manual for setup and operational limits.

~~~powershell
./Cli/CyRevision.Cli.exe list --project PROJECT_FOLDER
./Cli/CyRevision.Cli.exe invoke project.info --project PROJECT_FOLDER
./Cli/CyRevision.Cli.exe list --instance PRIVATE_INSTANCE_FILE
~~~

The instance descriptor is created with **Start local MCP** in the assistant panel. Attached clients use the running application's permissions and confirmation UI.

### Showcase

Visit the [CyRevision showcase](https://mrmybal.github.io/CyRevision/) or its [French edition](https://mrmybal.github.io/CyRevision/?lang=fr): real screenshots, localized diagrams, workflows and in-page image enlargement. The complete manual is included. [Build and hosting instructions](website/README.md) also describe how to generate a movable offline copy with `node website/build.mjs` and open `dist/website/index.html`.

## Source, build and required libraries

<details>
<summary>Build Classic, Windows V2 and distribution packages</summary>

### Requirements

- .NET SDK **9.x**, matching CI; the managed application targets **.NET 8**.
- Node.js **22+** and npm for documentation generation/checks during builds, not for reading the manual.
- Git; Git LFS when testing LFS workflows.
- Windows V2: Visual Studio C++ desktop tools, CMake **3.24+**, C++20 and Direct3D 11.
- Python 3 for packaging/check scripts; Pillow only when regenerating diagram images. The pinned CyInstaller 0.1.0 release engine for installers.
- Optional services require their own tools; none is needed merely to read or build the manual.

### Get the source

~~~sh
git clone https://github.com/MrMybal/CyRevision.git
cd CyRevision
~~~

### Build and run Classic

~~~sh
dotnet restore CyRevision.sln
dotnet build CyRevision.sln -c Release
dotnet test CyRevision.sln -c Release
dotnet run --project src/CyRevision.Desktop/CyRevision.Desktop.csproj -c Release
~~~

Open `CyRevision.sln` in Rider or another .NET IDE. Avalonia's IDE tools are optional. `AvaloniaUI.DiagnosticsSupport` is development-only and excluded from Release assets; connecting the separate Developer Tools is governed by the [publisher's tooling requirements](https://docs.avaloniaui.net/tools/faq).

### Build Windows V2

~~~powershell
./scripts/build-native-v2.ps1
~~~

Start `artifacts/native-v2/CyRevision.Native.exe`. The pinned CyUI source and Dear ImGui are included under `native/vendor`; the script downloads a checksum-pinned nlohmann/json header. Only the selected native modules are linked; audio, CEF and the demo are disabled.

CyMCPSDK 0.8.0 is source-pinned in `native/cymcp.lock.json`; the scripts compile Core, Platform, Http, MCP and AI and package their license notices. Optional embedded Code Mode, native result grep, category/documentation discovery and application-owned CyInsight tracing are described in [the integration guide](docs/cymcp-080-integration.md). CMake 3.24+, C++20 and C11 (Code Mode) are required. Linux/macOS additionally need libcurl development files; run `bash scripts/build-cymcp.sh` before a direct Classic/CLI development build. The full platform packaging scripts perform this step automatically.

### Build packages and the manual

~~~powershell
./scripts/build-release.cmd 0.1.39
~~~

~~~sh
bash scripts/build-linux-release.sh 0.1.39 linux-x64
bash scripts/build-linux-release.sh 0.1.39 linux-arm64
bash scripts/build-macos-release.sh 0.1.39 osx-x64
bash scripts/build-macos-release.sh 0.1.39 osx-arm64
~~~

Run platform packaging on its matching operating system. [Release build instructions](docs/releasing.md) describe the installers and CI. `scripts/publish.ps1` and `scripts/publish.sh` provide development publish commands.

The desktop build generates/copies the complete manual. Its sources/toolchain are under `.CyDocBuild` and are not shipped with the manual. To regenerate or check it explicitly:

~~~sh
node .CyDocBuild/build.mjs
node .CyDocBuild/build.mjs --check
node --test .CyDocBuild/test/*.test.mjs
~~~

</details>

---

## License

**CyRevision uses the [GNU Affero General Public License v3.0](LICENSE).** The licenses of CyUI, CyDoc and other dependencies do not replace the application's license.

### Main libraries

| Library · source | License · terms | Use / scope |
| --- | --- | --- |
| [.NET / ASP.NET Core](https://github.com/dotnet/runtime) | [MIT and third-party notices](https://github.com/dotnet/runtime/blob/main/LICENSE.TXT) | Managed desktop engine, agents and optional server; runtimes are bundled in published packages. |
| [Avalonia 12.1.0](https://github.com/AvaloniaUI/Avalonia) | [MIT](https://github.com/AvaloniaUI/Avalonia/blob/master/licence.md) | Classic interface and desktop host; controls, Fluent theme and font package are referenced by the desktop project. |
| [Inter](https://github.com/rsms/inter) | [SIL OFL-1.1](https://github.com/rsms/inter/blob/master/LICENSE.txt) | Typeface supplied through Avalonia.Fonts.Inter; distinct from the framework license. |
| [SkiaSharp](https://github.com/mono/SkiaSharp) | [MIT](https://github.com/mono/SkiaSharp/blob/main/LICENSE.txt), with Skia/native component notices | Image/asset comparisons and Classic graphics. Preserve native component notices. |
| [CyUI 1.3.0](https://github.com/MrMybal/CyUI) | [MIT](native/vendor/CyUI/LICENSE) | Modular Windows V2 interface; source access currently requires permission. |
| [CyMCPSDK 0.8.0](https://github.com/MrMybal/CyMCPSDK) | [MIT](native/vendor/CyMCPSDK/LICENSE) | Source-pinned Core, Platform, Http, MCP and AI modules; assistant/CLI/MCP registry. |
| [QuickJS-NG 0.18.0](https://github.com/quickjs-ng/quickjs) | [MIT](https://github.com/quickjs-ng/quickjs/blob/d7215b0ad3fc2c562e8317fd9bca058fd4863804/LICENSE) | Optional statically embedded Code Mode; its license is packaged when enabled. |
| [CyInsightLib 0.1.1](https://github.com/MrMybal/CyInsightLib) | [MIT](native/vendor/CyMCPSDK/third_party/cyinsightlib/LICENSE) | Optional shared tracing runtime; application-owned session and static labels. |
| [Dear ImGui](https://github.com/ocornut/imgui) | [MIT](native/vendor/CyUI/third_party/imgui/LICENSE.txt); [stb MIT / public-domain choice](native/vendor/CyUI/THIRD_PARTY_NOTICES.md) | Native UI and embedded stb components. |
| [ImGuiColorTextEdit](https://github.com/goossens/ImGuiColorTextEdit) | [MIT](native/vendor/CyUI/third_party/texteditor/LICENSE) | Optional editor component selected by V2's CodeEditor module. |
| [Lexilla / Scintilla / SciTE](https://github.com/ScintillaOrg/lexilla) | [HPND-style permissive terms](native/vendor/CyUI/third_party/lexilla/License.txt) | Syntax engines, public headers and keyword data; no Scintilla UI is linked. |
| [nlohmann/json](https://github.com/nlohmann/json) | [MIT](native/Licenses/nlohmann-json.txt) | Native frontend/managed-engine JSON messages. |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc/tree/9837f81) | [MIT](Documentation/DocData/CyDoc-LICENSE.txt) | Bundled local reader with image, gallery and graph modules; snapshot 9837f81, built locally and checksum-pinned. |
| [CyInstaller 0.1.0](https://github.com/MrMybal/CyInstaller) | [MIT](.cyinstaller/CyInstaller-LICENSE.txt) | Local installer/updater engine; GitHub/HTTPS and SHA-256 verification. |

### Build and development tools

| Library · source | License · terms | Use / scope |
| --- | --- | --- |
| [marked](https://github.com/markedjs/marked) | [MIT](https://github.com/markedjs/marked/blob/v17.0.6/LICENSE.md) | Build-time Markdown compilation. |
| [PrismJS](https://github.com/PrismJS/prism) | [MIT](https://github.com/PrismJS/prism/blob/master/LICENSE) | Build-time code highlighting. |
| [esbuild](https://github.com/evanw/esbuild) | [MIT](https://github.com/evanw/esbuild/blob/main/LICENSE.md) | Documentation bundling. |
| [Happy DOM](https://github.com/capricorn86/happy-dom) | [MIT](https://github.com/capricorn86/happy-dom/blob/master/LICENSE) | Documentation DOM test fixtures only. |
| [AvaloniaUI.DiagnosticsSupport](https://www.nuget.org/packages/AvaloniaUI.DiagnosticsSupport/2.2.3) | [Publisher's integration/tooling FAQ](https://docs.avaloniaui.net/tools/faq) | Debug-only bridge; referencing it does not require a Developer Tools license, but opening Developer Tools does. Not classified as the core framework's MIT license. |
| [xUnit.net](https://github.com/xunit/xunit) | [Apache-2.0](https://licenses.nuget.org/Apache-2.0) | Managed tests, not the application runtime. |
| [Node.js](https://github.com/nodejs/node) | [MIT and component notices](https://github.com/nodejs/node/blob/main/LICENSE) | Documentation build tools only; not bundled for reading. |
| [CPython](https://github.com/python/cpython) / [Pillow](https://github.com/python-pillow/Pillow) | [PSF and component notices](https://github.com/python/cpython/blob/3.11/LICENSE) / [MIT-CMU](https://github.com/python-pillow/Pillow/blob/main/LICENSE) | Packaging scripts and optional diagram authoring; not a desktop runtime requirement. |
| [CMake](https://github.com/Kitware/CMake) | [BSD-3-Clause and notices](https://cmake.org/licensing/) | Native build configuration. MSVC and Inno Setup have their own toolchain terms. |

### Optional tools and host integrations

| Library · source | License · terms | Use / scope |
| --- | --- | --- |
| [Git](https://git-scm.com/) | [GPL-2.0](https://github.com/git/git/blob/master/COPYING) | External CLI for Git projects. |
| [Git LFS](https://github.com/git-lfs/git-lfs) | [MIT](https://github.com/git-lfs/git-lfs/blob/main/LICENSE.md) | External CLI for LFS projects. |
| [Syncthing](https://github.com/syncthing/syncthing) | [MPL-2.0](https://github.com/syncthing/syncthing/blob/main/LICENSE) | Official bundled runtime; starts only when the selected Sync mode is enabled. |
| [WireGuard](https://www.wireguard.com/) | [Platform-specific component terms](src/CyRevision.Desktop/VpnRuntime/README.md); [wireguard-tools GPL-2.0](https://git.zx2c4.com/wireguard-tools/tree/COPYING) | Optional system or separately provided VPN runtime. |
| [Perforce p4](https://www.perforce.com/products/helix-core) | [Perforce's terms](https://www.perforce.com/legal) | Optional external CLI; not an included open-source library. |
| [Unreal Engine](https://www.unrealengine.com/) | [Epic's Unreal Engine terms](https://www.unrealengine.com/eula/unreal) | Host editor/SDK for the optional companion; the engine is not distributed with CyRevision. |

This is an index of main components, not a replacement for complete transitive notices. Keep the package's `Licenses`, `Documentation/DocData/CyDoc-LICENSE.txt`, native notices and Syncthing license/source references. Private repository access is not required to read the license texts included in a package.

## References and links

- [Application showcase](https://mrmybal.github.io/CyRevision/) · [English manual](https://mrmybal.github.io/CyRevision/manual/Documentation.html#/en/getting-started) · [Manuel en français](https://mrmybal.github.io/CyRevision/manual/Documentation.html#/fr/getting-started).
- [Release 0.1.39](https://github.com/MrMybal/CyRevision/releases/tag/v0.1.39) · [SHA-256 sums](https://github.com/MrMybal/CyRevision/releases/download/v0.1.39/SHA256SUMS.txt) · [Issue tracker](https://github.com/MrMybal/CyRevision/issues).
- [Architecture](docs/architecture.md) · [Security model](docs/security.md) · [Server/API](docs/server-api.md) · [Linux server setup](docs/linux-server.md).
- [Unreal companion](plugins/CyRevisionUnreal/README.md) · [Unity companion](plugins/CyRevisionUnity/README.md) · [Godot companion](plugins/CyRevisionGodot/README.md).
- [Release packaging](docs/releasing.md) · [English version notes](docs/release-0.1.39.md) · [Notes de version en français](docs/release-0.1.39.fr.md).
