#!/bin/sh
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
out=$(mktemp -d "${TMPDIR:-/tmp}/shader-params.XXXXXX")
trap 'rm -rf "$out"' EXIT HUP INT TERM
glsl="$here/../../../skeleton/SYSTEM/tg5040/shaders/PT_SkyWalker541.glsl"
for flags in "" "-fsanitize=address,undefined -fno-omit-frame-pointer"; do
    ${CC:-cc} -std=gnu99 -Wall -Wextra -Werror $flags "$here/shader_params_test.c" -o "$out/test"
    "$out/test" "$glsl"
done
