#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
  echo "Usage: $0 <version> [linux-x64|linux-arm64]" >&2
  exit 2
fi

version="$1"
rid="${2:-linux-x64}"
if [[ ! "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+([.-][0-9A-Za-z.-]+)?$ ]]; then
  echo "Invalid release version: $version" >&2
  exit 2
fi

case "$rid" in
  linux-x64) deb_architecture="amd64" ;;
  linux-arm64) deb_architecture="arm64" ;;
  *) echo "Unsupported Linux runtime: $rid" >&2; exit 2 ;;
esac

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
solution="$repository_root/CyRevision.sln"
desktop_project="$repository_root/src/CyRevision.Desktop/CyRevision.Desktop.csproj"
agent_project="$repository_root/src/CyRevision.Discord.Agent/CyRevision.Discord.Agent.csproj"
build_agent_project="$repository_root/src/CyRevision.Build.Agent/CyRevision.Build.Agent.csproj"
release_root="$repository_root/artifacts/release/$version"
publish_directory="$release_root/$rid"
package_root="$release_root/package-$rid"
dependency_root="$release_root/dependencies-$rid"
portable_archive="$release_root/CyRevision-$version-$rid-portable.tar.gz"
deb_package="$release_root/CyRevision-$version-$rid.deb"
checksum_file="$release_root/SHA256SUMS-$rid.txt"

python3 "$repository_root/scripts/check-repository-privacy.py" --ref HEAD

if [[ "${CYREVISION_PACKAGE_ONLY:-0}" != "1" ]]; then
rm -rf -- "$publish_directory"
mkdir -p "$publish_directory"

bash "$repository_root/scripts/prepare-syncthing-runtime.sh" "$rid"

dotnet restore "$solution"
bash "$repository_root/scripts/build-cymcp.sh" "$rid"
dotnet publish "$repository_root/src/CyRevision.Cli/CyRevision.Cli.csproj" -c Release --runtime "$rid" --self-contained true -o "$publish_directory/Cli" "/p:Version=$version" /p:DebugType=None /p:DebugSymbols=false
dotnet restore "$desktop_project" --runtime "$rid" /p:SelfContained=true
dotnet restore "$agent_project" --runtime "$rid" /p:SelfContained=true
dotnet restore "$build_agent_project" --runtime "$rid" /p:SelfContained=true
dotnet build "$solution" -c Release --no-restore "/p:Version=$version"
if [[ "${CYREVISION_SKIP_TESTS:-0}" != "1" ]]; then
  dotnet test "$solution" -c Release --no-build --no-restore "/p:Version=$version"
fi
dotnet publish "$desktop_project" \
  -c Release \
  --runtime "$rid" \
  --self-contained true \
  -o "$publish_directory" \
  "/p:Version=$version" \
  /p:DebugType=None \
  /p:DebugSymbols=false
dotnet publish "$agent_project" \
  -c Release \
  --runtime "$rid" \
  --self-contained true \
  -o "$publish_directory/Agent" \
  "/p:Version=$version" \
  /p:DebugType=None \
  /p:DebugSymbols=false
dotnet publish "$build_agent_project" \
  -c Release \
  --runtime "$rid" \
  --self-contained true \
  -o "$publish_directory/BuildAgent" \
  "/p:Version=$version" \
  /p:DebugType=None \
  /p:DebugSymbols=false
fi

python3 - "$publish_directory" "$version" <<'PY'
from pathlib import Path
import json, sys
root, version = Path(sys.argv[1]), sys.argv[2]
metadata = json.loads((root / 'CyRevision.Desktop.deps.json').read_text())
if f'CyRevision.Desktop/{version}' not in metadata['libraries']:
    raise SystemExit('The compiled application version does not match the package version.')
for name in ('CyRevision.Desktop', 'Cli/CyRevision.Cli', 'Agent/CyRevision.Discord.Agent',
             'BuildAgent/CyRevision.Build.Agent', 'libCyRevision.CyMcpNative.so'):
    if not (root / name).is_file():
        raise SystemExit(f'Incomplete Linux payload: {name}')
PY
rm -rf -- "$package_root" "$dependency_root"

cp "$repository_root/LICENSE" "$publish_directory/"
cp "$repository_root/README.md" "$publish_directory/"
install -m 0644 "$repository_root/src/CyRevision.Desktop/Assets/Branding/cyrevision-icon-512.png" "$publish_directory/cyrevision.png"
chmod +x "$publish_directory/CyRevision.Desktop"
chmod +x "$publish_directory/Cli/CyRevision.Cli"
chmod +x "$publish_directory/Agent/CyRevision.Discord.Agent"
chmod +x "$publish_directory/BuildAgent/CyRevision.Build.Agent"
find "$publish_directory" -type f -name '*.pdb' -delete
python3 "$repository_root/scripts/audit-release-privacy.py" --tree "$publish_directory"
if [[ "${CYREVISION_COMPILE_ONLY:-0}" == "1" ]]; then
  echo "Compiled payload: $publish_directory"
  exit 0
fi
python3 "$repository_root/scripts/package-cyinstaller-linux.py" --version "$version" \
  --app-dir "$publish_directory" --output "$release_root/cyinstaller-$rid" \
  --engine-dir "${CYINSTALLER_ENGINE_DIRECTORY:-$repository_root/.tools/cyinstaller-0.1.0/cyinstall-linux-x64}" \
  --engine-source "${CYINSTALLER_SOURCE_DIRECTORY:-$repository_root/../CyInstaller}"
echo "Managed Linux packages: $release_root/cyinstaller-$rid"
