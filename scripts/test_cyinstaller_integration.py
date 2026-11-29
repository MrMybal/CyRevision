"""Real CyRevision payload + real GitHub-mode CyInstaller setups, isolated via CYI_SANDBOX.

The test never touches a personal installation or publishes a release. No signing key is used. Version NEXT is a local acceptance candidate only.
"""
import argparse
import ctypes
from ctypes import wintypes
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
from test_cymcp_integration import ROOT, JsonProcess


def close_owned_update_window(launcher):
    class Entry(ctypes.Structure):
        _fields_ = [("size", wintypes.DWORD), ("usage", wintypes.DWORD), ("pid", wintypes.DWORD),
                    ("heap", ctypes.c_size_t), ("module", wintypes.DWORD), ("threads", wintypes.DWORD),
                    ("parent", wintypes.DWORD), ("priority", wintypes.LONG), ("flags", wintypes.DWORD), ("name", wintypes.WCHAR * 260)]
    kernel = ctypes.WinDLL("kernel32", use_last_error=True); user = ctypes.WinDLL("user32", use_last_error=True)
    kernel.CreateToolhelp32Snapshot.argtypes = [wintypes.DWORD, wintypes.DWORD]; kernel.CreateToolhelp32Snapshot.restype = wintypes.HANDLE
    kernel.Process32FirstW.argtypes = [wintypes.HANDLE, ctypes.POINTER(Entry)]; kernel.Process32NextW.argtypes = kernel.Process32FirstW.argtypes
    kernel.CloseHandle.argtypes = [wintypes.HANDLE]
    snapshot = kernel.CreateToolhelp32Snapshot(2, 0); entry = Entry(); entry.size = ctypes.sizeof(entry)
    parents = []
    try:
        valid = kernel.Process32FirstW(snapshot, ctypes.byref(entry))
        while valid:
            if entry.name.lower() == "cyinstall-ui.exe": parents.append((entry.pid, entry.parent))
            valid = kernel.Process32NextW(snapshot, ctypes.byref(entry))
    finally: kernel.CloseHandle(snapshot)
    family = {launcher}
    for _ in range(len(parents) + 1):
        for pid, parent in parents:
            if parent in family: family.add(pid)
    callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    user.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
    user.EnumWindows.argtypes = [callback_type, wintypes.LPARAM]
    closed = []
    @callback_type
    def visit(window, _):
        pid = wintypes.DWORD(); user.GetWindowThreadProcessId(window, ctypes.byref(pid))
        if pid.value in family:
            user.PostMessageW(window, 0x10, 0, 0); closed.append(pid.value)
        return True
    user.EnumWindows(visit, 0)
    return bool(closed)


