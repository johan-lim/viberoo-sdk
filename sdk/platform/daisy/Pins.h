#pragma once

#include <array>

#include "daisy_seed.h"

namespace viberoo::platform::daisy
{
constexpr ::daisy::Pin nav_clock = ::daisy::seed::D1;
constexpr ::daisy::Pin nav_data = ::daisy::seed::D2;
constexpr ::daisy::Pin nav_button = ::daisy::seed::D3;
constexpr ::daisy::Pin hc165_data = ::daisy::seed::D4;
constexpr ::daisy::Pin lcd_reset = ::daisy::seed::D5;
constexpr ::daisy::Pin lcd_data_command = ::daisy::seed::D6;
constexpr ::daisy::Pin lcd_chip_select = ::daisy::seed::D7;
constexpr ::daisy::Pin lcd_clock = ::daisy::seed::D8;
constexpr ::daisy::Pin lcd_mosi = ::daisy::seed::D10;
constexpr ::daisy::Pin hc165_clock = ::daisy::seed::D11;
constexpr ::daisy::Pin hc165_load = ::daisy::seed::D12;
constexpr ::daisy::Pin midi_uart_tx = ::daisy::seed::D13;
constexpr ::daisy::Pin midi_uart_rx = ::daisy::seed::D14;

constexpr std::array<::daisy::Pin, 6> soft_encoder_a = {{
    ::daisy::seed::D25, ::daisy::seed::D15, ::daisy::seed::D17,
    ::daisy::seed::D19, ::daisy::seed::D21, ::daisy::seed::D23,
}};
constexpr std::array<::daisy::Pin, 6> soft_encoder_b = {{
    ::daisy::seed::D26, ::daisy::seed::D16, ::daisy::seed::D18,
    ::daisy::seed::D20, ::daisy::seed::D22, ::daisy::seed::D24,
}};
}
