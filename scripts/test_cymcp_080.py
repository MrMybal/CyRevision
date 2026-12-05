"""Real CLI/MCP gateway regression using an isolated project and live local server."""
import argparse
import json
import subprocess
import tempfile
import time
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.error import HTTPError


def run(cli: Path, code_available=True):
    checks = 0

    def check(value, message):
        nonlocal checks
        if not value:
            raise AssertionError(message)
        checks += 1

    with tempfile.TemporaryDirectory(prefix="cyrevision-080-") as temporary:
        work = Path(temporary)
        project = work / "project"
        project.mkdir()
        for name in ("needle-a.txt", "needle-b.txt", "other.txt"):
            (project / name).write_text("example\n", encoding="utf-8")
        if not code_available:
            denied = subprocess.run([str(cli), "tool", "cy_tools_search", "--project", str(project), "--profile-dir", str(work / "profile"), "--code-mode"], text=True, encoding="utf-8", capture_output=True, timeout=30)
            check(denied.returncode != 0 and json.loads(denied.stdout)["error"]["code"] == "Unsupported", "compiled-out Code Mode fails explicitly")
        for code in ((False, True) if code_available else (False,)):
            endpoint = work / ("code-on.json" if code else "code-off.json")
            configuration = work / "options.json"
            configuration.write_text(json.dumps({"pageSize": 2}), encoding="utf-8")
            command = [str(cli), "serve", "--project", str(project), "--profile-dir", str(work / "profile"), "--endpoint-file", str(endpoint), "--sdk-options-file", str(configuration)]
            if not code:
                command.append("--no-code-mode")
            process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, encoding="utf-8")
            try:
                deadline = time.monotonic() + 30
                while not endpoint.exists():
                    if process.poll() is not None:
                        raise RuntimeError(process.communicate())
                    if time.monotonic() > deadline:
                        raise TimeoutError("CLI server startup")
                    time.sleep(0.1)
                descriptor = json.loads(endpoint.read_text(encoding="utf-8"))
                sequence = 0
                session = None

                def rpc(method, params):
                    nonlocal sequence, session
                    sequence += 1
                    data = {"jsonrpc": "2.0", "id": sequence, "method": method, "params": params}
                    headers = {"Content-Type": "application/json", "Accept": "application/json, text/event-stream", "MCP-Protocol-Version": "2025-11-25"}
                    if session:
                        headers["Mcp-Session-Id"] = session
                    request = Request(descriptor["url"] + "/mcp", data=json.dumps(data).encode(), headers=headers)
                    try:
                        with urlopen(request, timeout=30) as response:
                            session = response.headers.get("Mcp-Session-Id", session)
                            reply = json.load(response)
                    except HTTPError as error:
                        raise RuntimeError(error.read().decode("utf-8", errors="replace")) from error
                    if "error" in reply:
                        raise RuntimeError(reply)
                    return reply["result"]

                def tool(name, arguments):
                    result = rpc("tools/call", {"name": name, "arguments": arguments})
                    if result.get("isError"):
                        raise RuntimeError(result)
                    if "structuredContent" in result:
                        return result["structuredContent"]
                    return json.loads(result["content"][0]["text"])

                rpc("initialize", {"protocolVersion": "2025-11-25", "capabilities": {}, "clientInfo": {"name": "CyRevisionFixture", "version": "1"}})
                bootstrap = rpc("tools/list", {})
                check(len(bootstrap["tools"]) == (6 if code else 5), "compact bootstrap")
                check("project.info" not in json.dumps(bootstrap), "deferred business schemas")
                groups = tool("cy_tools_search", {"view": "categories"})
                check(groups["total_functions"] > 30 and groups["total_categories"] > 3, "category counts")
                check(len(tool("cy_tools_search", {"category": "project"})["tools"]) > 0, "category filter")
                schema = tool("cy_tools_describe", {"name": "project.info"})
                check("inputSchema" in schema, "load one schema")
                info = tool("cy_tools_call", {"name": "project.info", "arguments": {}})["value"]
                check(info["sdkVersion"] == "0.8.0", "real application SDK version")
                filtered = tool("cy_tools_call", {"name": "files.list", "arguments": {}, "grep": {"text": "needle", "limit": 1, "context_lines": 1}})
                check(len(filtered["matches"]) == 1, "first grep page")
                (project / "needle-new.txt").write_text("not in retained result", encoding="utf-8")
                matches = 1
                uri = filtered["resource"]["uri"]
                while not filtered["complete"]:
                    filtered = tool("cy_resources_grep", {"uri": uri, "text": "needle", "limit": 1, "context_lines": 1, "cursor": filtered["nextCursor"]})
                    matches += len(filtered["matches"])
                check(matches == 2, "pagination uses retained result despite filesystem changes")
                (project / "needle-new.txt").unlink()
                guides = tool("cy_tools_search", {"view": "documentation", "kind": "ai"})
                guide = next(item for item in guides["documentation"] if item["id"] == "ai-guide")
                check(guide["readable"], "application guide explicitly readable")
                check(len(tool("cy_resources_read", {"uri": guide["uri"]})["contents"]) > 0, "read guide through resource registry")
                documents = tool("cy_tools_search", {"view": "documentation"})
                check("nextCursor" in documents, "documentation pagination")
                check(tool("cy_tools_search", {"view": "documentation", "cursor": documents["nextCursor"]})["documentation"], "next documentation page")
                if code:
                    chain = tool("cy_tools_execute", {"code": "const p=(await tools.call('project.info',{})).value; const f=(await tools.call('files.list',{})).value; return {sdk:p.sdkVersion,count:f.total};"})
                    check(chain["calls"] == 2 and chain["result"] == {"sdk": "0.8.0", "count": 3}, "real two-API embedded chain")
                arguments = work / "search.json"
                arguments.write_text('{"view":"categories"}', encoding="utf-8")
                attached = subprocess.run([str(cli), "tool", "cy_tools_search", "--instance", str(endpoint), "--arguments-file", str(arguments)], text=True, encoding="utf-8", capture_output=True, timeout=30)
                check(attached.returncode == 0 and json.loads(attached.stdout)["ok"], "CLI attached gateway route")
                arguments.write_text('{"name":"missing.operation"}', encoding="utf-8")
                failed = subprocess.run([str(cli), "tool", "cy_tools_call", "--instance", str(endpoint), "--arguments-file", str(arguments)], text=True, encoding="utf-8", capture_output=True, timeout=30)
                check(failed.returncode != 0 and json.loads(failed.stdout)["error"]["code"] == "UnknownOperation", "attached tool errors preserve failure exit code")
            finally:
                process.terminate()
                try:
                    process.communicate(timeout=10)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.communicate()
    print(f"CyMCPSDK 0.8.0 CLI/MCP: {checks} checks passed, Code Mode {'off/on' if code_available else 'compiled out'}.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--cli", type=Path, required=True)
    parser.add_argument("--without-code-mode", action="store_true")
    args = parser.parse_args()
    run(args.cli.resolve(), not args.without_code_mode)
