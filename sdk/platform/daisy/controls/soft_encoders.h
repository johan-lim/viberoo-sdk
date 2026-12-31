#pragma once

#include <array>
#include <cstdint>

#include "daisy_seed.h"

namespace orbit::controls
{
// Six detented panel encoders. Their push switches are read by PanelButtons;
// this class handles only the directly wired A/B quadrature signals.
class SoftEncoders
{
  public:
    static constexpr std::size_t count = 6;

    void Init(const std::array<daisy::Pin, count>& a,
              const std::array<daisy::Pin, count>& b);
    void Update();
    int Increment(std::size_t index) const { return increments_[index]; }

  private:
    std::array<daisy::GPIO, count> a_{};
    std::array<daisy::GPIO, count> b_{};
    std::array<std::uint8_t, count> history_{};
    std::array<std::int8_t, count> accumulator_{};
    std::array<int, count> increments_{};
    std::uint32_t last_update_ms_ = 0;
};
} // namespace orbit::controls
