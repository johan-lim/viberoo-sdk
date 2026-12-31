#include "display/ili9488.h"

#include <algorithm>

namespace viberoo::platform::daisy::lcd_diagnostics
{
#if VIBEROO_LCD_DIAGNOSTICS
inline std::uint32_t CycleCounter() { return DWT->CYCCNT; }
void RecordTransfer(std::uint32_t cycles);
#else
inline std::uint32_t CycleCounter() { return 0; }
inline void RecordTransfer(std::uint32_t) {}
#endif
}
#include <array>
#include <cstddef>

#include "dev/sdram.h"

namespace orbit::display
{
namespace
{
using daisy::SpiHandle;

constexpr std::uint32_t spi_timeout_ms = 1000;

using ScreenCache = std::array<std::uint16_t,
                               Ili9488::width * Ili9488::height>;
DSY_SDRAM_BSS ScreenCache screen_cache;
bool                       screen_cache_valid = false;

struct InitCommand
{
    std::uint8_t                    command;
    const std::uint8_t*             data;
    std::uint8_t                    size;
    std::uint16_t                   delay_ms;
};

constexpr std::uint8_t positive_gamma[] = {
    0x00, 0x03, 0x09, 0x08, 0x16, 0x0A, 0x3F, 0x78,
    0x4C, 0x09, 0x0A, 0x08, 0x16, 0x1A, 0x0F,
};
constexpr std::uint8_t negative_gamma[] = {
    0x00, 0x16, 0x19, 0x03, 0x0F, 0x05, 0x32, 0x45,
    0x46, 0x04, 0x0E, 0x0D, 0x35, 0x37, 0x0F,
};
constexpr std::uint8_t power_control_1[] = {0x17, 0x15};
constexpr std::uint8_t power_control_2[] = {0x41};
constexpr std::uint8_t vcom_control[]    = {0x00, 0x12, 0x80};
// Memory-access control: row/column exchange keeps the 480x320 landscape
// coordinate system; reversing both axes rotates the mounted panel 180 degrees.
constexpr std::uint8_t memory_access[]   = {0xE8};
// ILI9488 18-bit/pixel interface: one byte each for R, G, and B (top six bits).
constexpr std::uint8_t pixel_format[] = {0x66};
constexpr std::uint8_t interface_mode[] = {0x00};
constexpr std::uint8_t frame_rate[]     = {0xA0};
constexpr std::uint8_t inversion[]      = {0x02};
constexpr std::uint8_t display_function[] = {0x02, 0x02, 0x3B};
constexpr std::uint8_t entry_mode[]       = {0xC6};
constexpr std::uint8_t adjust_control[]   = {0xA9, 0x51, 0x2C, 0x82};

constexpr InitCommand init_sequence[] = {
    {0xE0, positive_gamma, sizeof(positive_gamma), 0},
    {0xE1, negative_gamma, sizeof(negative_gamma), 0},
    {0xC0, power_control_1, sizeof(power_control_1), 0},
    {0xC1, power_control_2, sizeof(power_control_2), 0},
    {0xC5, vcom_control, sizeof(vcom_control), 0},
    {0x36, memory_access, sizeof(memory_access), 0},
    {0x3A, pixel_format, sizeof(pixel_format), 0},
    {0xB0, interface_mode, sizeof(interface_mode), 0},
    {0xB1, frame_rate, sizeof(frame_rate), 0},
    {0xB4, inversion, sizeof(inversion), 0},
    {0xB6, display_function, sizeof(display_function), 0},
    {0xB7, entry_mode, sizeof(entry_mode), 0},
    {0xF7, adjust_control, sizeof(adjust_control), 0},
    {0x11, nullptr, 0, 150}, // Sleep out
    {0x29, nullptr, 0, 25},  // Display on
};
} // namespace

bool Ili9488::Init(const Pins& pins)
{
    chip_select_.Init(pins.chip_select, daisy::GPIO::Mode::OUTPUT);
    data_command_.Init(pins.data_command, daisy::GPIO::Mode::OUTPUT);
    reset_.Init(pins.reset, daisy::GPIO::Mode::OUTPUT);
    chip_select_.Write(true);
    data_command_.Write(true);
    reset_.Write(true);

    SpiHandle::Config config;
    config.periph              = SpiHandle::Config::Peripheral::SPI_1;
    config.mode                = SpiHandle::Config::Mode::MASTER;
    config.direction           = SpiHandle::Config::Direction::TWO_LINES_TX_ONLY;
    config.datasize            = 8;
    config.clock_polarity      = SpiHandle::Config::ClockPolarity::LOW;
    config.clock_phase         = SpiHandle::Config::ClockPhase::ONE_EDGE;
    config.nss                 = SpiHandle::Config::NSS::SOFT;
    // Trial the likely PCB-rate setting: 25 MHz SPI base / 2 = about 12.5 MHz.
    // Verify signal integrity on the current breadboard wiring before treating
    // this as the new known-good rate.
    config.baud_prescaler      = SpiHandle::Config::BaudPrescaler::PS_2;
    config.pin_config.sclk     = pins.clock;
    config.pin_config.miso     = daisy::Pin();
    config.pin_config.mosi     = pins.mosi;
    config.pin_config.nss      = daisy::Pin();
    if(spi_.Init(config) != SpiHandle::Result::OK)
        return false;

    reset_.Write(true);
    daisy::System::Delay(5);
    reset_.Write(false);
    daisy::System::Delay(20);
    reset_.Write(true);
    daisy::System::Delay(150);

    if(!WriteCommand(0x01)) // Software reset
        return false;
    daisy::System::Delay(10);

    for(const auto& item : init_sequence)
    {
        if(!WriteCommandData(item.command, item.data, item.size))
            return false;
        if(item.delay_ms > 0)
            daisy::System::Delay(item.delay_ms);
    }
    return true;
}

bool Ili9488::Fill(Rgb666 color)
{
    if(!SetAddressWindow(0, 0, width - 1, height - 1))
        return false;

    color.red &= 0xFC;
    color.green &= 0xFC;
    color.blue &= 0xFC;
    for(std::size_t pixel = 0; pixel < width; ++pixel)
    {
        line_buffer_[pixel * 3]     = color.red;
        line_buffer_[pixel * 3 + 1] = color.green;
        line_buffer_[pixel * 3 + 2] = color.blue;
    }

    chip_select_.Write(false);
    data_command_.Write(false);
    std::uint8_t memory_write = 0x2C;
    if(spi_.BlockingTransmit(&memory_write, 1, spi_timeout_ms)
       != SpiHandle::Result::OK)
    {
        chip_select_.Write(true);
        return false;
    }
    data_command_.Write(true);
    for(std::uint16_t y = 0; y < height; ++y)
    {
        if(spi_.BlockingTransmit(
               line_buffer_.data(), line_buffer_.size(), spi_timeout_ms)
           != SpiHandle::Result::OK)
        {
            chip_select_.Write(true);
            return false;
        }
    }
    chip_select_.Write(true);
    return true;
}

bool Ili9488::DrawRgb565Frame(const std::uint16_t* pixels)
{
    if(!updates_enabled_)
        return true;
    if(pixels == nullptr)
        return false;
    measuring_frame_transfer_ = true;
    frame_transfer_cycles_ = 0;
    auto finish = [this](bool result) {
        measuring_frame_transfer_ = false;
        viberoo::platform::daisy::lcd_diagnostics::RecordTransfer(
            frame_transfer_cycles_);
        return result;
    };
    // Rendering the framebuffer also takes foreground time. Check once before
    // scanning/transmitting it, then continue yielding after transmitted rows.
    if(service_callback_ != nullptr)
        service_callback_(service_context_);
    if(!screen_cache_valid)
    {
        const std::uint32_t transfer_start
            = viberoo::platform::daisy::lcd_diagnostics::CycleCounter();
        const bool sent = SetAddressWindow(0, 0, width - 1, height - 1)
                          && BeginMemoryWrite()
                          && WritePixelRows(pixels, width, height, width);
        frame_transfer_cycles_
            += viberoo::platform::daisy::lcd_diagnostics::CycleCounter()
               - transfer_start;
        if(!sent)
            return finish(false);
        for(std::size_t index = 0; index < screen_cache.size(); ++index)
            screen_cache[index] = pixels[index];
        screen_cache_valid = true;
        return finish(true);
    }

    // Find the changed span on each row, then merge adjacent rows with the
    // same span into one address window. Most page backgrounds and separators
    // are identical, so this avoids retransmitting large unchanged regions.
    int run_left = -1;
    int run_right = -1;
    int run_top = -1;
    auto flush_run = [&](int bottom) {
        if(run_top < 0)
            return true;
        const auto x = static_cast<std::uint16_t>(run_left);
        const auto y = static_cast<std::uint16_t>(run_top);
        const auto region_width
            = static_cast<std::uint16_t>(run_right - run_left + 1);
        const auto region_height
            = static_cast<std::uint16_t>(bottom - run_top);
        return DrawRgb565Region(x,
                                y,
                                region_width,
                                region_height,
                                pixels + y * width + x,
                                width);
    };

    for(int y = 0; y < height; ++y)
    {
        int left = width;
        int right = -1;
        const std::size_t row = static_cast<std::size_t>(y) * width;
        for(int x = 0; x < width; ++x)
            if(pixels[row + x] != screen_cache[row + x])
            {
                left = std::min(left, x);
                right = x;
            }

        if(right >= 0 && run_top >= 0 && left == run_left
           && right == run_right)
            continue;
        if(!flush_run(y))
            return finish(false);
        run_top = right >= 0 ? y : -1;
        run_left = left;
        run_right = right;
    }
    return finish(flush_run(height));
}

bool Ili9488::DrawRgb565Region(std::uint16_t        x,
                               std::uint16_t        y,
                               std::uint16_t        region_width,
                               std::uint16_t        region_height,
                               const std::uint16_t* pixels,
                               std::uint16_t        source_stride)
{
    if(!updates_enabled_)
        return true;
    if(service_callback_ != nullptr)
        service_callback_(service_context_);
    if(pixels == nullptr || region_width == 0 || region_height == 0
       || x + region_width > width || y + region_height > height
       || source_stride < region_width)
        return false;
    const std::uint32_t transfer_start
        = viberoo::platform::daisy::lcd_diagnostics::CycleCounter();
    const bool sent
        = SetAddressWindow(x,
                           y,
                           static_cast<std::uint16_t>(x + region_width - 1),
                           static_cast<std::uint16_t>(y + region_height - 1))
          && BeginMemoryWrite()
          && WritePixelRows(pixels,
                            region_width,
                            region_height,
                            source_stride);
    const std::uint32_t transfer_cycles
        = viberoo::platform::daisy::lcd_diagnostics::CycleCounter()
          - transfer_start;
    if(measuring_frame_transfer_)
        frame_transfer_cycles_ += transfer_cycles;
    else
        viberoo::platform::daisy::lcd_diagnostics::RecordTransfer(
            transfer_cycles);
    if(!sent)
        return false;
    if(screen_cache_valid)
        for(std::uint16_t row = 0; row < region_height; ++row)
            for(std::uint16_t column = 0; column < region_width; ++column)
                screen_cache[(y + row) * width + x + column]
                    = pixels[row * source_stride + column];
    return true;
}

bool Ili9488::WriteCommand(std::uint8_t command)
{
    data_command_.Write(false);
    chip_select_.Write(false);
    const auto result = spi_.BlockingTransmit(&command, 1, spi_timeout_ms);
    chip_select_.Write(true);
    return result == SpiHandle::Result::OK;
}

bool Ili9488::WriteCommandData(std::uint8_t       command,
                               const std::uint8_t* data,
                               std::uint32_t       size)
{
    chip_select_.Write(false);
    data_command_.Write(false);
    if(spi_.BlockingTransmit(&command, 1, spi_timeout_ms)
       != SpiHandle::Result::OK)
    {
        chip_select_.Write(true);
        return false;
    }
    if(size > 0)
    {
        data_command_.Write(true);
        if(spi_.BlockingTransmit(
               const_cast<std::uint8_t*>(data), size, spi_timeout_ms)
           != SpiHandle::Result::OK)
        {
            chip_select_.Write(true);
            return false;
        }
    }
    chip_select_.Write(true);
    return true;
}

bool Ili9488::SetAddressWindow(std::uint16_t x0,
                               std::uint16_t y0,
                               std::uint16_t x1,
                               std::uint16_t y1)
{
    const std::uint8_t columns[] = {
        static_cast<std::uint8_t>(x0 >> 8), static_cast<std::uint8_t>(x0),
        static_cast<std::uint8_t>(x1 >> 8), static_cast<std::uint8_t>(x1),
    };
    const std::uint8_t rows[] = {
        static_cast<std::uint8_t>(y0 >> 8), static_cast<std::uint8_t>(y0),
        static_cast<std::uint8_t>(y1 >> 8), static_cast<std::uint8_t>(y1),
    };
    return WriteCommandData(0x2A, columns, sizeof(columns))
           && WriteCommandData(0x2B, rows, sizeof(rows));
}

bool Ili9488::BeginMemoryWrite()
{
    chip_select_.Write(false);
    data_command_.Write(false);
    std::uint8_t memory_write = 0x2C;
    if(spi_.BlockingTransmit(&memory_write, 1, spi_timeout_ms)
       != SpiHandle::Result::OK)
    {
        chip_select_.Write(true);
        return false;
    }
    data_command_.Write(true);
    return true;
}

bool Ili9488::WritePixelRows(const std::uint16_t* pixels,
                             std::uint16_t        row_width,
                             std::uint16_t        row_count,
                             std::uint16_t        source_stride)
{
    for(std::uint16_t y = 0; y < row_count; ++y)
    {
        for(std::uint16_t x = 0; x < row_width; ++x)
        {
            const auto pixel = pixels[y * source_stride + x];
            const auto red5  = static_cast<std::uint8_t>((pixel >> 11) & 0x1F);
            const auto green6 = static_cast<std::uint8_t>((pixel >> 5) & 0x3F);
            const auto blue5  = static_cast<std::uint8_t>(pixel & 0x1F);
            const auto offset = static_cast<std::size_t>(x) * 3;
            line_buffer_[offset] =
                static_cast<std::uint8_t>(((red5 << 1) | (red5 >> 4)) << 2);
            line_buffer_[offset + 1] = static_cast<std::uint8_t>(green6 << 2);
            line_buffer_[offset + 2] =
                static_cast<std::uint8_t>(((blue5 << 1) | (blue5 >> 4)) << 2);
        }
        if(spi_.BlockingTransmit(
               line_buffer_.data(), row_width * 3, spi_timeout_ms)
           != SpiHandle::Result::OK)
        {
            chip_select_.Write(true);
            return false;
        }
        // A full page can take longer than a sequencer interval. Yield between
        // scanlines so time-critical foreground work is never held off by the
        // complete LCD transfer. The callback must not perform display I/O.
        if(service_callback_ != nullptr)
            service_callback_(service_context_);
    }
    chip_select_.Write(true);
    return true;
}
} // namespace orbit::display
