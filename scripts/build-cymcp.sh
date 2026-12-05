#!/usr/bin/env bash
set -euo pipefail
repo_root="$(cd "$(dirname "$0")/.." && pwd)"
python3 "$repo_root/scripts/verify-cymcp-snapshot.py"
case "$(uname -s)" in Linux) platform=linux ;; Darwin) platform=osx ;; *) echo 'Use build-cymcp.ps1 on Windows.' >&2; exit 2 ;; esac
case "$(uname -m)" in x86_64) architecture=x64 ;; aarch64|arm64) architecture=arm64 ;; *) echo 'Unsupported native architecture.' >&2; exit 2 ;; esac
rid="$platform-$architecture"
if [[ "${1:-$rid}" != "$rid" ]]; then echo 'Run the SDK build on its target architecture, or supply a prebuilt CyMcpNativeRuntimeDirectory.' >&2; exit 2; fi
build_dir="${CYMCP_BUILD_DIRECTORY:-$repo_root/artifacts/cymcp-build/$rid}"
destination="${CYMCP_DESTINATION:-$repo_root/artifacts/cymcp/$rid}"
configure=(-DCMAKE_BUILD_TYPE=Release "-DCYMCP_BUILD_CODE_MODE=${CYMCP_BUILD_CODE_MODE:-ON}" "-DCYMCP_ENABLE_INSIGHT=${CYMCP_ENABLE_INSIGHT:-OFF}" "-DCYREVISION_CYMCP_BUILD_TESTS=${CYMCP_BUILD_TESTS:-OFF}")
if [[ -n "${CYMCP_QUICKJS_SOURCE_DIR:-}" ]]; then configure+=("-DCYMCP_QUICKJS_SOURCE_DIR=$CYMCP_QUICKJS_SOURCE_DIR"); fi
if [[ -n "${CYMCP_INSIGHT_SOURCE_DIR:-}" ]]; then configure+=("-DFETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB=$CYMCP_INSIGHT_SOURCE_DIR"); fi
cmake -S "$repo_root/native/CyRevision.CyMcp" -B "$build_dir" "${configure[@]}"
cmake --build "$build_dir" --config Release --parallel 4
cmake --install "$build_dir" --config Release --prefix "$destination" --component CyRevisionCyMcp
if [[ "${CYMCP_BUILD_TESTS:-OFF}" == ON ]]; then ctest --test-dir "$build_dir" -C Release --output-on-failure --parallel 4; fi
