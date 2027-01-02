#!/bin/bash
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SLUCAJ="${1:-ispravni}"

case "$SLUCAJ" in
    ispravni|prazna|ostecena|dupla|veza|prosirenje|zaglavlje)
        ;;
    *)
        echo "Nepoznat testni slucaj."
        exit 2
        ;;
esac

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

mkdir "$TMP/podaci"

cp "$ROOT/probni_podaci/ispravni/"*.txt "$TMP/podaci/"
cp "$ROOT/probni_podaci/$SLUCAJ/"*.txt "$TMP/podaci/"

if [ "${2:-}" = "asan" ]; then
    cd "$ROOT"
    cc -std=c17 -Wall -Wextra -pedantic \
        -g -fsanitize=address,undefined \
        -fno-omit-frame-pointer src/*.c -o "$TMP/agencija"
else
    make -C "$ROOT"
    cp "$ROOT/agencija" "$TMP/agencija"
fi

cd "$TMP"

echo "Testni slucaj: $SLUCAJ"

./agencija