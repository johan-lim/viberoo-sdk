#include "controls/uart_midi_input.h"

namespace orbit::controls
{
void UartMidiInput::Init(daisy::Pin rx, daisy::Pin tx)
{
    daisy::MidiUartTransport::Config config;
    config.periph = daisy::UartHandler::Config::Peripheral::USART_1;
    config.rx = rx;
    // libDaisy configures MIDI UART as TX/RX. TX is reserved on D13 even
    // though this firmware currently exposes input only.
    config.tx = tx;
    InitTransport(config);
}
} // namespace orbit::controls
