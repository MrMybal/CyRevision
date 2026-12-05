# CyRevision 0.1.39 Alpha

CyMCPSDK 0.8.0 now powers the shared assistant, CLI and MCP registry. Embedded
Code Mode and the documentation index are enabled by default. Agents can discover
API categories, load only required schemas, chain operations in the application
and filter retained results with native grep, context and pagination.

The AI guide and English/French manual text are readable MCP resources. Documents
are opened only on demand. Code Mode uses statically embedded QuickJS-NG; optional
CyInsight traces share an application-owned session with static labels.

Use `--no-code-mode` or `--no-documentation` to disable these features in the CLI,
or the assistant's MCP and optimizations controls followed by Restart SDK runtime.
Access profiles, grants, confirmations, cancellation and resource ownership remain
in effect. See the [integration guide](cymcp-080-integration.md).

Windows x64 and Linux x64 packages are built locally. The existing alpha status,
platform limitations and GitHub/HTTPS plus SHA-256 update verification still apply.
