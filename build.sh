#!/bin/bash
# Builds the launcher and every topic's demo.cpp, then starts the hub.
# Only rebuilds what changed. Use ./build.sh -f to force a full rebuild.
cd "$(dirname "$0")"
FLAGS="-std=c++17 -Wall -Wextra -g3"
LIBS="-lsfml-graphics -lsfml-window -lsfml-system"
FORCE=0
[[ "$1" == "-f" ]] && FORCE=1

build() {  # build <source> <output>
    if [[ $FORCE == 1 || ! -f "$2" || "$1" -nt "$2" ]]; then
        echo "Building $1"
        g++ $FLAGS "$1" -o "$2" $LIBS || { echo "FAILED: $1"; return 1; }
    fi
}

build launcher/main.cpp launcher/launcher || exit 1
for dir in topics/*/; do
    # one broken topic must not stop the others (or the launcher) from building
    [[ -f "${dir}demo.cpp" ]] && build "${dir}demo.cpp" "${dir}demo"
done
./launcher/launcher
