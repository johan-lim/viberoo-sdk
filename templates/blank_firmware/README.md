# Blank Viberoo firmware

From the SDK repository root, run `make setup` once and then
`make -C templates/blank_firmware`. The output is
`templates/blank_firmware/build/blank_firmware.bin`.

Edit [src/main.cpp](src/main.cpp) to implement your instrument. For a new
project, copy this directory within `templates/` so the relative SDK and
dependency paths in the Makefile remain valid. See the root [README](../../README.md)
and [agent guide](../../AGENTS.md) for audio, MIDI, update and recovery rules.
