#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -O2 -Wall -Wextra tests/dances.cpp -o "$tmp/dances" && "$tmp/dances" "../Install/Vice City/EmoteDances/"*.dance
