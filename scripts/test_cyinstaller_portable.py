"""Exercise real portable ZIPs beside a separate installed copy (Linux: Xvfb).

All profiles, release fixtures and registrations stay below --output. The private
candidate must be compiled and packaged as a second version, never relabelled.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time
import zipfile
from test_cymcp_integration import JsonProcess


def run(base, candidate, root):
    assert not root.exists(), 'Choose a fresh test output directory'
    root.mkdir(parents=True)
    windows = sys.platform == 'win32'
    platform = 'win-x64' if windows else 'linux-x64'
    suffix = '.exe' if windows else ''
    current = json.loads((base / 'update.json').read_bytes())['version']
    newer = json.loads((candidate / 'update.json').read_bytes())['version']
    assert current != newer
    sandbox = root / 'sandbox'
    home = sandbox / 'home'
    home.mkdir(parents=True)
    environment = dict(os.environ, CYI_SANDBOX=str(sandbox), CYI_RELEASES_DIR=str(root / 'releases'),
        HOME=str(home), XDG_CONFIG_HOME=str(home / '.config'), XDG_DATA_HOME=str(home / '.local/share'),
        APPDATA=str(sandbox / 'AppData'), LOCALAPPDATA=str(sandbox / 'LocalAppData'), LIBGL_ALWAYS_SOFTWARE='1')
    count = 0

    def check(condition, message):
        nonlocal count
        assert condition, message
        count += 1
        print('PASS ' + message, flush=True)

    def command(executable, *args, expected=(0,), timeout=900, json_output=True):
        result = subprocess.run([str(executable), *(['--json'] if json_output else []), *map(str, args)],
            env=environment, capture_output=True, text=True, encoding='utf-8', timeout=timeout,
            creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
        with (root / 'commands.jsonl').open('a', encoding='utf-8') as log:
            log.write(json.dumps(dict(args=list(map(str,args)), code=result.returncode,
                stdout=result.stdout, stderr=result.stderr)) + '\n')
        assert expected is None or result.returncode in expected, (args, result.returncode, result.stdout[-2000:], result.stderr[-1000:])
        return result.returncode

    def fingerprint(folder):
        return {str(p.relative_to(folder)): hashlib.sha256(p.read_bytes()).hexdigest()
                for p in folder.rglob('*') if p.is_file()}

    # A real regular installation proves that portable operations do not select
    # the globally registered copy with the same permanent application ID.
    installed = root / 'separate-installation'
    setup = next(base.glob('*-setup.exe' if windows else '*-setup.run'))
    command(setup, '--silent', '--dir', installed, '--log', root / 'install.log', json_output=False)
    installed_hashes = fingerprint(installed)
    portable = next(base.glob(f'*-{platform}-portable.zip'))
    a, b = root / 'copy-a', root / 'copy-b'
    for folder in (a,b):
        with zipfile.ZipFile(portable) as archive:
            archive.extractall(folder)
            if not windows:
                for entry in archive.infolist():
                    if not entry.is_dir(): (folder / entry.filename).chmod((entry.external_attr >> 16) & 0o777 or 0o644)
        for part in ('config','data','cache','logs'):
            (folder / 'UserData' / part).mkdir(parents=True, exist_ok=True)
        (folder / 'UserData/data/notes.txt').write_text('portable document\n', encoding='utf-8')
        (folder / 'UserData/config/desktop-behavior.json').write_text(json.dumps(dict(
            LaunchAtLogin=False, StartHiddenAtLogin=False, CloseToTray=False, ShowTrayIcon=False)), encoding='utf-8')
        (folder / 'UserData/config/application-preferences.json').write_text(json.dumps(dict(
            SchemaVersion=2, CacheDirectory=str(root / 'forbidden-shared-cache'), ThemePreset='mid-grey',
            ConfirmBeforeExit=False, AutomaticRepositoryRefresh=False, KeyboardShortcuts={})), encoding='utf-8')
    b_hashes = fingerprint(b)
    a.rename(root / 'moved portable a')
    a = root / 'moved portable a'
    cli = a / ('_cyinstall/cyinstall' + suffix)
    check(json.loads((a / '_cyinstall/app-install.json').read_bytes())['install_dir'] == '.',
          'generated portable receipt is relative and survives the first move')
    releases = root / 'releases/MrMybal/CyRevision'
    shutil.copytree(base, releases / ('v' + current))
    old_environment = dict(os.environ)
    os.environ.update(environment)
    backend = JsonProcess([str(a / ('CyRevision.Desktop' + suffix)), '--native-backend'])
    sequence = 0

    def request(action, **values):
        nonlocal sequence
        sequence += 1
        backend.send(dict(id=sequence, command=action, **values))
        while True:
            response = backend.receive(120)
            if response.get('id') == sequence:
                assert response.get('ok'), response
                return response.get('result')

    def state():
        return request('state', workspace='help', fields=['CurrentApplicationVersion',
            'LatestApplicationVersion','HasUpdateAvailable','HasUpdateCheckFailed','IsCheckingForUpdates','UpdateStatus'])

    try:
        deadline = time.monotonic() + 120
        while time.monotonic() < deadline:
            snapshot = state()
            if snapshot['ready'] and not snapshot['busy'] and not snapshot['fields']['IsCheckingForUpdates']['value']: break
            time.sleep(.2)
        check(snapshot['ready'] and snapshot['fields']['CurrentApplicationVersion']['value'] == current,
              'real application starts after moving the portable folder without a profile override')
        check(not (root / 'forbidden-shared-cache').exists() and any((a / 'UserData/logs').rglob('*.jsonl')),
              'portable configuration, cache and logs remain within this copy')
        staged = releases / ('v' + newer)
        shutil.copytree(candidate, staged)
        request('updates.check')
        snapshot = state()
        check(snapshot['fields']['HasUpdateAvailable']['value'] and
              snapshot['fields']['LatestApplicationVersion']['value'] == newer,
              'the application checks updates through its own moved portable engine')
        payload = staged / f'CyRevision-{newer}-{platform}-portable-payload.zip'
        payload.write_bytes(b'altered portable update')
        code = command(cli, 'update', '--download-only', expected=None)
        check(code not in (0,102), 'altered portable payload is rejected before replacement')
        shutil.copyfile(candidate / payload.name, payload)
        command(cli, 'update', '--download-only', expected=(102,))
        check(True, 'portable update selects and verifies the portable payload')
        request('shutdown')
        backend.process.wait(45)
        check(backend.process.returncode == 0, 'application closes normally before portable replacement')
    finally:
        backend.close()
        os.environ.clear(); os.environ.update(old_environment)

    capture = root / 'portable-updated.bmp'
    relaunch_args = subprocess.list2cmdline(['--capture',str(capture)]) if windows else '--classic --disable-update-check'
    command(cli, 'update', '--apply', '--relaunch', '--relaunch-args', relaunch_args)
    receipt = a / '_cyinstall/state/receipt.json'
    check(json.loads(receipt.read_bytes())['version'] == newer, 'portable update records the actual candidate version')
    deadline = time.monotonic() + 120
    if windows:
        while time.monotonic() < deadline and not capture.exists(): time.sleep(.3)
        check(capture.exists(), 'portable update relaunches the actual Native frontend')
        time.sleep(4)
    else:
        from test_linux_desktop import close_window
        app = a / 'CyRevision.Desktop'
        window = None
        while time.monotonic() < deadline and window is None:
            for path in Path('/proc').glob('[0-9]*/exe'):
                try:
                    if path.resolve() == app:
                        result = subprocess.run(['xdotool','search','--onlyvisible','--pid',path.parent.name,'--name','CyRevision'],capture_output=True,text=True)
                        if result.returncode == 0: window = (path.parent.name,result.stdout.splitlines()[0]); break
                except (OSError,RuntimeError): pass
            if window is None: time.sleep(.3)
        check(window is not None, 'portable update relaunches the actual Classic frontend')
        time.sleep(5)
        subprocess.run(['import','-window',window[1],str(root/'updated-app.png')],check=True)
        close_window(window[1])
        while time.monotonic() < deadline and Path(f'/proc/{window[0]}/exe').exists(): time.sleep(.3)
        check(not Path(f'/proc/{window[0]}/exe').exists(), 'relaunched portable application closes normally')
    logs = '\n'.join(p.read_text(encoding='utf-8',errors='replace') for p in (a/'UserData/logs').rglob('*.jsonl'))
    check('--cy-updated-from ' + current in logs, 'portable relaunch forwards the previous release version')
    command(cli,'startup'); command(cli,'confirm')
    check(True, 'portable application startup and confirmation use its local state')
    a.rename(root / 'moved again a'); a = root / 'moved again a'
    cli = a / ('_cyinstall/cyinstall' + suffix)
    command(cli,'rollback')
    check(json.loads((a/'_cyinstall/state/receipt.json').read_bytes())['version'] == current,
          'rollback restores the previous version after a second move')
    check((a/'UserData/data/notes.txt').read_text(encoding='utf-8') == 'portable document\n',
          'portable document and configuration survive moves, update and rollback')
    check(fingerprint(b) == b_hashes, 'the second portable copy stays byte-for-byte unchanged')
    check(fingerprint(installed) == installed_hashes, 'the separate regular installation stays byte-for-byte unchanged')
    command(installed/('_cyinstall/cyinstall'+suffix),'uninstall','--clean','--keep','config,data','--yes')
    (root/'validation.json').write_text(json.dumps(dict(result='passed',checks=count,platform=platform,
        initial=current,candidate=newer),indent=2)+'\n',encoding='utf-8')
    print(f'{count} portable lifecycle checks passed: {root}',flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--release',type=Path,required=True)
    parser.add_argument('--candidate',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args = parser.parse_args()
    run(args.release.resolve(),args.candidate.resolve(),args.output.resolve())
