#pragma once

#include <cstddef>
#include <cstdint>

namespace viberoo
{
struct Color
{
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;

    static constexpr Color Rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue)
    {
        return {red, green, blue};
    }
};

class Display
{
  public:
    static constexpr std::uint16_t Width = 480;
    static constexpr std::uint16_t Height = 320;

    virtual ~Display() = default;
    virtual void Clear(Color color) = 0;
    virtual void FillRect(std::uint16_t x, std::uint16_t y,
                          std::uint16_t width, std::uint16_t height,
                          Color color) = 0;
    virtual void DrawText(std::uint16_t x, std::uint16_t y,
                          const char* text, Color color) = 0;
    virtual void Refresh() = 0;
};
}
