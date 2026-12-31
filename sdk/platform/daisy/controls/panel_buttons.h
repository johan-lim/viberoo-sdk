#pragma once

#include <array>
#include <cstdint>

#include "daisy_seed.h"
#include "hardware/pins.h"

namespace orbit::controls
{
class PanelButtons
{
  public:
    void Init(daisy::Pin load, daisy::Pin clock, daisy::Pin data);

    // Scans at 1 kHz and returns a mask containing one bit for every newly
    // debounced press. Logical one means pressed even though the hardware is
    // active-low.
    std::uint16_t Update();
    bool Pressed(orbit::hardware_pins::PanelInput input) const
    {
      const auto bit = static_cast<std::uint8_t>(input);
        return bit < button_count && (stable_pressed_ & (1U << bit)) != 0;
    }

  private:
    std::uint16_t ReadRaw();
    std::uint16_t DecodePressed(std::uint16_t serial_state) const;

    static constexpr std::uint8_t button_count      = 16;
    static constexpr std::uint8_t debounce_scans    = 20;

    daisy::GPIO load_;
    daisy::GPIO clock_;
    daisy::GPIO data_;
    std::uint16_t raw_state_       = 0xFFFF;
    std::uint16_t stable_pressed_  = 0;
    std::uint16_t candidate_pressed_ = 0;
    std::array<std::uint8_t, button_count> stable_counts_{};
    std::uint32_t last_scan_ms_ = 0;
};
} // namespace orbit::controls
