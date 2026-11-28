"""Verify GitHub-mode CyInstaller metadata, embedded setups and the decompressed app.

Setup resources are read as PE data; the installer is never executed by this audit.
"""
import argparse
import ctypes
from ctypes import wintypes
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import sys
import zipfile

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("release_privacy", ROOT / "scripts/audit-release-privacy.py")
privacy = importlib.util.module_from_spec(spec); spec.loader.exec_module(privacy)


def digest(data): return hashlib.sha256(data).hexdigest()

def setup_resources(path):
    if sys.platform != "win32": raise ValueError("Windows is required to inspect a PE setup")
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.LoadLibraryExW.argtypes = [wintypes.LPCWSTR, wintypes.HANDLE, wintypes.DWORD]
    kernel.LoadLibraryExW.restype = wintypes.HMODULE
    kernel.FindResourceW.argtypes = [wintypes.HMODULE, wintypes.LPCWSTR, ctypes.c_void_p]
    kernel.FindResourceW.restype = wintypes.HANDLE
    kernel.LoadResource.argtypes = [wintypes.HMODULE, wintypes.HANDLE]; kernel.LoadResource.restype = wintypes.HANDLE
    kernel.LockResource.argtypes = [wintypes.HANDLE]; kernel.LockResource.restype = ctypes.c_void_p
    kernel.SizeofResource.argtypes = [wintypes.HMODULE, wintypes.HANDLE]; kernel.SizeofResource.restype = wintypes.DWORD
    kernel.FreeLibrary.argtypes = [wintypes.HMODULE]
    module = kernel.LoadLibraryExW(str(path.resolve()), None, 0x22)  # data/image resources only
    if not module: raise OSError("Cannot open setup resources")
    try:
        result = {}
        for name in ("CYI_SETUP", "CYI_MANIFEST", "CYI_PAYLOAD", "CYI_ENGINE_CLI", "CYI_ENGINE_UI"):
            resource = kernel.FindResourceW(module, name, ctypes.c_void_p(10))
            if not resource: continue
            size = kernel.SizeofResource(module, resource)
            if not size or size > privacy.MAX_MEMBER: raise ValueError("Invalid setup resource size")
            handle = kernel.LoadResource(module, resource); address = kernel.LockResource(handle)
            if not address: raise ValueError("Unreadable setup resource")
            result[name] = ctypes.string_at(address, size)
        return result
    finally: kernel.FreeLibrary(module)


def linux_setup_resources(path, lock):
    data = path.read_bytes()
    if data[:4] != b'\x7fELF' or data[-8:] != b'CYISETUP':
        raise ValueError('Invalid Linux setup format')
    size = int.from_bytes(data[-16:-8], 'little')
    if not 0 < size < len(data) - 16:
        raise ValueError('Invalid appended setup archive size')
    prefix = data[:-16-size]
    if digest(prefix) != lock['files']['cyinstall']:
        raise ValueError('Linux setup wrapper differs from the trusted engine')
    with zipfile.ZipFile(io.BytesIO(data[-16-size:-16])) as archive:
        names = archive.namelist()
        if len(names) != len(set(names)):
            raise ValueError('Duplicate setup entries')
        for entry in archive.infolist():
            privacy.safe_name(entry.filename)
            if entry.file_size > privacy.MAX_MEMBER:
                raise ValueError('Oversized setup member')
        info = json.loads(archive.read('setup.json'))
        expected = {'setup.json', 'cyinstaller.json', 'engine/cyinstall', 'engine/cyinstall-ui', 'license.txt'}
        if not info['online']:
            expected.add(info['payload_file'])
        if set(names) != expected:
            raise ValueError('Unexpected Linux setup entries')
        result = {resource: archive.read(name) for resource, name in [
            ('CYI_SETUP', 'setup.json'), ('CYI_MANIFEST', 'cyinstaller.json'),
            ('CYI_ENGINE_CLI', 'engine/cyinstall'), ('CYI_ENGINE_UI', 'engine/cyinstall-ui')]}
        if not info['online']:
            result['CYI_PAYLOAD'] = archive.read(info['payload_file'])
        for name in ('engine/cyinstall', 'engine/cyinstall-ui'):
            if not (archive.getinfo(name).external_attr >> 16) & 0o111:
                raise ValueError('Linux setup engine is not executable')
    return result


