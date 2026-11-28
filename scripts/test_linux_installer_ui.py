"""Exercise the real Linux CyInstaller wizard and updater with their capture autopilot."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess


def run(base, candidate, output):
    assert not output.exists(), 'Choose an empty test directory'
    home = output / 'sandbox/home'
    home.mkdir(parents=True)
    env = dict(os.environ, CYI_SANDBOX=str(output / 'sandbox'), CYI_RELEASES_DIR=str(output / 'releases'),
               HOME=str(home), XDG_CONFIG_HOME=str(home / '.config'),
               XDG_DATA_HOME=str(home / '.local/share'), LIBGL_ALWAYS_SOFTWARE='1')
    current = json.loads((base / 'update.json').read_text())['version']
    next_version = json.loads((candidate / 'update.json').read_text())['version']
    repository = output / 'releases/MrMybal/CyRevision'
    shutil.copytree(base, repository / ('v' + current))
    installed = home / '.local/opt/CyRevision-CyInstaller'
    receipt = home / '.local/share/cyinstaller/apps/mrmybal.cyrevision/receipt.json'
    ui = installed / '_cyinstall/cyinstall-ui'
    cli = installed / '_cyinstall/cyinstall'
    def invoke(name, exe, *args):
        with (output / (name + '.log')).open('w') as log:
            result = subprocess.run([str(exe), *map(str, args)], env=env, stdout=log,
                                    stderr=subprocess.STDOUT, timeout=240)
        assert result.returncode == 0, (name, result.returncode)
        images = list((output / 'screenshots' / name).glob('*.png'))
        assert len(images) >= 2, (name, 'missing wizard pages')
        for image in images:
            dimensions = subprocess.check_output(['identify', '-format', '%w %h %k', str(image)], text=True).split()
            width, height, colors = map(int, dimensions)
            assert width >= 600 and height >= 400 and colors > 32, 'Empty wizard capture'
        print('PASS real Linux installer UI: ' + name, flush=True)
        return len(images)
    pages = invoke('install', next(base.glob('*-setup.run')), '--capture-dir', output / 'screenshots/install')
    assert json.loads(receipt.read_text())['version'] == current
    shutil.copytree(candidate, repository / ('v' + next_version))
    pages += invoke('update', ui, 'update', 'ui', '--capture-dir', output / 'screenshots/update')
    assert json.loads(receipt.read_text())['version'] == next_version
    result = subprocess.run([str(cli), 'rollback'], env=env, capture_output=True, text=True, timeout=240)
    assert result.returncode == 0 and json.loads(receipt.read_text())['version'] == current
    result = subprocess.run([str(cli), 'uninstall', '--clean', '--keep', 'config,data', '--yes'],
                            env=env, capture_output=True, text=True, timeout=240)
    assert result.returncode == 0 and not receipt.exists()
    (output / 'validation.json').write_text(json.dumps(dict(result='passed', install=True,
            update=True, rollback=True, uninstall=True, pages=pages), indent=2) + '\n')
    print(f'Linux wizard install/update passed: {pages} captured pages; rollback and uninstall passed.', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--release', type=Path, required=True)
    parser.add_argument('--candidate', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    run(args.release.resolve(), args.candidate.resolve(), args.output.resolve())
