#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
zig=${ZIG:-zig}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mh=vendor/minhook
for file in buffer hook trampoline hde/hde32; do
  "$zig" cc -target x86-windows-gnu -O2 -DNDEBUG -c "$mh/src/$file.c" -o "$tmp/${file##*/}.o"
done
build_game() {
  mkdir -p "../Install/$2"
  "$zig" c++ -target x86-windows-gnu -std=c++17 -Wall -Wextra -O2 -DNDEBUG -D"$1" -I"$mh/include" -shared -s -Wl,--out-implib,"$tmp/$3.lib" \
    Emotes.cpp "$tmp"/*.o -luser32 -lkernel32 -o "../Install/$2/$3.asi"
}
build_game EM_VC "Vice City" ViceCityEmotes
build_game EM_III "GTA III" GTAIIIEmotes
