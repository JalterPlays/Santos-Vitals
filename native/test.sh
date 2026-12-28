#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
cxx="${HOST_CXX:-g++}"
flags=(-std=c++17 -O2 -Wall -Wextra -Wpedantic)
"$cxx" "${flags[@]}" test_timer.cpp -o build/test_timer
./build/test_timer
"$cxx" "${flags[@]}" -I"${JSON_INCLUDE:-/usr/include}" test_release.cpp release.cpp -o build/test_release
./build/test_release
echo "Timer and release selection tests passed."
