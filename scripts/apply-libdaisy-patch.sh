#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
daisy="$root/third_party/libDaisy"
patch="$root/patches/libdaisy-usb.patch"
expected=cc146d5065dd8286078a662e2830bf820c37a612

actual=$(git -C "$daisy" rev-parse HEAD)
if [ "$actual" != "$expected" ]; then
    echo "libDaisy revision $actual does not match required $expected." >&2
    exit 1
fi

if git -C "$daisy" apply --reverse --check "$patch" >/dev/null 2>&1; then
    echo "libDaisy USB patch is already applied."
elif git -C "$daisy" apply --check "$patch"; then
    git -C "$daisy" apply "$patch"
    echo "Applied libDaisy USB patch."
else
    echo "Cannot apply libDaisy USB patch; inspect local changes." >&2
    exit 1
fi
