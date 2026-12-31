# Viberoo SDK agent guide

Viberoo v1 is a Daisy Seed instrument with six contextual encoders and push
switches, NAV encoder and switch, nine panel buttons, a 480 × 320 LCD, 48 kHz
stereo audio, and USB/UART MIDI input.

Read [README.md](README.md) first. `make setup`, `make`, and `make test` are
the repository setup, build, and host-test commands. Binaries are generated
under each application's `build/` directory. Start with
`templates/blank_firmware/src/main.cpp` and use the public headers in
`sdk/include/viberoo/`. Do not include libDaisy or GPIO headers in application
code. The example is experimental.

Derive from `viberoo::Application` and pass the instance to
`viberoo::Platform::Run()`. Logical buttons are `Track1`, `Track2`, `Track3`,
`Track4`, `Edit`, `Play`, `Stop`, `Mode`, and `Shift`. Encoders use indices
0–5 with signed rotation deltas. `Display` supports `Clear`, `FillRect`,
`DrawText`, and `Refresh`; coordinates start at the top left.

`Init`, controls, MIDI, `Update`, and `Render` run in foreground context.
`ProcessAudio` runs in the audio callback: no allocation, locks, blocking,
logging, display, or file I/O. Use preallocated state and safe lock-free
communication between contexts. The current SDK passes 48-frame blocks at
48 kHz. Foreground callbacks must return promptly so the firmware update
command can be serviced.

The SDK merges USB and UART MIDI. `MidiMessage::source` identifies the input.
The current `status` is an internal event ordinal, not a MIDI status byte;
channel, controller, pitch-bend, and SysEx payloads are not forwarded.
Do not assume full MIDI support.

BOOT_SRAM uses a 480 KiB executable SRAM region, loaded from QSPI. External
SDRAM is 64 MiB, but the SDK does not yet expose a public buffer-placement
mechanism. Do not change linker addresses or reserved storage. The SDK
handles USB restart to the existing Daisy bootloader, but hung or malicious
code can defeat software recovery; retain the physical recovery path. Only
publish firmware after hardware testing.
