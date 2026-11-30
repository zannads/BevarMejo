#!/bin/bash
# Usage: ./install-bemelib.sh [beme_v] [dest_dir]
#   beme_v    BEME build under bemelib/builds/releases (default: latest)
#   dest_dir  folder name under releases/ (default: beme_v; "latest" -> LATEST_VERSION)
# Set QUIET_EPANET=true to package the quiet build.
set -euo pipefail

# resolve paths relative to the script so it can be run from anywhere
cd "$(dirname "${BASH_SOURCE[0]}")"

beme_v="${1:-latest}"
dest="${2:-}"

suffix=""
[ "${QUIET_EPANET:-}" = true ] && suffix="-quiet"

if [ -z "$dest" ]; then
    dest="$beme_v"
    # Read `version` from bemelib/vcpkg.json and parse it
    [ "$dest" = latest ] && dest="$(jq -er '.version | select(type == "string" and length > 0)' ../bemelib/vcpkg.json)"
fi

beme_src="../bemelib/builds/releases/${beme_v}${suffix}/cli"
epanet_src="../bemelib/extern/EPANET${suffix}/build/lib"
out="../releases/beme-${dest}-macos-arm64${suffix}"

for p in "$beme_src" "$epanet_src"; do
    [ -d "$p" ] || { echo "error: missing directory $p" >&2; exit 1; }
done

echo "BEME    : $beme_src"
echo "EPANET  : $epanet_src"
echo "Output  : $out"

mkdir -p "$out"/{bin,lib}
cp "$beme_src"/beme-* "$out/bin/"
cp "$epanet_src/libepanet2.dylib" "$out/lib/"

echo "Done."
