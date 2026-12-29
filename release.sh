#!/bin/bash
# frank-arcade — release images: ./release.sh [A.BB]
# Output: release/m2_frank-arcade-<machine>_A_BB.uf2 (the console on the UART: the native USB is the host)
# SPDX-License-Identifier: GPL-3.0-or-later
set -e
cd "$(dirname "$0")"
MACHINES="tmnt umk3 sf2ce avsp 1942 1943 ghouls strider ffight 1941 mercs msword captcomm knights kod wof dino punisher slammast ddtod 19xx batcir 1944 ssf2 ssf2t xmvsf vsav mvsc sfa3 mk nbajam mk2 mk3 ssriders tmnt2 xmen"
[ -n "$1" ] && echo "$1" > version.txt
V=$(tr -d '[:space:]' < version.txt); V=${V//./_}
mkdir -p release
for b in M2; do
    l=$(echo "$b" | tr A-Z a-z)
    ./build.sh "$b" $MACHINES -clean -uart >/dev/null
    for m in $MACHINES; do
        cp "build-$l-uart/${l}_frank-arcade-$m.uf2" "release/${l}_frank-arcade-${m}_$V.uf2"
        echo "release/${l}_frank-arcade-${m}_$V.uf2"
    done
done