def run(base, candidate, engine, next_version, prepared=None):
    root = ROOT / "artifacts" / ("cyi-accept-" + str(time.time_ns()))
    root.mkdir(parents=True)
    environment = dict(os.environ, CYI_SANDBOX=str(root / "sandbox"), CYI_RELEASES_DIR=str(root / "releases"))
    sandbox = Path(environment["CYI_SANDBOX"])
    repository = root / "releases/MrMybal/CyRevision"
    current = json.loads((base / "update.json").read_text())["version"]
    count = 0

    def check(condition, message):
        nonlocal count
        assert condition, message
        count += 1; print("PASS " + message, flush=True)

    def command(executable, *arguments, expected=(0,), timeout=900, json_output=True):
        result = subprocess.run([str(executable), *(["--json"] if json_output else []), *map(str, arguments)], env=environment,
                                capture_output=True, text=True, encoding="utf-8", timeout=timeout,
                                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        events = []
        for line in result.stdout.splitlines():
            try: events.append(json.loads(line))
            except json.JSONDecodeError: pass
        final = next((value for value in reversed(events) if value.get("type") in ("result", "error")), {})
        if expected is not None:
            assert result.returncode in expected, (arguments[:2], result.returncode, final, result.stderr[-1000:])
        return result.returncode, final

    def stage(source, version):
        target = repository / ("v" + version)
        shutil.copytree(source, target)
        return target

    installed = sandbox / "LocalAppData/Programs/CyRevision-CyInstaller"
    profile = root / "application-profile"
    config = sandbox / "AppData/CyRevision"
    data = sandbox / "LocalAppData/CyRevision"
    projects = root / "user-projects/project"
    old = root / "old-installation"
    for folder in (config, data, projects, old, profile / "config", profile / "data"):
        folder.mkdir(parents=True, exist_ok=True)
    (config / "projects.json").write_text("[]")
    (data / "preserved.txt").write_text("existing backup and histories fixture")
    (projects / "notes.txt").write_text("personal project fixture")
    (old / "old-program.txt").write_text("legacy program stays separate")
    (profile / "config/preferences-fixture.json").write_text('{"theme":"mid-grey","accessProfile":"protected_access"}')
    backup = root / "external-backup"; shutil.copytree(config, backup / "config"); shutil.copytree(data, backup / "data")
    (root / "restore-proof").mkdir(); shutil.copytree(backup / "config", root / "restore-proof/config")
    check((root / "restore-proof/config/projects.json").read_bytes() == (config / "projects.json").read_bytes(), "external data backup can be restored before migration")

    stage(base, current)
    changelog = root / "acceptance-CHANGELOG.md"
    changelog.write_text(f"# Changelog\n\n## [{next_version}] - 2026-11-26\n<!-- cyinstaller: severity=recommended -->\n\n- Local acceptance candidate for the CyRevision CyInstaller integration.\n\n## [{current}] - 2026-11-26\n\n- Initial managed installation.\n")
    output = root / "candidate-release"
    if prepared is not None:
        shutil.copytree(prepared, output)
        assert json.loads((output / "update.json").read_text())["version"] == next_version
    else:
        command(engine, "release", "--manifest", ROOT / ".cyinstaller/cyinstaller.json", "--changelog", changelog,
                "--app-dir", candidate, "--version", next_version, "--out", output,
                "--previous", base / "update.json", timeout=600)
    check(not (output / "update.json.sig").exists() and json.loads((output / "cyinstaller.json").read_text())["signing"] == {"mode":"github"}, "second application version uses explicit GitHub verification without a signature")

    setup = next(base.glob("*-setup.exe"))
    occupied = root / "occupied-destination"; occupied.mkdir(); (occupied / "keep.txt").write_text("untouched")
    code, _ = command(setup, "--silent", "--dir", occupied, "--log", root / "occupied-setup.log", expected=None, json_output=False)
    check(code != 0 and (occupied / "keep.txt").read_text() == "untouched" and any(word in (root / "occupied-setup.log").read_text(errors="replace").lower() for word in ("empty", "vide")), "first setup refuses a nonempty destination without changing its files")
    command(setup, "--silent", "--dir", installed, "--log", root / "first-setup.log", json_output=False)
    cli = installed / "_cyinstall/cyinstall.exe"
    check(cli.is_file() and (installed / "_cyinstall/cyinstall-ui.exe").is_file() and
          json.loads((installed / "_cyinstall/app-install.json").read_text())["app_id"] == "mrmybal.cyrevision",
          "real offline setup installs the complete application, engine and managed registration")
    command(cli, "verify")
    check(True, "engine verifies the actual installed payload")
    check((old / "old-program.txt").exists() and (config / "projects.json").read_text() == "[]", "first migration keeps legacy program and existing configuration separate")
    code, _ = command(setup, "--silent", expected=None, json_output=False)
    check(code == 18, "repeated setup recognizes the managed installation without replaying migration")

    # Real headless desktop, same view model as both frontends, private test profile.
    process_environment = {name: os.environ.get(name) for name in ("CYI_SANDBOX", "CYI_RELEASES_DIR")}
    os.environ.update({name: environment[name] for name in process_environment})
    backend = JsonProcess([str(installed / "CyRevision.Desktop.exe"), "--native-backend", "--profile-dir", str(profile)])
    sequence = 0
    def request(action, **values):
        nonlocal sequence
        sequence += 1; number = sequence
        backend.send(dict(id=number, command=action, **values))
        while True:
            response = backend.receive(60)
            if response.get("id") == number:
                assert response.get("ok"), response
                return response.get("result")
    def state(): return request("state", workspace="help", fields=["CurrentApplicationVersion", "LatestApplicationVersion", "HasUpdateAvailable", "HasUpdateCheckFailed", "IsCheckingForUpdates", "UpdateStatus"])
    try:
        deadline = time.monotonic() + 60
        while time.monotonic() < deadline:
            snapshot = state()
            if snapshot["ready"] and not snapshot["busy"] and not snapshot["fields"]["IsCheckingForUpdates"]["value"]: break
            time.sleep(.1)
        else: raise AssertionError("Managed application failed to initialize")
        check(snapshot["fields"]["CurrentApplicationVersion"]["value"] == current, "installed application initializes and displays its managed release version")
        newer = stage(output, next_version)
        manifest_file = newer / "cyinstaller.json"; valid_manifest = manifest_file.read_bytes()
        manifest_file.write_text("{}")
        code, error = command(cli, "update", "--download-only", expected=None)
        check(code not in (0, 102) and error.get("message"), "engine rejects a manifest whose bytes fail the published SHA-256")
        manifest_file.write_bytes(valid_manifest)
        request("updates.check")
        snapshot = state()
        check(snapshot["fields"]["HasUpdateAvailable"]["value"] and snapshot["fields"]["LatestApplicationVersion"]["value"] == next_version,
              "manual application check bypasses automatic interval and receives the real engine result")
        ui = subprocess.Popen([str(installed / "_cyinstall/cyinstall-ui.exe"), "update", "ui", "--wait-pid", str(backend.process.pid)], env=environment)
        ui.wait(timeout=25)  # Windows launcher exits after handing off to its relocated UI.
        check(ui.returncode == 0 and backend.process.poll() is None, "opening the actual updater and its relocation keeps CyRevision running")
        request("updates.windowStarted", processId=ui.pid)
        request("updates.check"); snapshot = state()
        check(snapshot["fields"]["HasUpdateCheckFailed"]["value"] and "already open" in snapshot["fields"]["UpdateStatus"]["value"],
              "the adapter tracks the relocated UI and prevents a concurrent check")
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            close_owned_update_window(ui.pid)
            time.sleep(.3)
            request("updates.check"); snapshot = state()
            if not snapshot["fields"]["HasUpdateCheckFailed"]["value"]: break
        check(not snapshot["fields"]["HasUpdateCheckFailed"]["value"] and backend.process.poll() is None,
              "closing the update offer leaves CyRevision usable and allows later checks")
        payload = next(newer.glob(f"CyRevision-{next_version}-win-x64.zip"))
        # The offer may already have staged a verified payload. Exercise a fresh
        # download instead of accepting that legitimate, unchanged cache entry.
        for cached in sandbox.rglob(payload.name):
            if cached.is_file() and cached.resolve().is_relative_to(sandbox.resolve()):
                cached.unlink()
        payload.write_bytes(b"invalid payload")
        code, _ = command(cli, "update", "--download-only", expected=None)
        check(code not in (0, 102), "engine refuses a payload with an invalid SHA-256")
        shutil.copyfile(output / payload.name, payload)
        command(cli, "update", "--download-only", expected=(102,))
        check(True, "engine downloads and verifies the real new application payload")
        code, _ = command(cli, "update", "--apply", expected=None, timeout=100)
        check(code != 0 and backend.process.poll() is None, "application still running prevents replacement and is never forcibly terminated")
    finally:
        if "ui" in locals():
            try: close_owned_update_window(ui.pid)
            except OSError: pass
        try: request("shutdown")
        except Exception: pass
        backend.close()
        for name, previous in process_environment.items():
            if previous is None: os.environ.pop(name, None)
            else: os.environ[name] = previous

    capture = root / "relaunched-version.bmp"
    arguments = subprocess.list2cmdline(["--profile-dir", str(profile), "--capture", str(capture)])
    command(cli, "update", "--apply", "--relaunch", "--relaunch-args", arguments, timeout=900)
    deadline = time.monotonic() + 65
    while time.monotonic() < deadline and not capture.exists(): time.sleep(.2)
    check(capture.exists(), "engine applies the update and relaunches the real native application")
    # Capture exit includes shutdown and native preferences persistence.
    time.sleep(2)
    receipt = sandbox / "LocalAppData/CyInstaller/apps/mrmybal.cyrevision/receipt.json"
    check(json.loads(receipt.read_text())["version"] == next_version, "managed receipt records the new version")
    logs = "\n".join(p.read_text(errors="replace") for p in (profile / "data").rglob("*.jsonl"))
    check("--cy-updated-from " + current in logs, "real application receives the previous-version relaunch argument")
    command(cli, "startup")
    _, status = command(cli, "confirm")
    check(status.get("status") == "ok", "healthy application already confirmed its own startup")
    command(cli, "rollback", timeout=900)
    check(json.loads(receipt.read_text())["version"] == current, "engine restores the previous complete application version")

    command(cli, "update", "--apply", timeout=900)
    code = 0
    for _ in range(4): code, _ = command(cli, "startup", expected=(0, 103))
    check(code == 103, "repeated unconfirmed starts produce the real rollback-suggested code 103")
    old_environment = {name: os.environ.get(name) for name in ("CYI_SANDBOX", "CYI_RELEASES_DIR")}
    os.environ.update({name: environment[name] for name in old_environment})
    recovery_backend = JsonProcess([str(installed / "CyRevision.Desktop.exe"), "--native-backend", "--profile-dir", str(profile)])
    try:
        response = recovery_backend.receive(60)
        plan = response.get("result", {}).get("cyInstallerWindowPlan", {})
        check(response.get("ok") and plan.get("exitForRecovery") and plan.get("parentProcessId") == recovery_backend.process.pid,
              "real application relays startup code 103 to the installed recovery window before loading projects")
    finally:
        recovery_backend.close()
        for name, previous in old_environment.items():
            if previous is None: os.environ.pop(name, None)
            else: os.environ[name] = previous
    command(cli, "rollback", timeout=900)
    check((config / "projects.json").read_text() == "[]" and (data / "preserved.txt").read_text() == "existing backup and histories fixture" and
          (projects / "notes.txt").read_text() == "personal project fixture" and 'protected_access' in (profile / "config/preferences-fixture.json").read_text(),
          "configuration, selected access profile, histories and personal projects survive install/update/rollback")
    command(cli, "uninstall", "--clean", "--keep", "config,data", "--yes", timeout=900)
    check(not receipt.exists() and (config / "projects.json").exists() and (data / "preserved.txt").exists() and (projects / "notes.txt").exists(),
          "managed uninstall preserves selected configuration/data and external user projects")
    (root / "validation.json").write_text(json.dumps(dict(checks=count, initial=current, candidate=next_version, sandbox=str(sandbox)), indent=2))
    print(f"{count} real CyInstaller integration checks passed. Artifacts: {root}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--release", type=Path, required=True)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--engine", type=Path, default=ROOT / ".tools/cyinstaller-0.1.0/cyinstall-win-x64/cyinstall.exe")
    parser.add_argument("--next-version", default="0.1.39")
    parser.add_argument("--prepared-release", type=Path, help="Reuse an already packaged local acceptance candidate")
    args = parser.parse_args()
    run(args.release.resolve(), args.candidate.resolve(), args.engine.resolve(), args.next_version, args.prepared_release.resolve() if args.prepared_release else None)
