#!/usr/bin/env bash
# Run inside the corresponding-source directory; arguments are binary package names.
set -euo pipefail
mapfile -t sources < <(dpkg-query -W -f='${source:Package}=${source:Version}\n' "$@" | sort -u)
apt-get source --download-only "${sources[@]}"
runtime_revision=caf24f9f712084686bfc24a70b75e50df0aefb9c
runtime_source=type2-runtime-caf24f9.tar.gz
if [[ ! -f $runtime_source ]]; then
    scratch=$(mktemp -d)
    trap 'rm -rf -- "$scratch"' EXIT
    git -C "$scratch" init -q
    git -C "$scratch" fetch -q --depth=1 https://github.com/AppImage/type2-runtime "$runtime_revision"
    git -C "$scratch" archive --prefix=type2-runtime/ "$runtime_revision" | gzip >"$runtime_source"
fi
# Match the static FUSE sources pinned by the runtime's build scripts.
wget -q -nc https://github.com/libfuse/libfuse/releases/download/fuse-3.15.0/fuse-3.15.0.tar.xz
wget -q -nc -O squashfuse-0.5.2.tar.gz https://codeload.github.com/vasi/squashfuse/tar.gz/refs/tags/0.5.2 || test -s squashfuse-0.5.2.tar.gz
python3 - <<'PYTHON'
# Validate every archive listed by each authenticated Debian source control file.
import hashlib
from pathlib import Path
for control in Path('.').glob('*.dsc'):
    checks = control.read_text().split('Checksums-Sha256:\n',1)[1]
    for line in checks.splitlines():
        if not line.startswith(' '):
            break
        digest, size, name = line.split()
        archive = Path(name)
        with archive.open('rb') as stream:
            if archive.stat().st_size != int(size) or hashlib.file_digest(stream,'sha256').hexdigest() != digest:
                raise SystemExit(f'Source verification failed for {archive}')
PYTHON
echo '70589cfd5e1cff7ccd6ac91c86c01be340b227285c5e200baa284e401eea2ca0  fuse-3.15.0.tar.xz
db0238c5981dabbd80ee09ae15387f390091668ca060a7bc38047912491443d3  squashfuse-0.5.2.tar.gz' | sha256sum -c -
