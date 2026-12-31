#pragma once

#include <array>
#include <cstdint>

#include "daisy_seed.h"
#include "platform/daisy/Pins.h"

namespace orbit
{
namespace hardware_pins
{
// Compatibility aliases: the SDK owns the authoritative PCB mapping.
constexpr daisy::Pin nav_clock = viberoo::platform::daisy::nav_clock;
constexpr daisy::Pin nav_data = viberoo::platform::daisy::nav_data;
constexpr daisy::Pin nav_button = viberoo::platform::daisy::nav_button;
constexpr daisy::Pin hc165_data = viberoo::platform::daisy::hc165_data;
constexpr daisy::Pin lcd_reset = viberoo::platform::daisy::lcd_reset;
constexpr daisy::Pin lcd_data_command = viberoo::platform::daisy::lcd_data_command;
constexpr daisy::Pin lcd_chip_select = viberoo::platform::daisy::lcd_chip_select;
constexpr daisy::Pin lcd_clock = viberoo::platform::daisy::lcd_clock;
constexpr daisy::Pin lcd_mosi = viberoo::platform::daisy::lcd_mosi;
constexpr daisy::Pin hc165_clock = viberoo::platform::daisy::hc165_clock;
constexpr daisy::Pin hc165_load = viberoo::platform::daisy::hc165_load;
constexpr daisy::Pin midi_uart_tx = viberoo::platform::daisy::midi_uart_tx;
constexpr daisy::Pin midi_uart_rx = viberoo::platform::daisy::midi_uart_rx;

// Logical input identifiers also give the debounced pressed-state mask its
// stable bit assignments.
enum class PanelInput : std::uint8_t
{
    EncoderSw1 = 0,
    EncoderSw2,
    EncoderSw3,
    EncoderSw4,
    EncoderSw5,
    EncoderSw6,
    Track1,
    Track2,
    Track3,
    Track4,
    Edit,
    Play,
    Stop,
    Mode,
    Shift,
    Reserved,
};

enum class Hc165Chip : std::uint8_t
{
    U2,
    U3,
};

struct Hc165InputMapping
{
    Hc165Chip chip;
    std::uint8_t pin;
    PanelInput input;
};

// Physical parallel-input map, in U2 D0-D7 then U3 D0-D7 order.
constexpr std::array<Hc165InputMapping, 16> hc165_input_mapping = {{
    {Hc165Chip::U2, 0, PanelInput::EncoderSw1},
    {Hc165Chip::U2, 1, PanelInput::EncoderSw2},
    {Hc165Chip::U2, 2, PanelInput::EncoderSw3},
    {Hc165Chip::U2, 3, PanelInput::EncoderSw4},
    {Hc165Chip::U2, 4, PanelInput::EncoderSw5},
    {Hc165Chip::U2, 5, PanelInput::EncoderSw6},
    {Hc165Chip::U2, 6, PanelInput::Track1},
    {Hc165Chip::U2, 7, PanelInput::Track2},
    {Hc165Chip::U3, 0, PanelInput::Track3},
    {Hc165Chip::U3, 1, PanelInput::Track4},
    {Hc165Chip::U3, 2, PanelInput::Edit},
    {Hc165Chip::U3, 3, PanelInput::Play},
    {Hc165Chip::U3, 4, PanelInput::Stop},
    {Hc165Chip::U3, 5, PanelInput::Mode},
    {Hc165Chip::U3, 6, PanelInput::Shift},
    {Hc165Chip::U3, 7, PanelInput::Reserved},
}};

// Encoder order follows the PCB labels: SW1 is the pair on D25/D26.
constexpr std::array<daisy::Pin, 6> soft_encoder_a
    = viberoo::platform::daisy::soft_encoder_a;
constexpr std::array<daisy::Pin, 6> soft_encoder_b
    = viberoo::platform::daisy::soft_encoder_b;
constexpr std::array<bool, 6> soft_encoder_reversed
    = {{false, false, false, false, false, false}};

} // namespace hardware_pins
} // namespace orbit
