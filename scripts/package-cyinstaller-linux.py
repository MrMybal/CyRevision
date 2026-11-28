"""Linux entry point for the shared GitHub-only package generator."""
from pathlib import Path
import runpy
import sys
if __name__ == '__main__':
    sys.argv += ['--platform','linux-x64']
    runpy.run_path(str(Path(__file__).with_name('package-cyinstaller.py')),run_name='__main__')
