# Native CyUI modular integration

## Dependency

The native frontend vendors CyUI 1.3.0 from commit
`1e9ed1f5fb6981fb54644184766c44a3cb93691e`, tree
`79fcea2b42efdba04afc2eb4b2bf10e9b540b0aa`.
This replaces the unmodified 1.2.0 snapshot at
`ff023e646c6a3038b3dfbfd53f6d2b4a2f5955e3`. The update was exported from an
isolated clone of the official repository; no shared CyUI checkout was changed.
No change to the CyUI repository is needed to build this application.

`native/cyui.lock.json` records the original repository, exact commit/tree,
archive digest, exported paths and every vendored file's SHA-256 digest.
The build uses the checked-in snapshot without a network fetch. Vendored files
retain their original bytes across Windows/Linux checkouts. Do not edit them.
For an intentional update, review the new upstream revision and run:

```powershell
./scripts/update-cyui-snapshot.ps1 -SourceRepository <CyUI-checkout> -Revision <full-commit>
python scripts/test_cyui_modules.py
./scripts/build-native-v2.ps1 -BuildDirectory artifacts/native-v2-modular-build
```

The updater exports committed objects, not uncommitted files or build output,
and refuses to overwrite a locally modified snapshot.
`-CyUiPath` remains an explicit development override. It bypasses snapshot
verification and must provide the same module APIs; release builds use the
default verified snapshot.

## Selected modules

| Target | Migrated responsibility |
| --- | --- |
| Core | Existing themes/fonts/widgets/layout/notifications; per-context English/French controls and quick filtering |
| Code | Source documents, shared 104-language catalogue, syntax colors, source rendering and search |
| Diff | Git patch parsing, unified/split rendering, aligned rows, scroll synchronization and inline changes |
| CodeEditor | Selectable read-only source previews and editable conflict-result drafts, native Undo/Redo/find |
| Inspector | Shared field descriptors, password/read-only/choice controls and begin/update/commit/cancel drafts |
| DocumentViews | PR descriptions/comments, AI and team transcripts, summaries, documentation and release notes |
| Images | Common texture fit/zoom/pan/inspection for asset, diff and detached image previews |
| Canvas (automatic dependency) | Image navigation and co-change/Unreal relation-graph navigation/clipping |
| Gallery | The pre-existing live palette/theme editor only; the demo is disabled |

`CYUI_MODULES` is configured before `add_subdirectory`. Application targets link
explicit module targets, never the compatibility umbrella. Audio, standalone demos,
Web/CEF and unused plot/node/timeline/viewport adapters are not built. Gallery is
explicitly retained because removing it would remove the existing live theme editor.

One host-owned `cyrevision_imgui` target builds Dear ImGui 1.92+ and is supplied
through `CYUI_IMGUI_TARGET`. Neither a second ImGui instance nor imgui_demo.cpp is
compiled. The frontend requires C++20 because it uses CodeEditor; Core remains
C++17-compatible. The Windows `pascal` macro is isolated around Code includes
in the application, without changing the shared syntax catalogue.

## Application boundaries

The old `TextDocument` parser/lexer and custom `TextViewer` drawing implementation
were removed. `TextViewer` is now a small adapter around `CodeDocument`,
`DiffDocument`, `codeViewer` and `diffViewer`. It retains repository metadata,
copy/detach controls, bounded-preview notices and the application's previous
case-insensitive Enter/Shift+Enter/previous-match/hunk navigation. CyUI's built-in
Find-next button is case-sensitive; the host navigation supplements that public
API without copying the renderer.

The host's historical scoped-font fit for the 1.2 fixed-width diff gutter is
retained. CyUI 1.3 now measures its own gutters and provides text zoom; removing
the old host typography adaptation can be reviewed separately.

