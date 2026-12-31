#pragma once

#include <cstddef>

#include "Controls.h"
#include "Display.h"

namespace viberoo
{
class Application
{
  public:
    virtual ~Application() = default;

    virtual void Init() {}
    virtual void OnEncoderTurn(std::size_t index, int delta) {}
    virtual void OnEncoderPress(std::size_t index) {}
    virtual void OnEncoderRelease(std::size_t index) {}
    virtual void OnNavTurn(int delta) {}
    virtual void OnNavPress() {}
    virtual void OnNavRelease() {}
    virtual void OnButtonPress(Button button) {}
    virtual void OnButtonRelease(Button button) {}
    virtual void OnMidiMessage(const MidiMessage& message) {}
    virtual void Update() {}
    virtual void Render(Display& display) {}
    virtual void ProcessAudio(float* left, float* right, std::size_t frames) {}
};
}
