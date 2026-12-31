#include "controls/nav_encoder.h"

namespace orbit::controls
{
void NavEncoder::Init(daisy::Pin clock, daisy::Pin data, daisy::Pin button)
{
    clock_.Init(clock, daisy::GPIO::Mode::INPUT, daisy::GPIO::Pull::PULLUP);
    data_.Init(data, daisy::GPIO::Mode::INPUT, daisy::GPIO::Pull::PULLUP);
    // NAV push is wired directly between D3 and ground. Keep the electrical
    // configuration explicit rather than relying on libDaisy's defaults.
    button_.Init(button,
                 0.0f,
                 daisy::Switch::TYPE_MOMENTARY,
                 daisy::Switch::POLARITY_INVERTED,
                 daisy::GPIO::Pull::PULLUP);
    stable_clock_    = clock_.Read();
    candidate_clock_ = stable_clock_;
    candidate_count_ = 0;
    increment_       = 0;
    last_update_ms_  = daisy::System::GetNow();
}

void NavEncoder::Debounce()
{
    increment_ = 0;
    button_.Debounce();
    const auto now = daisy::System::GetNow();
    if(now - last_update_ms_ < 1)
        return;
    last_update_ms_ = now;

    const bool clock = clock_.Read();
    if(clock != candidate_clock_)
    {
        candidate_clock_ = clock;
        candidate_count_ = 1;
        return;
    }
    if(candidate_count_ < 2)
        ++candidate_count_;
    if(candidate_count_ < 2 || candidate_clock_ == stable_clock_)
        return;

    const bool previous_clock = stable_clock_;
    stable_clock_             = candidate_clock_;
    // Decode once per detent on CLK's falling edge. DT is high for one
    // direction and low for the other, so missed intermediate quadrature
    // states cannot collapse both directions into the same result.
    if(previous_clock && !stable_clock_)
        increment_ = data_.Read() ? 1 : -1;
}

void NavEncoder::ResyncRotation()
{
    // Kept as a compatibility no-op. Resetting the phase after an LCD write
    // can discard the edge that encodes direction.
}
} // namespace orbit::controls
