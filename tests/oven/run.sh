#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
src=source/embedded/src/ces_ui
exe=$(mktemp "${TMPDIR:-/tmp}/ces-oven-test.XXXXXX")
trap 'rm -f "$exe"' EXIT
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Itests/oven -I"$src" \
    tests/oven/countdown.c "$src/ces_oven.c" "$src/ces_recipes.c" \
    "$src/ces_intent.c" "$src/ces_i18n.c" -o "$exe"
"$exe"
"$exe" restore
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Itests/oven -I"$src" \
    tests/oven/intent.c "$src/ces_intent.c" -o "$exe"
"$exe"
