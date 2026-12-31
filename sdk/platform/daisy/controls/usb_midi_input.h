#pragma once

#include "hid/usb_midi.h"
#include "controls/midi_input.h"

namespace orbit::controls
{
class UsbMidiInput : public MidiInput<daisy::MidiUsbTransport, true>
{
  public:
    void Init();
};
} // namespace orbit::controls
