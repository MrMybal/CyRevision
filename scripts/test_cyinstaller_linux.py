"""Real GitHub-mode Linux CyRevision install/update/rollback acceptance in CYI_SANDBOX.

Run under Xvfb. Both releases must already be packaged in GitHub-only mode; no key is used.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
from test_cymcp_integration import JsonProcess
from test_linux_desktop import close_window


def run(base, candidate, root):
    assert not root.exists(), 'Choose a fresh acceptance directory'
    root.mkdir(parents=True)
    sandbox = root / 'sandbox'
    home = sandbox / 'home'
    config = home / '.config/CyRevision'
    data = home / '.local/share/CyRevision'
    projects = root / 'personal-project'
    profile = root / 'backend-profile'
    for path in (config, data, projects, profile):
        path.mkdir(parents=True)
    environment = dict(os.environ, CYI_SANDBOX=str(sandbox), CYI_RELEASES_DIR=str(root / 'releases'),
                       HOME=str(home), XDG_CONFIG_HOME=str(home / '.config'),
                       XDG_DATA_HOME=str(home / '.local/share'), LIBGL_ALWAYS_SOFTWARE='1')
    (config / 'projects.json').write_text('[]')
    (data / 'preserved.txt').write_text('backups and histories')
    (projects / 'notes.txt').write_text('personal project')
    (config / 'desktop-behavior.json').write_text(json.dumps(dict(LaunchAtLogin=False,
        StartHiddenAtLogin=False, CloseToTray=False, ShowTrayIcon=False)))
    (config / 'application-preferences.json').write_text(json.dumps(dict(SchemaVersion=2,
        CacheDirectory='', ThemePreset='mid-grey', ConfirmBeforeExit=False,
        AutomaticRepositoryRefresh=True, KeyboardShortcuts={})))
    count = 0
    def check(condition, label):
        nonlocal count
        assert condition, label
        count += 1
        print('PASS ' + label, flush=True)
    def command(executable, *args, expected=(0,), timeout=900, json_output=True):
        result = subprocess.run([str(executable), *(['--json'] if json_output else []), *map(str, args)],
                                env=environment, capture_output=True, text=True, timeout=timeout)
        events = []
        for line in result.stdout.splitlines():
            try: events.append(json.loads(line))
            except json.JSONDecodeError: pass
        final = next((v for v in reversed(events) if v.get('type') in ('result', 'error')), {})
        with (root / 'commands.jsonl').open('a') as log:
            log.write(json.dumps(dict(args=list(map(str, args)), code=result.returncode,
                                      stdout=result.stdout, stderr=result.stderr)) + '\n')
        if expected is not None:
            assert result.returncode in expected, (args[:2], result.returncode, final, result.stderr[-1500:])
        return result.returncode, final
    def stage(source, version):
        target = root / 'releases/MrMybal/CyRevision' / ('v' + version)
        shutil.copytree(source, target)
        return target
    current = json.loads((base / 'update.json').read_text())['version']
    newer_version = json.loads((candidate / 'update.json').read_text())['version']
    stage(base, current)
    installed = home / '.local/opt/CyRevision-CyInstaller'
    receipt = home / '.local/share/cyinstaller/apps/mrmybal.cyrevision/receipt.json'
    setup = next(base.glob('*-setup.run'))
    occupied = root / 'occupied'; occupied.mkdir(); (occupied / 'keep').write_text('untouched')
    code, _ = command(setup, '--silent', '--dir', occupied, '--log', root / 'occupied.log',
                      expected=None, json_output=False)
    check(code != 0 and (occupied / 'keep').read_text() == 'untouched', 'nonempty destination is refused without changing its files')
    command(setup, '--silent', '--dir', installed, '--log', root / 'install.log', json_output=False)
    cli = installed / '_cyinstall/cyinstall'
    ui_path = installed / '_cyinstall/cyinstall-ui'
    app = installed / 'CyRevision.Desktop'
    check(cli.is_file() and ui_path.is_file() and receipt.exists() and
          json.loads((installed / '_cyinstall/app-install.json').read_text())['app_id'] == 'mrmybal.cyrevision',
          'offline setup installs the real application, trusted engine and registration')
    check(os.access(app, os.X_OK) and os.access(cli, os.X_OK), 'Linux executable permissions survive installation')
    command(cli, 'verify'); check(True, 'engine verifies the installed full payload')
    code, _ = command(setup, '--silent', expected=None, json_output=False)
    check(code == 18, 'repeated setup recognizes the managed installation')
    previous_environment = dict(os.environ)
    os.environ.update(environment)
    backend = JsonProcess([str(app), '--native-backend', '--profile-dir', str(profile)])
    sequence = 0
    def request(action, **values):
        nonlocal sequence
        sequence += 1
        backend.send(dict(id=sequence, command=action, **values))
        while True:
            response = backend.receive(60)
            if response.get('id') == sequence:
                assert response.get('ok'), response
                return response.get('result')
    def state():
        return request('state', workspace='help', fields=['CurrentApplicationVersion', 'LatestApplicationVersion',
                       'HasUpdateAvailable', 'HasUpdateCheckFailed', 'IsCheckingForUpdates', 'UpdateStatus'])
    ui = None
    try:
        deadline = time.monotonic() + 60
        while time.monotonic() < deadline:
            snapshot = state()
            if snapshot['ready'] and not snapshot['busy'] and not snapshot['fields']['IsCheckingForUpdates']['value']: break
            time.sleep(.1)
        check(snapshot['ready'] and snapshot['fields']['CurrentApplicationVersion']['value'] == current,
              'installed CyRevision initializes with the actual managed version')
        newer = stage(candidate, newer_version)
        manifest_file = newer / 'cyinstaller.json'; manifest_bytes = manifest_file.read_bytes()
        manifest_file.write_text('{}')
        code, _ = command(cli, 'update', '--download-only', expected=None)
        check(code not in (0, 102), 'a manifest failing its published SHA-256 is rejected')
        manifest_file.write_bytes(manifest_bytes)
        request('updates.check'); snapshot = state()
        check(snapshot['fields']['HasUpdateAvailable']['value'] and
              snapshot['fields']['LatestApplicationVersion']['value'] == newer_version,
              'manual application update check receives the actual engine result')
        ui = subprocess.Popen([str(ui_path), 'update', 'ui', '--wait-pid', str(backend.process.pid)],
                              env=environment, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(4)
        check(ui.poll() is None and backend.process.poll() is None, 'opening the real Linux updater keeps the application running')
        request('updates.windowStarted', processId=ui.pid)
        request('updates.check'); snapshot = state()
        check(snapshot['fields']['HasUpdateCheckFailed']['value'] and
              'already open' in snapshot['fields']['UpdateStatus']['value'], 'adapter prevents concurrent checks while the updater is open')
        ui.terminate(); ui.wait(15)
        request('updates.check'); snapshot = state()
        check(not snapshot['fields']['HasUpdateCheckFailed']['value'] and backend.process.poll() is None,
              'dismissing the updater leaves the app usable and permits later checks')
        payload = newer / f'CyRevision-{newer_version}-linux-x64.zip'
        # Dismissing the offer can keep a verified download for later use.
        # Remove only this fixture's cached asset before corrupting the server.
        for cached in sandbox.rglob(payload.name):
            if cached.is_file() and cached.resolve().is_relative_to(sandbox.resolve()):
                cached.unlink()
        payload.write_bytes(b'corrupt payload')
        code, _ = command(cli, 'update', '--download-only', expected=None)
        check(code not in (0, 102), 'invalid payload SHA-256 is rejected')
        shutil.copyfile(candidate / payload.name, payload)
        command(cli, 'update', '--download-only', expected=(102,))
        check(True, 'the real candidate payload downloads and verifies')
        # The engine waits for 60 s then follows its platform close strategy.
        # Check the wait contract without letting a test close an active app.
        with (root / 'wait-pid.log').open('w') as log:
            waiting = subprocess.Popen([str(cli), '--json', 'update', '--apply', '--wait-pid', str(backend.process.pid)],
                                       env=environment, stdout=log, stderr=subprocess.STDOUT)
            try:
                time.sleep(4)
                check(waiting.poll() is None and backend.process.poll() is None and
                      json.loads(receipt.read_text())['version'] == current,
                      'wait-pid waits for the active application before replacing files')
            finally:
                # CyInstaller's cooperative cancellation does not interrupt its
                # process-wait loop. Stop only this disposable test invocation.
                if waiting.poll() is None: waiting.kill()
                waiting.wait(15)
    finally:
        if ui and ui.poll() is None: ui.terminate(); ui.wait(15)
        try: request('shutdown')
        except Exception: pass
        backend.close()
        os.environ.clear(); os.environ.update(previous_environment)
    command(cli, 'update', '--apply', '--relaunch', '--relaunch-args', '--classic --disable-update-check', timeout=900)
    deadline = time.monotonic() + 65
    relaunched = None
    while time.monotonic() < deadline:
        for path in Path('/proc').glob('[0-9]*/exe'):
            try:
                if path.resolve() == app:
                    pid = int(path.parent.name)
                    windows = subprocess.run(['xdotool', 'search', '--onlyvisible', '--pid', str(pid), '--name', 'CyRevision'], capture_output=True, text=True)
                    if windows.returncode == 0:
                        relaunched = (pid, windows.stdout.splitlines()[0]); break
            except (OSError, RuntimeError): pass
        if relaunched: break
        time.sleep(.2)
    check(relaunched is not None, 'engine applies the update and relaunches the actual Avalonia application')
    time.sleep(4)
    subprocess.run(['import', '-window', relaunched[1], str(root / 'updated-app.png')], check=True)
    close_window(relaunched[1])
    deadline = time.monotonic() + 30
    while time.monotonic() < deadline and Path(f'/proc/{relaunched[0]}/exe').exists(): time.sleep(.2)
    check(not Path(f'/proc/{relaunched[0]}/exe').exists(), 'updated application closes normally')
    check(json.loads(receipt.read_text())['version'] == newer_version, 'receipt records the new application version')
    _, status = command(cli, 'confirm')
    check(status.get('status') == 'ok', 'healthy Avalonia application already confirmed its startup')
    command(cli, 'rollback', timeout=900)
    check(json.loads(receipt.read_text())['version'] == current, 'rollback restores the complete previous version')
    command(cli, 'update', '--apply', timeout=900)
    for _ in range(4): code, _ = command(cli, 'startup', expected=(0, 103))
    check(code == 103, 'four unconfirmed starts request rollback with code 103')
    command(cli, 'rollback', timeout=900)
    check((config / 'projects.json').read_text() == '[]' and (data / 'preserved.txt').read_text() == 'backups and histories'
          and (projects / 'notes.txt').read_text() == 'personal project', 'configuration, histories and external projects survive update and rollback')
    command(cli, 'uninstall', '--clean', '--keep', 'config,data', '--yes', timeout=900)
    check(not receipt.exists() and (config / 'projects.json').exists() and (data / 'preserved.txt').exists()
          and (projects / 'notes.txt').exists(), 'uninstall preserves selected configuration, data and external projects')
    (root / 'validation.json').write_text(json.dumps(dict(result='passed', checks=count,
         initial=current, candidate=newer_version, sandbox=str(sandbox)), indent=2) + '\n')
    print(f'{count} real Linux CyInstaller checks passed. Artifacts: {root}', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--release', type=Path, required=True)
    parser.add_argument('--candidate', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    run(args.release.resolve(), args.candidate.resolve(), args.output.resolve())
