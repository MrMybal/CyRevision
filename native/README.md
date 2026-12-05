# CyRevision V2 Alpha

The Windows frontend uses C++20, Dear ImGui docking, modular CyUI and Direct3D 11. It
starts the managed desktop engine with `--native-backend` and communicates using
newline-delimited JSON over inherited pipes. One engine is shared by the main
window and detached views; detached workspaces follow the active project.

Build from the repository root with `./scripts/build-native-v2.ps1`. Use
`-CyUiPath` to test an alternative CyUI checkout; release builds use the included
snapshot in `vendor/CyUI`. The pinned nlohmann/json header is downloaded into the
ignored `.tools` directory and verified before compilation.

CyUI 1.3.0 is pinned at `1e9ed1f5fb6981fb54644184766c44a3cb93691e` in
`cyui.lock.json`. Source, diff, editing, property, document and image views use
the selected shared modules. One host ImGui target is supplied to CyUI. Audio,
CEF and the demo are disabled; Gallery supplies the existing live theme editor.
The build verifies the dependency snapshot and installs all selected modules'
third-party notices. See [the migration guide](../docs/cyui-modular-migration.md)
for the adoption map, boundaries, dependency update and verification commands.

CyUI is available at [MrMybal/CyUI](https://github.com/MrMybal/CyUI) (currently
private) under the [MIT License](https://github.com/MrMybal/CyUI/blob/main/LICENSE).
Windows packages include the full license in `Licenses/CyUI.txt` and its source
reference in `Licenses/CyUI-Source.md`.

Run CTest through the build script for headless input regression coverage.
`python scripts/test_native_backend.py --capture-native artifacts/native-v2/CyRevision.Native.exe`
tests the real frontend/engine pair using temporary repositories and profiles,
including detached-window visibility while the main window is minimized.

The native frontend currently targets Windows x64. Closing its window hides the
main and auxiliary views in the system tray without stopping the engine or its
services. The tray menu restores the UI or explicitly quits through the normal
confirmation flow. Desktop preferences control tray residence and hidden startup;
Classic Avalonia remains available on all supported platforms.

Application updates use one process adapter for the installed CyInstaller engine.
Manual and automatic checks, native/Classic menus, startup confirmation and
rollback all use this adapter. CyInstaller owns trust, release selection,
downloads and file replacement. Opening its window keeps the application open;
accepting an update sends the normal quit request, bypassing close-to-tray while
the updater window is active. Development launches can use `--disable-update-check`.
The Windows x64 manifest and trusted engine hashes are in `.cyinstaller/`.
See `docs/cyinstaller-integration.md` for packaging and first-install migration.

## Shared assistant, CLI and MCP runtime

CyMCPSDK 0.8.0 is pinned at `721df76c33e49d7d7b05bb55dc388e2b2207184b`
in `cymcp.lock.json`. The application builds Core, Platform, Http, MCP and AI
from the vendored source snapshot, not an SDK download or precompiled bridge.
To refresh that snapshot from a local SDK checkout, use
`./scripts/vendor-cymcp.ps1 -Source ../CyMCPSDK -Revision FULL_COMMIT -Update`.
The script refuses modified vendored files; if the checkout is unavailable it
uses the authenticated Git remote. `scripts/verify-cymcp-snapshot.py` verifies
the pinned files before building with `scripts/build-cymcp.ps1` (Windows) or
`scripts/build-cymcp.sh` (Linux/macOS on their target platform).

Free is the default local MCP profile; the running UI displays its
`http://127.0.0.1:PORT/mcp` address. Free accepts that URL alone and uses the SDK's
`LocalAccessProfile::free`, tokenless loopback HTTP and `Policy::allow_all()`
registry. Argument validation and project/mode checks are unchanged.
The same HTTP server publishes `/.well-known/cymcp` without credentials, including
in token profiles. Its five fields are `protocol`, `path`, `name`, `version` (the
SDK MCP server version) and `requiresToken`. A separate MCP JSON-RPC handler keeps
SDK/CLI envelopes on `/v1` under their existing profile policy. CyMCPHub owns port
scanning; the application does not scan ports.

Local controlled, Token only and Protected remain selectable. Choices are
persisted per project. A profile change blocks the old registry until SDK
restart or Start local MCP applies it. The CLI also accepts `--instance URL`
and `--access-profile free|local-controlled|token-only|protected`; token profiles
require a private descriptor or `--token` when attaching by URL.

Run `python scripts/test_cymcp_access_profiles.py` against the development
output in `artifacts/cymcp-access` for real desktop read/write, authentication,
CLI and local-fixture chat checks. No GitHub workflow is needed.

CyMCPSDK 0.8.0 requires libcurl development files on Windows as well as POSIX.
`scripts/build-cymcp.ps1 -CurlRoot PATH` (or `CURL_ROOT`) selects an installation;
the application’s `.tools/curl/win-x64` installation is used when available.
The bridge uses the static MSVC runtime (`/MT`), so libcurl must match it.
To build a matching curl from source, run
`scripts/build-cymcp.ps1 -CurlSource PATH_TO_CURL_SOURCE -BuildTests`.
The source directory passed through `-CurlSource` remains an input. Generated curl
files stay in `artifacts/cymcp-curl-build` and `.tools/curl/win-x64`.
The tested Windows build uses static libcurl with system Schannel. The curl
license is included in runtime notices. Custom curl/TLS builds must also supply
their selected dependencies’ notices.

Build the integration probe with `scripts/build-cymcp.ps1 -BuildTests`, then run
`scripts/test_cymcp_access_profiles.py --app PATH --cli PATH --probe PATH`. Add
`--hub PATH_TO_CyMCPHubMcp.exe` to verify real unconfigured local port discovery
in Free and Protected. The probe uses the same source-built SDK as the bridge.

The optional embedded Code Mode, native result grep, category/documentation discovery,
CLI routing, tracing ownership and configuration examples are described in
[CyMCPSDK 0.8.0 integration](../docs/cymcp-080-integration.md).
