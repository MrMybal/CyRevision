"""Generate installed and autonomous portable packages with the pinned official engine."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def package(version, app, output, engine, source, platform):
    if (platform.startswith('win-')) != (sys.platform == 'win32'):
        raise ValueError('Run packaging on the target operating system.')
    lock = json.loads((ROOT / '.cyinstaller' / ('engine.lock.json' if platform.startswith('win-') else 'engine.linux.lock.json')).read_text(encoding='utf-8'))
    for name, digest in lock['files'].items():
        if hashlib.sha256((engine / name).read_bytes()).hexdigest() != digest:
            raise ValueError('Engine differs from the pinned official release: ' + name)
    if (app / '_cyinstall').exists(): raise ValueError('Supply the compiled application without fabricated receipts.')
    if output.exists() and any(output.iterdir()): raise ValueError('Choose an empty output directory.')
    libraries = json.loads((app / 'CyRevision.Desktop.deps.json').read_text(encoding='utf-8'))['libraries']
    if f'CyRevision.Desktop/{version}' not in libraries: raise ValueError('Application and package versions differ.')
    suffix = '.exe' if platform.startswith('win-') else ''
    required = ['CyRevision.Desktop','Cli/CyRevision.Cli','Agent/CyRevision.Discord.Agent','BuildAgent/CyRevision.Build.Agent']
    if suffix: required += ['CyRevision.Native']
    for name in required:
        if not (app / (name + suffix)).is_file(): raise ValueError('Incomplete payload: ' + name)
    for symbol in app.rglob('*.pdb'): symbol.unlink()
    notices = app / 'Licenses/CyInstaller'; notices.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source / 'LICENSE', notices / 'CyInstaller-MIT.txt')
    for notice in (source / 'licenses').iterdir():
        if notice.is_file(): shutil.copyfile(notice, notices / notice.name)
    shutil.copyfile(ROOT / '.cyinstaller/assets/cyrevision.png', app / 'cyrevision.png')
    manifest = ROOT / '.cyinstaller/cyinstaller.json'
    manifest_bytes = manifest.read_bytes()
    if b'\r\n' in manifest_bytes:
        raise ValueError('The shared manifest must use LF line endings on every platform.')
    configuration = json.loads(manifest_bytes)
    if configuration['signing'] != {'mode':'github'}:
        raise ValueError('This distribution requires explicit GitHub-only verification.')
    if configuration['app']['name'] != 'CyRevision' or configuration['app']['id'] != 'mrmybal.cyrevision':
        raise ValueError('Keep the real product name and permanent application ID.')
    if configuration['install']['default_dir'] != {'user':'{programs}/{app.name}','machine':'{programfiles}/{app.name}'} or configuration['install']['allow_custom_dir'] is not True:
        raise ValueError('Keep the normal CyRevision folder and allow a custom installation destination.')
    if any(shortcut['name'] != 'CyRevision' for shortcut in configuration['integration']['shortcuts']):
        raise ValueError('Shortcuts must display the real product name.')
    environment = os.environ.copy()
    for name in ('CYINSTALLER_SIGNING_KEY','CYINSTALLER_ROTATE_FROM_KEY'): environment.pop(name, None)
    cli = engine / ('cyinstall' + suffix)
    subprocess.run([str(cli),'manifest','validate',str(manifest)],env=environment,check=True)
    subprocess.run([str(cli),'release','--manifest',str(manifest),'--changelog',str(ROOT/'CHANGELOG.md'),
        '--app-dir',str(app),'--version',version,'--platform',platform,'--out',str(output)],env=environment,check=True)

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--version',required=True)
    parser.add_argument('--app-dir',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--engine-dir',type=Path,required=True)
    parser.add_argument('--engine-source',type=Path,default=ROOT.parent/'CyInstaller')
    parser.add_argument('--platform',choices=['win-x64','linux-x64'],required=True)
    args=parser.parse_args()
    package(args.version,args.app_dir.resolve(),args.output.resolve(),args.engine_dir.resolve(),args.engine_source.resolve(),args.platform)
