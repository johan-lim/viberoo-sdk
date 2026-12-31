#include "viberoo/viberoo.h"

class BlankInstrument final : public viberoo::Application
{
  public:
    void Init() override {}

    void OnEncoderTurn(std::size_t index, int delta) override
    {
        (void)index;
        (void)delta;
    }

    void Render(viberoo::Display& display) override
    {
        display.Clear(viberoo::Color::Rgb(0, 0, 0));
        display.DrawText(20, 20, "VIBEROO BLANK", viberoo::Color::Rgb(255, 255, 255));
    }
};

BlankInstrument instrument;

int main()
{
    return viberoo::Platform::Run(instrument);
}
