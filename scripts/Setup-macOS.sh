#!/bin/sh
set -eu
cd "$(dirname "$0")/.."

for tool in git premake5; do
    command -v "$tool" >/dev/null 2>&1 || { printf '%s is required on PATH.\n' "$tool" >&2; exit 1; }
done

raylibRevision=$(cat vendor/raylib-revision.txt)
if [ ! -e vendor/raylib ]; then
    git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git vendor/raylib
fi

if [ ! -e vendor/raylib/.git ] || [ "$(git -C vendor/raylib rev-parse HEAD)" != "$raylibRevision" ]; then
    printf 'Expected Raylib 5.5 at %s in vendor/raylib.\n' "$raylibRevision" >&2
    exit 1
fi

premake5 --os=macosx gmake
