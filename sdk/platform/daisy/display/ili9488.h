#pragma once

#include <array>
#include <cstdint>

#include "daisy_seed.h"

namespace orbit::display
{
class Ili9488
{
  public:
    using ServiceCallback = void (*)(void* context);

    static constexpr std::uint16_t width  = 480;
    static constexpr std::uint16_t height = 320;

    struct Pins
    {
        daisy::Pin chip_select;
        daisy::Pin data_command;
        daisy::Pin reset;
        daisy::Pin clock;
        daisy::Pin mosi;
    };

    struct Rgb666
    {
        std::uint8_t red;
        std::uint8_t green;
        std::uint8_t blue;
    };

    bool Init(const Pins& pins);
    bool Fill(Rgb666 color);
    void SetUpdatesEnabled(bool enabled) { updates_enabled_ = enabled; }
    void SetServiceCallback(ServiceCallback callback, void* context)
    {
        service_callback_ = callback;
        service_context_  = context;
    }
    bool DrawRgb565Frame(const std::uint16_t* pixels);
    bool DrawRgb565Region(std::uint16_t       x,
                          std::uint16_t       y,
                          std::uint16_t       region_width,
                          std::uint16_t       region_height,
                          const std::uint16_t* pixels,
                          std::uint16_t       source_stride);

  private:
    bool WriteCommand(std::uint8_t command);
    bool WriteCommandData(std::uint8_t       command,
                          const std::uint8_t* data,
                          std::uint32_t       size);
    bool SetAddressWindow(std::uint16_t x0,
                          std::uint16_t y0,
                          std::uint16_t x1,
                          std::uint16_t y1);
    bool BeginMemoryWrite();
    bool WritePixelRows(const std::uint16_t* pixels,
                        std::uint16_t        row_width,
                        std::uint16_t        row_count,
                        std::uint16_t        source_stride);

    daisy::SpiHandle spi_;
    daisy::GPIO      chip_select_;
    daisy::GPIO      data_command_;
    daisy::GPIO      reset_;
    bool             updates_enabled_ = true;
    ServiceCallback  service_callback_ = nullptr;
    void*            service_context_  = nullptr;
    bool             measuring_frame_transfer_ = false;
    std::uint32_t    frame_transfer_cycles_ = 0;
    std::array<std::uint8_t, width * 3> line_buffer_{};
};
} // namespace orbit::display
