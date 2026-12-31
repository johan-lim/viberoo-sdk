#pragma once

#include <cstdint>

namespace viberoo
{
class Application;

struct AudioSettings
{
    float sample_rate;
    std::uint32_t block_size;
};

class Platform
{
  public:
    static int Run(Application& application);
    static float SampleRate();
    static std::uint32_t BlockSize();
    static std::uint32_t Millis();
    static void DelayMs(std::uint32_t milliseconds);
    static void SetStatusLed(bool enabled);
};
}
