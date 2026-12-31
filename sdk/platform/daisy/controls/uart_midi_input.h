#pragma once

#include "controls/midi_input.h"
#include "hid/midi.h"

namespace orbit::controls
{
class UartMidiInput : public MidiInput<daisy::MidiUartTransport>
{
  public:
    void Init(daisy::Pin rx, daisy::Pin tx);
};
} // namespace orbit::controls
