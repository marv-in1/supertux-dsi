#!/bin/bash
# ============================================================================
# setup-dev-env.sh - Sudo-freie Entwicklungsumgebung fuer SuperTux DSi
# ============================================================================
# Reproduziert die komplette Toolchain-Umgebung OHNE root-Rechte.
# Alles laeuft im Projektordner (+ /tmp/w als technischer Hilfsordner).
#
# Was hier passiert:
#   1. BlocksDS-SDK (v2.0.2, Wonderful-GCC 16.2) aus dem offiziellen
#      Docker-Image skylyrac/blocksds:slim-latest laden (Registry-API,
#      ohne Docker) und nach .sdk/blocksds entpacken.
#   2. Die musl-gelinkten Toolchain-Binaries sind auf den Interpreter
#      /opt/wonderful/lib/ld-musl-x86_64.so.1 festgenagelt. Wir patchen
#      PT_INTERP auf /tmp/w/ld-musl-x86_64.so.1 und den RUNPATH auf /tmp/w,
#      und legen Loader + Libs dorthin.
#   3. Wrapper-Skripte in .sdk/wrap/ reinigen die Umgebung (LD_LIBRARY_PATH
#      der Desktop-App darf nicht in die musl-Tools leaken).
#   4. melonDS aus master bauen: NUR master hat den DSi-Direct-Boot ohne
#      BIOS/NAND-Dumps (PR #2523, eingebaute FreeBIOS-DSi). Das 1.1-Release
#      verlangt noch echte Dumps!
#
# Voraussetzungen: git, curl, python3, cmake, make, g++, qt6-base-dev,
#                  xdotool, xwd, PIL (fuer Test-Screenshots)
# ============================================================================
set -euo pipefail
cd "$(dirname "$0")/.."
PROJ="$PWD"

echo "== 1/5 BlocksDS-SDK aus Docker-Image laden =="
if [ ! -d .sdk/blocksds/opt/wonderful ]; then
    mkdir -p .sdk/blocksds
    TOKEN=$(curl -s "https://auth.docker.io/token?service=registry.docker.io&scope=repository:skylyrac/blocksds:pull" \
        | python3 -c "import json,sys; print(json.load(sys.stdin)['token'])")
    # amd64-Manifest holen
    INDEX=$(curl -s -H "Authorization: Bearer $TOKEN" \
        -H "Accept: application/vnd.oci.image.index.v1+json, application/vnd.docker.distribution.manifest.list.v2+json" \
        "https://registry-1.docker.io/v2/skylyrac/blocksds/manifests/slim-latest")
    AMD64=$(echo "$INDEX" | python3 -c "
import json,sys
d = json.load(sys.stdin)
for m in d['manifests']:
    p = m.get('platform', {})
    if p.get('os') == 'linux' and p.get('architecture') == 'amd64':
        print(m['digest']); break
")
    MANIFEST=$(curl -s -H "Authorization: Bearer $TOKEN" \
        -H "Accept: application/vnd.oci.image.manifest.v1+json, application/vnd.docker.distribution.manifest.v2+json" \
        "https://registry-1.docker.io/v2/skylyrac/blocksds/manifests/$AMD64")
    echo "$MANIFEST" | python3 -c "
import json, sys, subprocess, os
tok = sys.argv[1]
d = json.load(sys.stdin)
for l in d['layers']:
    url = 'https://registry-1.docker.io/v2/skylyrac/blocksds/blobs/' + l['digest']
    subprocess.run(['curl', '-sL', '-H', f'Authorization: Bearer {tok}', url, '-o', '/tmp/blocksds_layer.tgz'], check=True)
    subprocess.run(['tar', '-xzf', '/tmp/blocksds_layer.tgz', '-C', '.sdk/blocksds'], check=True)
    os.remove('/tmp/blocksds_layer.tgz')
print('Layer entpackt')
" "$TOKEN"
else
    echo "   bereits vorhanden"
fi

echo "== 2/5 /tmp/w anlegen (Loader, Libs, Symlinks) =="
mkdir -p /tmp/w
cp -f .sdk/blocksds/opt/wonderful/lib/ld-musl-x86_64.so.1 /tmp/w/ || true
cp -f .sdk/blocksds/opt/wonderful/lib/*.so* /tmp/w/ 2>/dev/null || true
# space-freier Symlink auf die SDK (der Projektpfad enthaelt ein Leerzeichen!)
ln -sfn "$PROJ/.sdk/blocksds/opt/wonderful/thirdparty/blocksds/core" /tmp/w/blocksds

echo "== 3/5 ELF-Binaries patchen (PT_INTERP + RUNPATH) =="
python3 tools/patch-elfs.py .sdk/blocksds/opt/wonderful

echo "== 4/5 Wrapper + sdk-env.sh =="
# (bereits im Repo versioniert: .sdk/wrap/*, sdk-env.sh)

echo "== 5/5 Fertig. Aktivieren mit: source sdk-env.sh =="
echo "   Test:   source sdk-env.sh && arm-none-eabi-gcc --version"
echo "   Build:  cd test/dsi_test && source ../../sdk-env.sh && make"
