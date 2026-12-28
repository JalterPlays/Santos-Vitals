#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
CXX="${CXX:-x86_64-w64-mingw32-g++-posix}"
if ! command -v "$CXX" >/dev/null; then CXX=x86_64-w64-mingw32-g++; fi
json="${JSON_INCLUDE:-/usr/include}/nlohmann"
if [[ ! -f "$json/json.hpp" ]]; then
    echo "Install nlohmann-json3-dev or set JSON_INCLUDE to its include directory." >&2
    exit 1
fi
if [[ ! -d node_modules/@napi-rs/canvas ]]; then npm ci --ignore-scripts --no-fund --no-audit; fi
node assets.mjs
# Copy just the header-only library, never the host's system C/C++ headers.
mkdir -p build/include
cp -R "$json" build/include/
x86_64-w64-mingw32-windres --preprocessor="$CXX" --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED santos.rc -O coff -o build/resources.o
"$CXX" -std=c++17 -O2 -Wall -Wextra -Wpedantic -municode -mwindows -static -s -Ibuild/include \
    -Wl,--no-insert-timestamp,--nxcompat,--dynamicbase,--high-entropy-va \
    main.cpp install.cpp fetch.cpp release.cpp preferences.cpp build/resources.o -o build/SantosVitals.exe \
    -lgdiplus -lgdi32 -lwinmm -lshell32 -ldwmapi -lshcore -lwinhttp -lbcrypt -lversion -lshlwapi -lmsimg32 -lcomdlg32 -lcomctl32
