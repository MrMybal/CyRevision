"""Exercise real repackaged setups without altering an existing installation.

Run Linux under Xvfb, preferably in a private temporary mount. An optional
original setup demonstrates the supported same-version folder migration.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time
import zipfile
from test_cymcp_integration import JsonProcess


def run(release, output, original=None, resume=False):
    assert resume or not output.exists(), 'Choose a fresh isolated destination'
    output.mkdir(parents=True, exist_ok=resume)
    windows = sys.platform == 'win32'
    suffix = '.exe' if windows else ''
    setup = next(release.glob('*-setup' + ('.exe' if windows else '.run')))
    version = json.loads((release / 'update.json').read_bytes())['version']
    assert version == '0.1.38'
    checks = []

    def check(condition, label):
        assert condition, label
        checks.append(label)
        print('PASS ' + label, flush=True)

    def start_application(installed, environment, label, profile=None):
        previous = dict(os.environ)
        os.environ.update(environment)
        arguments = [str(installed / ('CyRevision.Desktop' + suffix)), '--native-backend', '--disable-update-check']
        if profile is not None: arguments += ['--profile-dir', str(profile)]
        backend = JsonProcess(arguments)
        try:
            deadline = time.monotonic() + 120
            sequence = 0
            while time.monotonic() < deadline:
                sequence += 1
                backend.send(dict(id=sequence, command='state', workspace='help', fields=['CurrentApplicationVersion']))
                while True:
                    response = backend.receive(120)
                    if response.get('id') == sequence: break
                assert response.get('ok'), response
                state = response['result']
                if state['ready']: break
                time.sleep(.1)
            check(state['ready'] and state['fields']['CurrentApplicationVersion']['value'] == version,
                label + ': unchanged application starts with the retained version')
            backend.send(dict(id=sequence + 1, command='shutdown'))
            backend.process.wait(45)
        finally:
            backend.close()
            os.environ.clear(); os.environ.update(previous)

    def case(name, scope='user', custom=False, legacy=False):
        root = output / name
        validation = root / 'validation.json'
        if resume and validation.exists():
            completed = json.loads(validation.read_bytes())
            assert completed['result'] == 'passed' and completed['scope'] == scope and completed['custom'] == custom and completed['legacy'] == legacy
            check(True, name + ': previously completed lifecycle retained with command evidence')
            return
        sandbox = root / 'sandbox'
        home = sandbox / 'home'
        home.mkdir(parents=True)
        config = sandbox / 'AppData/CyRevision' if windows else home / '.config/CyRevision'
        data = sandbox / 'LocalAppData/CyRevision' if windows else home / '.local/share/CyRevision'
        for folder in (config, data): folder.mkdir(parents=True)
        (config / 'keep.json').write_text('{"fixture":true}')
        (data / 'keep.txt').write_text('retained histories')
        feed = root / 'releases/MrMybal/CyRevision' / ('v' + version)
        feed.mkdir(parents=True)
        # Same-version check/update only reads metadata. Receipts are generated
        # exclusively by the real setup; no version or trust record is forged.
        for filename in ('cyinstaller.json', 'update.json'):
            shutil.copyfile(release / filename, feed / filename)
        environment = dict(os.environ, CYI_SANDBOX=str(sandbox), CYI_RELEASES_DIR=str(root / 'releases'),
            HOME=str(home), XDG_CONFIG_HOME=str(home / '.config'), XDG_DATA_HOME=str(home / '.local/share'))
        if windows:
            import winreg
            registry = 'Software\\CyInstaller-Sandbox\\' + ('HKLM' if scope == 'machine' else 'HKCU') + '\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\mrmybal.cyrevision'
            try:
                with winreg.OpenKey(winreg.HKEY_CURRENT_USER, registry):
                    raise AssertionError('Preserve another test installation before running this case')
            except FileNotFoundError: pass
        normal = (sandbox / ('ProgramFiles' if scope == 'machine' else 'LocalAppData/Programs') / 'CyRevision') if windows else (sandbox / 'opt/CyRevision' if scope == 'machine' else home / '.local/opt/CyRevision')
        installed = root / 'custom location/CyRevision' if custom else normal
        state_root = (sandbox / ('ProgramData' if scope == 'machine' else 'LocalAppData') / 'CyInstaller') if windows else (sandbox / 'var/lib/cyinstaller' if scope == 'machine' else home / '.local/share/cyinstaller')
        receipt = state_root / 'apps/mrmybal.cyrevision/receipt.json'

        def command(executable, *arguments, allowed=(0,), json_output=True):
            result = subprocess.run([str(executable), *(['--json'] if json_output else []), *map(str, arguments)],
                env=environment, capture_output=True, text=True, encoding='utf-8', timeout=900,
                creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
            with (root / 'commands.jsonl').open('a', encoding='utf-8') as log:
                log.write(json.dumps(dict(args=list(map(str, arguments)), code=result.returncode,
                    stdout=result.stdout, stderr=result.stderr)) + '\n')
            assert result.returncode in allowed, (name, arguments, result.returncode, result.stdout[-1000:], result.stderr[-1000:])
            events = []
            for line in result.stdout.splitlines():
                try: events.append(json.loads(line))
                except json.JSONDecodeError: pass
            return next((event for event in reversed(events) if event.get('type') == 'result'), {})

        if legacy:
            assert original is not None and scope == 'user' and not custom
            old = normal.with_name('CyRevision-CyInstaller')
            command(original, '--silent', '--log', root / 'original-install.log', json_output=False)
            old_cli = old / ('_cyinstall/cyinstall' + suffix)
            assert old_cli.exists()
            receipt_before = (old / '_cyinstall/app-install.json').read_bytes()
            command(setup, '--silent', '--log', root / 'existing-install.log', allowed=(18,), json_output=False)
            result = command(old_cli, 'update', '--apply')
            check(result['status'] == 'up_to_date' and not normal.exists() and
                (old / '_cyinstall/app-install.json').read_bytes() == receipt_before,
                'corrected same-version setup/update keeps the existing registered folder')
            command(old_cli, 'uninstall', '--clean', '--keep', 'config,data', '--yes')
            check((config / 'keep.json').exists() and (data / 'keep.txt').exists(),
                'supported migration removes the old program while retaining settings and data')

        arguments = ['--silent', '--scope', scope, '--log', root / 'install.log']
        if custom: arguments += ['--dir', installed]
        command(setup, *arguments, json_output=False)
        cli = installed / ('_cyinstall/cyinstall' + suffix)
        registration = json.loads((installed / '_cyinstall/app-install.json').read_bytes())
        check(registration['app_id'] == 'mrmybal.cyrevision' and registration['version'] == version and
            Path(registration['install_dir']).resolve() == installed.resolve(), name + ': setup honors its actual destination')
        if custom: check(not normal.exists(), name + ': custom location does not impose the default parent')
        command(cli, 'verify')
        check(True, name + ': installed payload verifies')
        if windows:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, registry) as key:
                check(winreg.QueryValueEx(key, 'DisplayName')[0] == 'CyRevision' and
                    Path(winreg.QueryValueEx(key, 'InstallLocation')[0]).resolve() == installed.resolve(),
                    name + ': uninstall display name and registered location are correct')
            menu = sandbox / ('CommonStartMenu' if scope == 'machine' else 'StartMenu')
            check(any(menu.rglob('CyRevision.lnk')) and not any(menu.rglob('*CyInstaller*.lnk')),
                name + ': shortcut uses the product name')
        else:
            entries = list(sandbox.rglob('*.desktop'))
            check(any('Name=CyRevision\n' in p.read_text() and str(installed) in p.read_text() for p in entries),
                name + ': desktop entry uses the product name and chosen destination')
        start_application(installed, environment, name, root / 'profile')
        command(cli, 'confirm')
        result = command(cli, 'check')
        check(result['current_version'] == version and result['latest_version'] == version,
            name + ': local update engine reads the corrected release metadata')
        result = command(cli, 'update', '--apply')
        check(result['status'] == 'up_to_date' and
            Path(json.loads((installed / '_cyinstall/app-install.json').read_bytes())['install_dir']).resolve() == installed.resolve(),
            name + ': same-version update keeps the chosen registered location')
        command(cli, 'uninstall', '--clean', '--keep', 'config,data', '--yes')
        # On Windows the relocated cleanup worker can still be deleting its
        # own engine file after uninstall has removed the managed application.
        check(not (installed / ('CyRevision.Desktop' + suffix)).exists() and
            not receipt.exists() and (config / 'keep.json').read_text() == '{"fixture":true}' and
            (data / 'keep.txt').read_text() == 'retained histories', name + ': uninstall preserves settings and data')
        (root / 'validation.json').write_text(json.dumps(dict(result='passed',scope=scope,custom=custom,legacy=legacy))+'\n')

    case('default-user')
    case('custom-user', custom=True)
    case('default-machine', scope='machine')
    case('custom-machine', scope='machine', custom=True)
    if original: case('existing-suffixed-installation', legacy=True)
    portable = output / 'portable'
    unpacked = portable / 'unmoved'
    with zipfile.ZipFile(next(release.glob('*-portable.zip'))) as archive:
        archive.extractall(unpacked)
        if not windows:
            for entry in archive.infolist():
                if not entry.is_dir(): (unpacked / entry.filename).chmod((entry.external_attr >> 16) & 0o777 or 0o644)
    moved = portable / 'moved copy'
    unpacked.rename(moved)
    document = moved / 'UserData/data/notes.txt'
    document.parent.mkdir(parents=True, exist_ok=True)
    document.write_text('portable document')
    sandbox = portable / 'sandbox'
    home = sandbox / 'home'; home.mkdir(parents=True)
    feed = portable / 'releases/MrMybal/CyRevision' / ('v' + version); feed.mkdir(parents=True)
    for filename in ('cyinstaller.json', 'update.json'): shutil.copyfile(release / filename, feed / filename)
    environment = dict(os.environ, CYI_SANDBOX=str(sandbox), CYI_RELEASES_DIR=str(portable / 'releases'),
        HOME=str(home), XDG_CONFIG_HOME=str(home / '.config'), XDG_DATA_HOME=str(home / '.local/share'))
    start_application(moved, environment, 'moved portable')
    registration = json.loads((moved / '_cyinstall/app-install.json').read_bytes())
    check(registration['portable'] is True and registration['install_dir'] == '.' and document.read_text() == 'portable document',
        'corrected portable retains its relative registration and local data after moving')
    result = subprocess.run([str(moved / ('_cyinstall/cyinstall' + suffix)), '--json', 'check'],
        env=environment, capture_output=True, text=True, timeout=120)
    assert result.returncode == 0, result.stdout + result.stderr
    check(any(json.loads(line).get('latest_version') == version for line in result.stdout.splitlines() if line.startswith('{')),
        'moved portable checks corrected release through its own engine')
    (output / 'validation.json').write_text(json.dumps(dict(result='passed',version=version,
        platform='win-x64' if windows else 'linux-x64',checks=checks),indent=2)+'\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--release', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--original-setup', type=Path)
    parser.add_argument('--resume', action='store_true', help='Retain completed isolated cases with validation evidence')
    args = parser.parse_args()
    run(args.release.resolve(), args.output.resolve(), args.original_setup.resolve() if args.original_setup else None, args.resume)
