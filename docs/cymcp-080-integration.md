# CyMCPSDK 0.8.0 integration

CyRevision builds the source snapshot pinned in `native/cymcp.lock.json`, revision
`721df76c33e49d7d7b05bb55dc388e2b2207184b`. It includes the upstream HTTP idle-timeout
fix for parallel load. The application registry, schemas, access profiles,
confirmation callbacks, cancellation and ownership of services remain authoritative.

## Runtime configuration

The assistant's **MCP and optimizations** controls select **Embedded Code Mode**,
**Documentation on demand** and **CyInsight application trace**. Restart the SDK
runtime after changing these options. Code Mode and documentation are enabled by default; CyInsight tracing is disabled.

The CLI accepts `--code-mode`, `--documentation`, `--insight` and
`--sdk-options-file PATH`. Use `--no-code-mode` or `--no-documentation` to disable them. Explicit CLI flags override corresponding file settings.
Access profile selection remains separate from the SDK options file.
To expose the original operation schemas directly, use `--full-discovery
--no-code-mode --no-documentation`; otherwise the enabled gateways retain discovery.

```json
{
  "compactDiscovery": true,
  "codeMode": true,
  "documentationEnabled": true,
  "pageSize": 20,
  "inlineBytes": 16384,
  "chunkBytes": 32768,
  "resultTtlMs": 300000,
  "memoryBytes": 67108864,
  "diskSpool": false,
  "diskBytes": 1073741824,
  "insight": false
}
```

`documentation` can supply a host-selected array instead of the default entries.
An empty array disables the index. Entries require `id`, `title`, `uri`; optional
fields are `kind` (`ai`/`app`), `format`, `mimeType`, `description`, `language`,
`version` and `resourcePath`. Formats are labels, including `cydoc`, `markdown`,
`html`, `pdf`, `openapi` and custom formats. Encode file URLs properly. Links are
never fetched. `resourcePath` explicitly registers a local text file selected by the
host, up to 16 MiB, with policy-controlled reads. Its size is inspected at startup;
its body is opened on first read and retained as an immutable snapshot. Restart
the runtime to use a changed document. Configuration files are host inputs and
must not be populated from agent-supplied paths.

Default documentation contains the automation AI guide, the documentation authoring
sidecar, English/French CyDoc links and separately registered English/French full
manual text. The CLI and desktop distribute these files in `Documentation/`.
The index reports `readable:true` only for registered authorized resources.

## Agent examples

Five tools are advertised, six when Code Mode is active. The bootstrap includes
neither business schemas nor documentation links/bodies. Search full operation
names and descriptions, then load only the schema needed:

```json
{"name":"cy_tools_search","arguments":{"view":"categories"}}
{"name":"cy_tools_search","arguments":{"category":"git","query":"status"}}
{"name":"cy_tools_describe","arguments":{"name":"git.status"}}
{"name":"cy_tools_call","arguments":{"name":"git.status","arguments":{}}}
```

Categories use the first dotted prefix (`app`, `project`, `git`, `files`, `file`,
`code`, `backup`, `resources`, `remote`). Existing business operation names are
preserved. Explicitly allowed external tools now use `remote.<opaque hash>`;
their original server/tool names and descriptions remain searchable. Rediscover
their returned names instead of persisting an older `remote_...` alias. External
MCP results retain their MCP envelope and the bridge's envelope schema.

```json
{"name":"cy_tools_call","arguments":{"name":"git.status","arguments":{},"grep":{"text":"modified","ignore_case":true,"limit":2,"context_lines":1}}}
{"name":"cy_resources_grep","arguments":{"uri":"URI_FROM_resource.uri","text":"modified","ignore_case":true,"limit":2,"context_lines":1,"cursor":"CURSOR_FROM_nextCursor"}}
{"name":"cy_tools_search","arguments":{"view":"documentation","kind":"ai"}}
{"name":"cy_resources_read","arguments":{"uri":"cyrevision://documentation/ai-guide"}}
```

Copy returned URIs/cursors exactly. Continue with the same search options until
`complete:true`. Matching is literal, case folding is ASCII, `limit` is 1–100,
and context is 0–5 lines. The SDK filters before transmission to the agent or VM;
it launches no grep/ripgrep executable. `code.search` remains the separate existing
project file-search service. A retained result is private, bounded and temporary.
`ResultFilterFailed` can occur after an operation completed: never retry a write
automatically. Follow resource manifests and chunks for full reads.