`SourceEditor` delegates editing to CodeEditor and translates UTF-8 glyph
positions back to the managed API's UTF-16 offsets, retaining CRLF and surrogate
pairs. A new document identity resets local Undo even for identical text.
Polling/echoing an unchanged document does not reset Undo.

CyRevision still owns all Git/review/conflict actions, authorization, file IO,
texture decoding/lifetimes, project services, history, validation and persistence.
CyUI 1.3 extends `PropertyValue` with composite types. The application adapter
continues to accept only its existing bool/string fields, including string-backed
numeric settings, rather than serializing new composite types into the IPC API.
Inspector previews never invoke a setter. A committed proposal invokes exactly
one setter; cancellation invokes none. External revisions cancel stale drafts.
Conflict text remains a draft until applied or used by an action. A subsequent
conflict action carries its draft in the same validated engine request, avoiding
an action on stale server text. Writing/staging still requires confirmation.

Documents return links to the host. Only HTTP/HTTPS navigation without embedded
credentials is accepted, and it requires confirmation before opening the browser.
Source, messages, paths, logs and identifiers are not translated. The language
choice is stored with native window/theme preferences; existing Classic/backend
labels outside the migrated controls retain their current localization coverage.

Each detached view owns its module view state. States are released on close and
reset when the active project changes. Message transcripts retain server paging
(50 messages per page, bounded message transfer) and raw/detail/attachment views.

## Deliberately retained special-purpose views

- The CI log table retains server paging, complete log access, separate Source
  and line-number columns, movable/resizable columns, and Error/Warning filters.
  Diagnostics' bounded generic log list does not supply that contract; replacing
  it would truncate logs or lose those interactions. No Diagnostics dependency
  is selected for this table.
- The project file tree/table retains paged filesystem queries, multiselection,
  Git/LFS/Sync history actions and domain-specific columns. Assets' in-memory
  browser does not provide this paged column/tree contract. No second asset
  registry or UI library is copied into the application.
- Commit-lane layout, authors/references, co-change layout and graph-to-history
  actions remain repository-specific. Relation-graph navigation now uses Canvas;
  no editable node/curve/timeline model is introduced for a read-only Git graph.
- Settings with custom browse/apply/cache-purge/shortcut capture behavior remain
  host forms using Core. Generic model field descriptors and the advanced
  Inspector share the Inspector adapter.
- No browser is embedded in these views. DocumentViews uses the bundled
  CommonMark/GFM parser and native renderer, without executing HTML or scripts.
  No CEF runtime is added. The Unreal plugin uses its
  existing engine UI, not CyUI; this migration does not rebuild its DLLs or
  introduce an Unreal CyUI module.

CyUI 1.3 additions that could replace host code are intentionally left for a
separate adoption decision: `CodeEditor::setText(text, resetHistory)` can replace
the direct native history reset; `PagedCodeEditor` could serve larger source
previews; `TranscriptSource` and `messageComposer` could replace more of the host
chat paging/input adapters; `imageCompare` could consolidate image comparison.
Their host I/O, undo, validation and paging contracts must be reviewed first.
Transcript rows are marked non-editable (`own=false`) because this adapter has
no message edit/delete contract. CyUI 1.3 still draws a Reply action without a
capability switch; its returned request is not connected to a host command.
Existing sending, copy, links, attachments and server paging remain host-owned.

## Verification

```powershell
./scripts/build-native-v2.ps1 -BuildDirectory artifacts/native-v2-modular-build
python scripts/test_cyui_modules.py --build-dir artifacts/native-v2-modular-build
dotnet test tests/CyRevision.Core.Tests/CyRevision.Core.Tests.csproj -c Release
python scripts/test_native_text_preview.py --kind json --themes mid-grey
python scripts/test_native_text_preview.py --kind ini --side-by-side
python scripts/test_native_text_preview.py --kind ini --themes light-grey --comfortable --locale fr
python scripts/test_native_backend.py --capture-native artifacts/native-v2/CyRevision.Native.exe
python scripts/test_native_conflict_editor.py
```

