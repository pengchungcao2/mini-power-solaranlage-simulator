#!/bin/sh
# Runs the house code of the scene painter outside the engine: the player's
# house in every style at both ends of each adjustable dimension, the second
# half of a pair, the neighbours and the resizable houses of the surroundings.
# Fails when faces of two colours share a plane in the open (closer than 2 mm)
# in a stock scene, or when a wall part shows above the roof surface.
# Usage: UE5/Tests/Eaves/check.sh [scene-filter]   (needs clang++ and python3)
#   python3 group.py $TMPDIR/eaves/all.txt pierce 1 -v      lists parts that pass through another, for review
#   EAVES_DUMP=d.txt check <scene>; python3 section.py d.txt y 100 -25 45 570 640 cut.png   draws a cut
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${TMPDIR:-/tmp}/eaves
mkdir -p "$out"
python3 "$here/extract.py" "$out"
clang++ -std=c++20 -O2 -I "$out" -I "$here/../FacadeCoplanar" -I "$here/../../Source/Solarwerk" "$here/main.cpp" -o "$out/check"
"$out/check" "$out/cover.txt" $1 > "$out/all.txt" 2> "$out/log.txt"
echo "scenes $(wc -l < "$out/log.txt")"
python3 "$here/group.py" "$out/all.txt" coplanar,proud 0
stock=$(grep -v " umgebung/" "$out/all.txt" | grep -c "^coplanar\|^proud" || true)
echo "stock scenes: $stock coplanar or proud findings"
[ "$stock" -eq 0 ]
