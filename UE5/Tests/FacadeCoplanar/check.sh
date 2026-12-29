#!/bin/sh
# Runs the facade code of the player house outside the engine and lists faces
# of different colours that lie in one plane, face the same way and overlap.
# Usage: UE5/Tests/FacadeCoplanar/check.sh   (needs clang++ and python3)
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${TMPDIR:-/tmp}/facade-coplanar
mkdir -p "$out"
python3 "$here/extract.py" "$out"
clang++ -std=c++20 -O2 -I "$out" -I "$here" -I "$here/../../Source/Solarwerk" "$here/main.cpp" -o "$out/check"
status=0
for mode in "0" "1" "2" "0 1" "0 0"; do
    "$out/check" $mode > "$out/hits.txt"
    found=$(python3 "$here/group.py" "$out/hits.txt" 0.03 | grep -c total || true)
    echo "mode [$mode]: $found coplanar classes"
    python3 "$here/group.py" "$out/hits.txt" 0.03 | grep -A1 total || true
    # The plain test wall of the neighbour modes meets the door at the ground.
    [ "$found" -le 1 ] || status=1
done
exit $status
