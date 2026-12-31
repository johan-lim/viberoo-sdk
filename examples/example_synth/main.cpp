#include "viberoo/viberoo.h"

#include <cmath>
#include <cstdint>

namespace
{
constexpr float pi = 3.14159265358979323846f;

class ExampleSynth final : public viberoo::Application
{
  public:
    void Init() override
    {
        sample_rate_ = viberoo::Platform::SampleRate();
    }

    void OnEncoderTurn(std::size_t index, int delta) override
    {
        if(index >= 6)
            return;
        values_[index] = values_[index] + delta / 127.0f;
        if(values_[index] < 0.0f)
            values_[index] = 0.0f;
        if(values_[index] > 1.0f)
            values_[index] = 1.0f;
    }

    void OnEncoderPress(std::size_t index) override
    {
        if(index < 6)
            values_[index] = 0.5f;
    }

    void OnMidiMessage(const viberoo::MidiMessage& message) override
    {
        if(static_cast<std::uint8_t>(message.status) == 0)
        {
            note_ = message.data1;
            active_ = true;
            envelope_ = 1.0f;
        }
        else if(static_cast<std::uint8_t>(message.status) == 1)
        {
            active_ = false;
        }
    }

    void ProcessAudio(float* left, float* right, std::size_t frames) override
    {
        const float frequency = active_
            ? 440.0f * std::pow(2.0f, (static_cast<float>(note_) - 69.0f) / 12.0f)
            : 220.0f;
        const float tune = (values_[1] - 0.5f) * 24.0f;
        const float tuned_frequency = frequency * std::pow(2.0f, tune / 12.0f);
        const float cutoff = 80.0f * std::pow(400.0f, values_[2]);
        const float resonance = 0.1f + values_[3] * 0.8f;

        for(std::size_t i = 0; i < frames; ++i)
        {
            phase_ += (2.0f * pi * tuned_frequency) / sample_rate_;
            if(phase_ > 2.0f * pi)
                phase_ -= 2.0f * pi;

            float oscillator;
            if(values_[0] < 0.25f)
                oscillator = std::sin(phase_);
            else if(values_[0] < 0.5f)
                oscillator = phase_ < pi ? 1.0f : -1.0f;
            else if(values_[0] < 0.75f)
                oscillator = (phase_ / pi) - 1.0f;
            else
                oscillator = std::sin(phase_) > 0.0f ? 1.0f : -1.0f;

            const float alpha = cutoff * 2.0f * pi / sample_rate_;
            filter_ += alpha * (oscillator - filter_);
            oscillator = (oscillator - resonance * filter_) * envelope_;
            if(active_)
                envelope_ = envelope_ * 0.999f + values_[4] * 0.0002f;
            else
                envelope_ *= 0.9992f - values_[5] * 0.0005f;

            if(envelope_ < 0.0001f)
                envelope_ = 0.0f;
            left[i] = oscillator * 0.35f;
            right[i] = oscillator * 0.35f;
        }
    }

    void Render(viberoo::Display& display) override
    {
        display.Clear(viberoo::Color::Rgb(8, 12, 18));
        display.DrawText(12, 8, "EXAMPLE SYNTH", viberoo::Color::Rgb(255, 255, 255));
        static const char* labels[] = {"WAVE", "TUNE", "CUTOFF", "RESO", "ATTACK", "RELEASE"};
        for(std::size_t i = 0; i < 6; ++i)
        {
            const std::uint16_t x = static_cast<std::uint16_t>((i % 3) * 160 + 12);
            const std::uint16_t y = static_cast<std::uint16_t>((i / 3) * 100 + 24);
            display.DrawText(x, y, labels[i], viberoo::Color::Rgb(80, 220, 255));
            display.FillRect(x, y + 18, 120, 8, viberoo::Color::Rgb(35, 45, 55));
            display.FillRect(x, y + 18,
                             static_cast<std::uint16_t>(120.0f * values_[i]),
                             8, viberoo::Color::Rgb(255, 170, 60));
        }
    }

  private:
    float values_[6] = {0.0f, 0.5f, 0.5f, 0.35f, 0.5f, 0.5f};
    float sample_rate_ = 48000.0f;
    float phase_ = 0.0f;
    float filter_ = 0.0f;
    float envelope_ = 0.0f;
    std::uint8_t note_ = 60;
    bool active_ = false;
};

ExampleSynth instrument;
}

int main()
{
    return viberoo::Platform::Run(instrument);
}
