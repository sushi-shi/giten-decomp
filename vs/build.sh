#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."

case "$1" in
    Retail) flags=() ;;
    Fixes)  flags=(--fixes) ;;
    *) exit 2 ;;
esac
out="build/vs/$1"
case "$2" in
    build) ;;
    clean) rm -rf -- "$out"; exit ;;
    rebuild) rm -rf -- "$out" ;;
    *) exit 2 ;;
esac

inputs="$PWD/build/local"
exec python3 build.py --out "$out" "${flags[@]}" \
    --toolchain "$inputs/toolchain" --exe "$inputs/DDS.EXE" \
    --runtime "$inputs/runtime/msvcrt.dll" --library "dxguid.lib=$inputs/lib/dxguid.lib"
