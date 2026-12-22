#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT/build/host-gnss-tests"

if [[ -z "${CXX:-}" ]] && command -v g++ >/dev/null 2>&1; then
  export CXX=g++
fi

cmake -S "$ROOT/tools/gnss_core_tests" -B "$BUILD_DIR"
cmake --build "$BUILD_DIR"
"$BUILD_DIR/gnss_core_tests"
