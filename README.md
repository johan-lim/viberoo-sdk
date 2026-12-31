# Viberoo SDK

[![Viberoo Seeq hardware instrument product render](docs/images/seeq-angle.png)](https://viberoo.se/)

Discover Viberoo at [viberoo.se](https://viberoo.se/).

Build standalone instruments for Viberoo v1: six rotary encoders with
switches, a NAV encoder, nine panel buttons, a 480 × 320 LCD, stereo audio,
and USB and UART MIDI. The SDK handles the hardware; your application supplies
the instrument.

This is an experimental SDK, not a finished release. See [AGENTS.md](AGENTS.md)
for API and real-time restrictions.

## Get started

You need Git, GNU Make, an Arm bare-metal GCC toolchain (`arm-none-eabi-gcc`,
`arm-none-eabi-g++`, `arm-none-eabi-objcopy`), a host C++ compiler for tests,
and initialized recursive Git submodules.

```sh
git clone --recursive <sdk-repository-url>
cd viberoo-sdk
make setup
make
make test
```

`make setup` initializes the pinned dependencies and applies
`patches/libdaisy-usb.patch`, which contains the USB changes used by the
tested firmware. It refuses to patch an incompatible libDaisy revision.
Builds verify both top-level dependency revisions and the patch. Do not edit
the submodules if you need a reproducible build.

- Minimal starter: [templates/blank_firmware/src/main.cpp](templates/blank_firmware/src/main.cpp)
- Example synth: [examples/example_synth/main.cpp](examples/example_synth/main.cpp)
- Starter output: `templates/blank_firmware/build/blank_firmware.bin`
- Example output: `examples/example_synth/build/example_synth.bin`

To also generate release metadata and a SHA-256 checksum alongside a binary,
run `make -C examples/example_synth release` or
`make -C templates/blank_firmware release`. Review and update the
application's `firmware.json` before distributing it.

Edit the starter in place or copy it **within** `templates/` before building
with `make -C templates/your_project`. Its Makefile assumes this repository
layout; it is not yet a standalone project that builds outside the SDK.

## Flashing and recovery

Use the existing Viberoo web updater with a trusted BOOT_SRAM `.bin`. The SDK
handles the companion app's USB MIDI restart command when the application runs
through `viberoo::Platform::Run()`. Do not replace the runtime or take over
USB. Foreground callbacks must return promptly.

The application image is written to QSPI at `0x90040000`; the Daisy bootloader
copies it to executable SRAM. A faulty application can hang or interfere with
software restart. Keep physical BOOT/RESET recovery accessible. The web
updater's image checks do not prove safety or authenticity. Test every
firmware and recovery path on hardware before publishing it.

## Status and licensing

The owner has reported successful USB reflashing on hardware. This does not
validate every SDK feature or recovery scenario. MIDI forwarding is limited;
see [AGENTS.md](AGENTS.md). Dependency licenses and outstanding publication
decisions are in [docs/LICENSING.md](docs/LICENSING.md).
