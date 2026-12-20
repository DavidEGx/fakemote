#!/bin/sh
# Stage the patched driver outside the pinned third-party submodule.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
src=$root/embedded-game-controller
dest=${1:-"$root/build-2c/egc"}
test -f "$src/embedded-game-controller/egc.c" || {
    echo 'Run git submodule update --init --recursive first' >&2
    exit 1
}
mkdir -p "$dest"
dest=$(cd "$dest" && pwd)
test "$dest" != "$src" || exit 1
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
cp -R "$src/CMakeLists.txt" "$src/cios-lib" "$src/embedded-game-controller" "$stage/"
patch=$root/patches/egc-ultimate2c.patch
export GIT_CEILING_DIRECTORIES="${stage%/*}"
if ! git -C "$stage" apply --no-index --reverse --check "$patch" 2>/dev/null; then
    git -C "$stage" apply --no-index "$patch"
fi
cp -R "$stage/." "$dest/"
