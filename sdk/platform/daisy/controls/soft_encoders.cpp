#include "controls/soft_encoders.h"

namespace orbit::controls
{
namespace
{
// Transition table indexed by previous AB in the high pair and current AB in
// the low pair. Invalid/bouncing transitions contribute zero.
constexpr std::int8_t quadrature_steps[16]
    = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
}

void SoftEncoders::Init(const std::array<daisy::Pin, count>& a,
                        const std::array<daisy::Pin, count>& b)
{
    for(std::size_t index = 0; index < count; ++index)
    {
        a_[index].Init(a[index],
                       daisy::GPIO::Mode::INPUT,
                       daisy::GPIO::Pull::PULLUP);
        b_[index].Init(b[index],
                       daisy::GPIO::Mode::INPUT,
                       daisy::GPIO::Pull::PULLUP);
        const std::uint8_t state
            = static_cast<std::uint8_t>((a_[index].Read() ? 2U : 0U)
                                        | (b_[index].Read() ? 1U : 0U));
        history_[index] = state;
    }
    accumulator_.fill(0);
    increments_.fill(0);
    last_update_ms_ = daisy::System::GetNow();
}

void SoftEncoders::Update()
{
    increments_.fill(0);
    const std::uint32_t now = daisy::System::GetNow();
    if(now == last_update_ms_)
        return;
    last_update_ms_ = now;

    for(std::size_t index = 0; index < count; ++index)
    {
        const std::uint8_t current
            = static_cast<std::uint8_t>((a_[index].Read() ? 2U : 0U)
                                        | (b_[index].Read() ? 1U : 0U));
        const std::uint8_t transition
            = static_cast<std::uint8_t>((history_[index] << 2U) | current);
        history_[index] = current;
        accumulator_[index]
            = static_cast<std::int8_t>(accumulator_[index]
                                       + quadrature_steps[transition]);
        if(accumulator_[index] >= 4)
        {
            increments_[index] = 1;
            accumulator_[index] = 0;
        }
        else if(accumulator_[index] <= -4)
        {
            increments_[index] = -1;
            accumulator_[index] = 0;
        }
    }
}
} // namespace orbit::controls
