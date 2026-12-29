#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for test in sync dances; do
  g++ -std=c++17 -O2 -Wall -Wextra "tests/$test.cpp" -o "$tmp/$test"
  "$tmp/$test" "../Install/Vice City/EmoteDances/"*.dance
done
