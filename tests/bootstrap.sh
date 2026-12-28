#!/bin/bash
# Verify a source bootstrap from a system C++ compiler, without a seed.
set -euo pipefail
cd "$(dirname "$0")/.."
case "$(uname -s)-$(uname -m)" in
  Darwin-arm64) target=a64-macos; defs=(-DFTL_ARCH_A64 -DFTL_OS_MACOS);;
  Linux-aarch64|Linux-arm64) target=a64-linux; defs=(-DFTL_ARCH_A64 -DFTL_OS_LINUX);;
  Linux-x86_64) target=x64-linux; defs=(-DFTL_ARCH_X64 -DFTL_OS_LINUX);;
  *) echo "unsupported bootstrap host" >&2; exit 2;;
esac
dir=$(mktemp -d "${TMPDIR:-/tmp}/ftlc-bootstrap.XXXXXXXX")
trap 'rm -rf "$dir"' EXIT
mkdir -p "$dir/gen" "$dir/second" "$dir/third"
export FTLC_NOCACHE=1
cxx=${CXX:-c++}
flags=(-std=c++23 -fsigned-char -w -Isrc -I"$dir/gen" "${defs[@]}")
host=(-O0 -Wno-narrowing "${flags[@]}")
if [[ $target == a64-macos ]]; then
  "$cxx" "${host[@]}" -DFTLC_SYSTEM_MALLOC -fsanitize=address,undefined \
    -fno-sanitize-recover=all tests/prefault.cpp -o "$dir/prefault"
  ASAN_OPTIONS=detect_container_overflow=1 "$dir/prefault"
fi
"$cxx" "${host[@]}" src/tools/mkembed.cpp -o "$dir/mkembed"
"$dir/mkembed" src "$dir/gen" "$target"
"$cxx" "${host[@]}" src/tools/mkimage.cpp -o "$dir/mkimage"
"$dir/mkimage" "$dir/gen/libimage.bin" "$dir/gen/libimage_embed.cpp"
"$cxx" "${host[@]}" src/unity.cpp -o "$dir/stage0"
# Exercise compiler discovery before FTLC's own libc is available.
export FTLC_CACHE_DIR="$dir/cache"
ln -s stage0 "$dir/compiler with spaces"
"$dir/compiler with spaces" run tests/a64-immediate.c
FTLC_NOCACHE=0 "$dir/stage0" --cache=on tests/a64-immediate.c -o "$dir/cached"
FTLC_NOCACHE=0 "$dir/stage0" --cache=on tests/a64-immediate.c -o "$dir/cached"
FTLC_NOCACHE=0 "$dir/stage0" --cache=stats | grep -Eq '^hits +1 of 2 lookups'
if [[ $target == x64-linux ]]; then flags+=(-march=x86-64); fi
"$dir/stage0" "${flags[@]}" -O3 src/unity.cpp -o "$dir/stage1"
"$dir/stage1" "${flags[@]}" -O3 src/unity.cpp -o "$dir/second/ftlc"
"$dir/second/ftlc" "${flags[@]}" -O3 src/unity.cpp -o "$dir/third/ftlc"
cmp "$dir/second/ftlc" "$dir/third/ftlc"
"$dir/third/ftlc" -O0 tests/a64-immediate.c -o "$dir/check"
"$dir/check"
"$dir/third/ftlc" run tests/a64-immediate.c
if [[ $target == a64-* ]]; then
  "$dir/third/ftlc" -O0 tests/a64-volatile.c -o "$dir/check"
  "$dir/check"
  "$dir/third/ftlc" run tests/a64-volatile.c
fi
echo "$target bootstrap passed, stages 2 and 3 are identical"
