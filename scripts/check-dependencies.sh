#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
daisy=$1
daisysp=$2

if [ "$(git -C "$daisy" rev-parse HEAD)" != cc146d5065dd8286078a662e2830bf820c37a612 ]; then
    echo "Wrong libDaisy revision; see README.md." >&2
    exit 1
fi
if [ "$(git -C "$daisysp" rev-parse HEAD)" != 599511b740f8f3a9b8db72a0642aa45b8a23c3a3 ]; then
    echo "Wrong DaisySP revision; see README.md." >&2
    exit 1
fi
if ! git -C "$daisy" apply --reverse --check "$root/patches/libdaisy-usb.patch"; then
    echo "The tested libDaisy USB patch is missing; run make setup." >&2
    exit 1
fi
