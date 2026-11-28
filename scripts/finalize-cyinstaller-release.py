"""Combine native platform outputs into one keyless GitHub release directory."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def finalize(version, windows, linux, output, engine):
    if output.exists() and any(output.iterdir()):
        raise ValueError('Choose an empty final release directory.')
    lock = json.loads((ROOT / '.cyinstaller' / ('engine.lock.json' if sys.platform == 'win32' else 'engine.linux.lock.json')).read_bytes())
    for name, digest in lock['files'].items():
        if hashlib.sha256((engine / name).read_bytes()).hexdigest() != digest:
            raise ValueError('Engine differs from the official release: ' + name)
    manifest = (windows / 'cyinstaller.json').read_bytes()
    if manifest != (linux / 'cyinstaller.json').read_bytes():
        raise ValueError('Both platforms must embed the byte-identical application manifest.')
    if json.loads(manifest)['signing'] != {'mode':'github'}:
        raise ValueError('Explicit GitHub verification is required.')
    output.mkdir(parents=True,exist_ok=True)
    (output / 'cyinstaller.json').write_bytes(manifest)
    for platform, source in (('win-x64',windows),('linux-x64',linux)):
        metadata = json.loads((source / 'update.json').read_bytes())
        if metadata['version'] != version or metadata['app_id'] != 'mrmybal.cyrevision':
            raise ValueError('Platform metadata has a different identity/version.')
        expected = {entry['file']:entry for entry in metadata['assets'][platform].values()}
        for name, entry in expected.items():
            if Path(name).name != name:
                raise ValueError('Invalid release asset name.')
            asset = source / name
            if asset.stat().st_size != entry['size'] or hashlib.sha256(asset.read_bytes()).hexdigest() != entry['sha256']:
                raise ValueError('Platform asset failed integrity verification: ' + name)
            shutil.copyfile(asset,output / name)
        # Setup files are generated alongside metadata; include both web and
        # offline variants even when a version of the engine omits one reference.
        for asset in source.glob('*.exe' if platform == 'win-x64' else '*.run'):
            shutil.copyfile(asset,output / asset.name)
    environment = os.environ.copy()
    for name in ('CYINSTALLER_SIGNING_KEY','CYINSTALLER_ROTATE_FROM_KEY'):
        environment.pop(name,None)
    subprocess.run([str(engine/('cyinstall.exe' if sys.platform == 'win32' else 'cyinstall')),
        'release-manifest','--manifest',str(ROOT/'.cyinstaller/cyinstaller.json'),
        '--changelog',str(ROOT/'CHANGELOG.md'),'--version',version,'--assets',str(output)],
        env=environment,check=True)
    update = json.loads((output/'update.json').read_bytes())
    if set(update['assets']) != {'win-x64','linux-x64'}:
        raise ValueError('Final metadata must contain both tested platforms.')
    for platform in update['assets'].values():
        if not {'payload','portable','portable_payload','engine'} <= set(platform):
            raise ValueError('Incomplete installed/portable release assets.')
    if 'deb' not in update['assets']['linux-x64'] or (output/'update.json.sig').exists():
        raise ValueError('Invalid Debian package or GitHub-only metadata.')
    lines = [hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name
             for p in sorted(output.iterdir()) if p.is_file() and p.name != 'SHA256SUMS.txt']
    (output/'SHA256SUMS.txt').write_text('\n'.join(lines)+'\n',encoding='ascii')
    print(f'Combined Windows/Linux release: {output}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--version',required=True)
    parser.add_argument('--windows-dir',type=Path,required=True)
    parser.add_argument('--linux-dir',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--engine-dir',type=Path,required=True)
    args = parser.parse_args()
    finalize(args.version,args.windows_dir.resolve(),args.linux_dir.resolve(),args.output.resolve(),args.engine_dir.resolve())
