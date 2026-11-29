# Creating a CyRevision release

Application packages are self-contained. Git/Git LFS remain external requirements; optional Syncthing runtimes are included. The CLI and agents ship beside the desktop application. Preserve all license notices and the complete generated `Documentation` directory.

## Available targets

Windows x64 ships Native V2 and Classic, an offline `.exe`, web setup and autonomous portable ZIP. Ubuntu 24.04 Linux x64 ships Classic, `.run`, `.deb`, web setup and autonomous portable ZIP. macOS/ARM64 remain source targets and require their own compatible build/test environment; do not relabel an older download as a new release.

Use the [CyInstaller integration guide](cyinstaller-integration.md) for the exact manifest, engine pins, keyless GitHub policy, portable data and first migration. Existing signed installations cannot downgrade trust through ordinary update.

## Build and validate locally

```powershell
./scripts/build-release.ps1 -Version 0.1.38
```

```sh
bash scripts/build-linux-release.sh 0.1.38 linux-x64
```

Use the target platform's pinned CyInstaller CLI/UI. Windows needs .NET 9, Visual Studio C++ desktop tools and CMake. Linux needs .NET 9, Node.js 22+, CMake/C++20, libcurl development files, dpkg-deb and .NET 8 for tests. Builders compile the pinned CyMCPSDK bridge and include its notices; native Windows builds validate the CyUI source snapshot. A fresh version/output directory is required. No signing key is used.

Run `node .CyDocBuild/build.mjs`, `node .CyDocBuild/build.mjs --check`, the documentation tests and the real installer/update/portable acceptance tests. Keep candidate packages and reports outside the public asset directory. Portable user ZIPs and portable update payloads are different assets; publish both.

## Publish without Actions

For a packaging correction with unchanged application binaries, keep the version and reuse the verified payloads instead of invoking the build commands above. Refresh packaged documentation, regenerate each target's setup/portable assets and combined metadata, and verify unchanged executable/library hashes. Test default and custom destinations as well as a controlled uninstall/reinstall with retained data. Replace the assets of the existing release after validation; preserve its original tag and Git history, and push the packaging correction to `main`. Do not represent a same-version repack as an automatic relocation or a new application update.

Inspect all workflow triggers. Record their current states, temporarily disable only active workflows matching the push/tag/release and restore exactly those states after publication. Use `[skip ci]` for compatible commit events. Never dispatch a workflow during local publication.

Commit reviewed sources with the maintainer's noreply identity, build from that source, tag the release commit and push without rewriting history. Upload every generated platform asset with one common `cyinstaller.json`, `update.json` and `SHA256SUMS.txt`. Verify local hashes against GitHub asset digests before publishing. Only then remove the obsolete releases explicitly requested by the maintainer, preserving necessary trust documents. The Pages deployment is separate; skipping Actions does not update the hosted showcase automatically.
