#include "controls/panel_buttons.h"

namespace orbit::controls
{
void PanelButtons::Init(daisy::Pin load, daisy::Pin clock, daisy::Pin data)
{
    load_.Init(load, daisy::GPIO::Mode::OUTPUT);
    clock_.Init(clock, daisy::GPIO::Mode::OUTPUT);
    data_.Init(data, daisy::GPIO::Mode::INPUT, daisy::GPIO::Pull::NOPULL);

    // CE is grounded. CLK idles low and PL idles high (shift mode).
    clock_.Write(false);
    load_.Write(true);
    raw_state_        = ReadRaw();
    stable_pressed_   = DecodePressed(raw_state_);
    candidate_pressed_ = stable_pressed_;
    stable_counts_.fill(0);
    last_scan_ms_ = daisy::System::GetNow();
}

std::uint16_t PanelButtons::Update()
{
    const std::uint32_t now = daisy::System::GetNow();
    if(now == last_scan_ms_)
        return 0;
    last_scan_ms_ = now;

    raw_state_ = ReadRaw();
    const std::uint16_t pressed = DecodePressed(raw_state_);
    std::uint16_t new_presses = 0;

    for(std::uint8_t bit = 0; bit < button_count; ++bit)
    {
        const std::uint16_t mask = static_cast<std::uint16_t>(1U << bit);
        const bool sample = (pressed & mask) != 0;
        const bool candidate = (candidate_pressed_ & mask) != 0;
        if(sample != candidate)
        {
            candidate_pressed_ ^= mask;
            stable_counts_[bit] = 1;
            continue;
        }

        if(stable_counts_[bit] < debounce_scans)
            ++stable_counts_[bit];
        if(stable_counts_[bit] != debounce_scans)
            continue;

        const bool stable = (stable_pressed_ & mask) != 0;
        if(stable == candidate)
            continue;
        if(candidate)
        {
            stable_pressed_ |= mask;
            new_presses |= mask;
        }
        else
            stable_pressed_ &= static_cast<std::uint16_t>(~mask);
    }
    return new_presses;
}

std::uint16_t PanelButtons::ReadRaw()
{
    // The chain shifts U3 D7..D0 first, then U2 D7..D0.
    load_.Write(false);
    daisy::System::DelayUs(1);
    load_.Write(true);
    daisy::System::DelayUs(1);

    std::uint16_t raw = 0;
    for(std::uint8_t bit = 0; bit < button_count; ++bit)
    {
        if(data_.Read())
            raw |= static_cast<std::uint16_t>(1U << bit);
        clock_.Write(true);
        daisy::System::DelayUs(1);
        clock_.Write(false);
        daisy::System::DelayUs(1);
    }
    return raw;
}

std::uint16_t PanelButtons::DecodePressed(std::uint16_t serial_state) const
{
    std::uint16_t pressed = 0;
    for(std::uint8_t serial_bit = 0; serial_bit < button_count; ++serial_bit)
    {
        const auto physical_index = serial_bit < 8
                                        ? 8 + (7 - serial_bit)
                                        : 15 - serial_bit;
        const auto input = orbit::hardware_pins::hc165_input_mapping[
            physical_index].input;
        if((serial_state & (1U << serial_bit)) == 0)
            pressed |= static_cast<std::uint16_t>(
                1U << static_cast<std::uint8_t>(input));
    }
    return pressed;
}
} // namespace orbit::controls
