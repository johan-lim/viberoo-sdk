#include "controls/usb_midi_input.h"

#include "daisy_seed.h"

namespace orbit::controls
{
void UsbMidiInput::Init()
{
    daisy::MidiUsbTransport::Config config;
    config.periph = daisy::MidiUsbTransport::Config::INTERNAL;
    InitTransport(config);
}
} // namespace orbit::controls
