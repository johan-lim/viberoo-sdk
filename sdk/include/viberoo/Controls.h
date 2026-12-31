#pragma once

#include <cstddef>
#include <cstdint>

namespace viberoo
{
constexpr std::size_t encoder_count = 6;

enum class Button : std::uint8_t
{
    Track1,
    Track2,
    Track3,
    Track4,
    Edit,
    Play,
    Stop,
    Mode,
    Shift,
};

struct Controls
{
    static constexpr std::size_t EncoderCount = encoder_count;
    virtual ~Controls() = default;
    virtual bool IsButtonHeld(Button button) const = 0;
};

struct MidiMessage
{
    std::uint8_t status;
    std::uint8_t data1;
    std::uint8_t data2;
    std::uint8_t cable;
    enum class Source : std::uint8_t { Usb, Uart };
    Source source;
};
}