def audit_release(folder, report, platform='win-x64'):
    manifest_bytes = (folder / "cyinstaller.json").read_bytes()
    manifest = json.loads(manifest_bytes)
    linux = platform == 'linux-x64'
    trusted = json.loads((ROOT / '.cyinstaller' / ('cyinstaller.linux.json' if linux else 'cyinstaller.json')).read_text(encoding='utf-8'))
    lock = json.loads((ROOT / '.cyinstaller' / ('engine.linux.lock.json' if linux else 'engine.lock.json')).read_text(encoding='utf-8'))
    if manifest["app"]["id"] != trusted["app"]["id"] or manifest["signing"] != trusted["signing"]:
        raise ValueError("Unexpected application identity or publisher trust")
    metadata = (folder / "update.json").read_bytes()
    if trusted['signing'] != {'mode':'github'}:
        raise ValueError('Expected explicit GitHub-only verification.')
    if (folder / 'update.json.sig').exists():
        raise ValueError('GitHub-only metadata must not advertise a publisher signature.')
    update = json.loads(metadata)
    if update["app_id"] != trusted["app"]["id"]: raise ValueError("Wrong application id")
    assets = update['assets'][platform]
    for entry in [update["manifest"], *assets.values()]:
        name = privacy.safe_name(entry["file"])
        if Path(name).name != name: raise ValueError("Invalid asset name")
        path = folder / name
        if privacy.file_sha(path) != entry["sha256"] or path.stat().st_size != entry["size"]:
            raise ValueError("Published asset integrity mismatch")
    payload = folder / assets["payload"]["file"]
    application = privacy.Audit(); application.zip(payload); application.finish()
    if linux:
        with zipfile.ZipFile(payload) as archive:
            for name in ('CyRevision.Desktop', 'Cli/CyRevision.Cli', 'Agent/CyRevision.Discord.Agent', 'BuildAgent/CyRevision.Build.Agent'):
                if not (archive.getinfo(name).external_attr >> 16) & 0o111:
                    raise ValueError('Linux application component is not executable: ' + name)
    with zipfile.ZipFile(folder / assets["engine"]["file"]) as archive:
        if set(archive.namelist()) != set(lock["files"]): raise ValueError("Unexpected engine ZIP entries")
        for name, sha in lock["files"].items():
            data = archive.read(name)
            if digest(data) != sha: raise ValueError("Engine ZIP differs from the pinned trusted build")
            if privacy.issues_for(name, data): raise ValueError("Engine binary privacy inspection failed")
    setups = sorted(folder.glob('*.run' if linux else '*.exe'))
    if len(setups) != 2: raise ValueError("Expected offline and web setups")
    for path in setups:
        resources = linux_setup_resources(path, lock) if linux else setup_resources(path)
        outer = resources['CYI_ENGINE_CLI'] if linux else path.read_bytes()
        # The exact embedded archive is decompressed and audited above. Avoid
        # decoding compressed random bytes as text a second time.
        if not linux and "CYI_PAYLOAD" in resources:
            embedded = resources["CYI_PAYLOAD"]; offset = outer.find(embedded)
            if offset < 0: raise ValueError("Embedded payload is not in the setup")
            outer = outer[:offset] + outer[offset + len(embedded):]
        if privacy.issues_for("setup.exe", outer): raise ValueError("Setup wrapper privacy inspection failed")
        info = json.loads(resources["CYI_SETUP"])
        if info["app_id"] != update["app_id"] or info["version"] != update["version"] or info["repo"] != manifest["source"]["github"]:
            raise ValueError("Setup identity/version differs from signed release")
        if resources["CYI_MANIFEST"] != manifest_bytes: raise ValueError("Setup manifest differs from signed release")
        for resource, name in [('CYI_ENGINE_CLI', 'cyinstall' if linux else 'cyinstall.exe'), ('CYI_ENGINE_UI', 'cyinstall-ui' if linux else 'cyinstall-ui.exe')]:
            if digest(resources[resource]) != lock["files"][name]: raise ValueError("Setup engine differs from trusted build")
        if info["online"]:
            if "CYI_PAYLOAD" in resources: raise ValueError("Unexpected websetup payload")
        elif digest(resources["CYI_PAYLOAD"]) != assets["payload"]["sha256"]:
            raise ValueError("Embedded offline payload differs from audited signed payload")
    files = {p.name: privacy.file_sha(p) for p in folder.iterdir() if p.is_file()}
    result = dict(schema=1, app_id=update["app_id"], version=update["version"], platform=platform, result="passed",
                  verification="GitHub repository/HTTPS and SHA-256", files=files, payload_files_inspected=application.files,
                  unreal_variants=sorted(application.unreal), setups_inspected=len(setups), trusted_engine_revision=lock["revision"])
    report.write_text(json.dumps(result, indent=2) + "\n")
    print(f"CyInstaller audit passed: GitHub policy, hashes, {application.files} payload files, trusted engine and both setups.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(); parser.add_argument("directory", type=Path); parser.add_argument("--report", type=Path, required=True)
    parser.add_argument('--platform', choices=('win-x64', 'linux-x64'), default='win-x64')
    args = parser.parse_args()
    try: audit_release(args.directory.resolve(), args.report.resolve(), args.platform)
    except Exception as error:
        print(f"CyInstaller release audit failed: {type(error).__name__}: {error}", file=sys.stderr)
        sys.exit(1)