With Code Mode enabled:

```json
{"name":"cy_tools_execute","arguments":{"code":"const project = (await tools.call('project.info', {})).value; const status = (await tools.call('git.status', {})).value; return {root: project.root, status};"}}
```

The body is an async function. Native calls run sequentially on one worker, which
preserves the application's UI/business handler contract. SDK VM defaults apply:
64 MiB memory, 256 KiB stack, 5 seconds active execution, 1 MiB source, 16 MiB JSON
transfers and 64 pending calls. Native handlers still cancel cooperatively.
No Node.js, shell, child process, `require`, filesystem/network/environment APIs
or JavaScript runtime DLL are used. Failed scripts do not roll back or replay
completed operations. Without Code Mode, use `cy_tools_call` and the resource tools.

Use the local CLI `tool NAME --arguments-file FILE --project PATH` for gateway
calls, or `tool NAME --arguments-file FILE --instance URL_OR_DESCRIPTOR` for a
running application. Standalone CLI processes do not share retained handles;
use persistent MCP/serve sessions to paginate or read a previous result.

## CLI providers

Codex `app-server` and tool-capable API adapters receive gateway tools directly.
Codex-exec, Claude Code and ACP agents do not accept directly attached host tools.
They use native MCP. The desktop supplies MCP settings only to the Claude Code
and supported ACP adapters, after Start local MCP. Other CLI adapters use their
own native MCP configuration. There is no automatic transport fallback.

CLI chat accepts `--provider-settings-file FILE` for the SDK adapter's native
settings, including Claude Code's `mcp_servers` object or ACP's `mcp_servers`
array. Configure their endpoint as the running application's `/mcp`, with the
selected access profile's credentials. Never commit tokens or instance descriptors.

## Build options and tracing

Windows needs CMake 3.24+, C++20, a C11-capable MSVC and matching `/MT` libcurl.

```powershell
./scripts/build-cymcp.ps1 -BuildTests -QuickJsSource PATH_TO_QUICKJS
./scripts/build-cymcp.ps1 -BuildTests -WithoutCodeMode -BuildDirectory artifacts/cymcp-off -Destination artifacts/cymcp-runtime-off
./scripts/build-cymcp.ps1 -BuildTests -Insight -QuickJsSource PATH_TO_QUICKJS
```

`-CurlRoot`, `-CurlSource`, `-QuickJsSource` and `-CyInsightSource` select local
dependencies. Otherwise the SDK fetches pinned QuickJS-NG 0.18.0
(`d7215b0ad3fc2c562e8317fd9bca058fd4863804`) and, only for tracing, shared
CyInsightLib 0.1.1 (`bc844721f2c1be0d037cc506be4f7d0d921329a4`).
MIT notices and enabled shared runtime dependencies are included in the application
component. QuickJS is statically linked. `CYMCP_BUILD_CODE_MODE=OFF` needs no JS
dependency. Enabling `codeMode` in such a binary produces an explicit Unsupported
error. `CYMCP_ENABLE_INSIGHT=OFF` needs neither CyInsight headers nor its DLL.

Linux/macOS use `scripts/build-cymcp.sh` on the target architecture. Environment
options: `CYMCP_BUILD_CODE_MODE=ON|OFF`, `CYMCP_ENABLE_INSIGHT=ON|OFF`,
`CYMCP_BUILD_TESTS=ON|OFF`, `CYMCP_QUICKJS_SOURCE_DIR`,
`CYMCP_INSIGHT_SOURCE_DIR`, `CYMCP_BUILD_DIRECTORY`, `CYMCP_DESTINATION`.
Both build scripts run CTest with four parallel tests when tests are enabled.

With tracing compiled and selected, the managed application starts one shared
session in its private automation directory (`application.cytrace`). Every native
runtime shares it; the final runtime owner stops it after native workers/services
are destroyed. No DLL static or SDK library creates a session. Scope names are
static; arguments, scripts, links, prompts and results are excluded from captures.
Captures are application-private diagnostic artifacts and are never agent resources.

There is no Android application target in CyRevision. The portable SDK Core and
CodeMode modules use the same sources on Android; process/HTTP/AI desktop modules
are excluded from the Android validation build. Run
`scripts/test-cymcp-android.ps1 -Ndk PATH -QuickJsSource PATH -Adb PATH`, optionally
`-WithoutCodeMode`, with an authorized ARM64 device. This validates portable SDK
capabilities, not a desktop bridge or Android GUI port.