Native tests cover project/navigation/detached-window behavior, fixed loading
layout, shared diff models, bounded long lines, case-insensitive host search,
Unicode selection, editor transactions/Undo/Redo, Inspector cancellation and
single commit, language changes during editing, document rendering in five
themes and both densities, and DPI adaptation. Real captures use isolated
repositories/profiles rather than the user's projects. The native renderer is
Windows/D3D11-only, as before. Classic Avalonia Windows/Linux/macOS code paths
are preserved; Linux/macOS execution is not claimed by a Windows test run.

`NativeTextDocument` compiles against the same CyUI targets as the frontend and
asserts `CYUI_VERSION == "1.3.0"` and `CYUI_VERSION_NUM == 10300`. It also checks
the new Verse, Zig and ZON path mappings and existing Unicode/Undo contracts.
`test_cyui_modules.py --build-dir` verifies the effective `CYUI_ROOT`, snapshot
hashes, module selection and disabled upstream demos/tests. Text preview tests
accept `--app` and `--output-dir` to verify an isolated build explicitly.

Packages install the CyUI, Dear ImGui, ImGuiColorTextEdit, Lexilla, Scintilla and
SciTE-property, MD4C and JetBrains Mono licenses plus the shared third-party notice. No CEF, audio runtime
or new engine binary is distributed by this integration.

## 1.3.0 migration validation (2026-11-27, Windows x64)

The Release build in `artifacts/cyui-130-build` uses the verified vendored
snapshot. `artifacts/cyui-130/CyRevision.Native.exe` is the resulting frontend,
beside the existing 0.1.37 managed engine/CLI; the latter were not republished.
Both version macros are checked by the compiled text adapter test. All three
application CTests passed (UI input, tray lifecycle, text/editor adapter).
Snapshot hashes, effective CMake root and selective targets passed verification.
An isolated updater fixture confirmed that local patches are preserved by
refusal and abbreviated commit references are rejected.

Real engine/frontend checks passed using temporary repositories and profiles:
Git status/history/comparisons, rapid selections, project switching/cancellation,
detached windows and tray hide/restore/confirmed shutdown. Seven text-preview
captures passed: split INI in all five themes, unified INI in French/comfortable
density, and a bounded large JSON preview. The SDK/CLI scenario passed actual
confirmed writes, progressive chat updates, cancellation, permission revocation
and native workspace rendering against a local model fixture.

The logs are `artifacts/cyui-130-final-build.log`,
`artifacts/cyui-130-preview-tests.log`, `artifacts/cyui-130-chat-test.log` and
`artifacts/cyui-130-backend-verified-test.log`. The first multi-window BMP was
truncated; a repeat passed and its full BMP/PNG was decoded and visually checked.
No Linux/macOS runtime, public model provider, installer rebuild, CI or push was
performed for this dependency migration.

Application-owned changes are limited to:

| Files | Purpose |
| --- | --- |
| `native/cyui.lock.json`, `native/vendor/CyUI/` | Exact upstream snapshot and provenance |
| `native/CyRevision.Native/CMakeLists.txt` | Disable new standalone demos; distribute font/parser licenses |
| `native/CyRevision.Native/NativeWidgets.cpp` | Preserve bool/string Inspector IPC with the expanded value variant |
| `native/CyRevision.Native/DocumentViews.cpp` | Keep transcript rows non-editable by the renderer |
| `native/CyRevision.Native/tests/TextDocumentTests.cpp` | Compiled version and new language mapping checks |
| `scripts/update-cyui-snapshot.ps1` | Default exact revision and preservation guard |
| `scripts/test_cyui_modules.py`, `scripts/test_native_text_preview.py` | Verify effective dependency and explicitly selected application output |
| `native/README.md`, `native/Licenses/CyUI-Source.md`, this guide | Version, licensing, adoption boundaries and validation record |
