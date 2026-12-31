#pragma once

#include <cstdint>

#include "daisy_seed.h"

namespace orbit::controls
{
// Detent-oriented decoder for the physical NAV encoder's CLK/DT signals.
class NavEncoder
{
  public:
    void Init(daisy::Pin clock, daisy::Pin data, daisy::Pin button);
    void Debounce();
    void ResyncRotation();

    int  Increment() const { return increment_; }
    bool RisingEdge() const { return button_.RisingEdge(); }
    bool FallingEdge() const { return button_.FallingEdge(); }
    bool Pressed() const { return button_.Pressed(); }

  private:
    daisy::GPIO   clock_;
    daisy::GPIO   data_;
    daisy::Switch button_;
    bool          stable_clock_       = true;
    bool          candidate_clock_    = true;
    std::uint8_t  candidate_count_    = 0;
    std::uint32_t last_update_ms_     = 0;
    int           increment_          = 0;
};
} // namespace orbit::controls
