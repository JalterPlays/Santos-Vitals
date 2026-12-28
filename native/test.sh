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
"$cxx" "${flags[@]}" -I"${JSON_INCLUDE:-/usr/include}" test_preferences.cpp preferences.cpp -o build/test_preferences
./build/test_preferences
echo "Profile and preferences tests passed."
"$cxx" "${flags[@]}" test_chime.cpp -o build/test_chime
./build/test_chime
echo "WAV decoding and volume tests passed."
"$cxx" "${flags[@]}" test_handoff.cpp -o build/test_handoff
./build/test_handoff
echo "Updater session handoff tests passed."
"$cxx" "${flags[@]}" test_sequences.cpp -o build/test_sequences
./build/test_sequences
echo "300,000 mixed timer and update operations passed."
