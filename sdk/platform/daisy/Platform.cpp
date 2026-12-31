#include "viberoo/Application.h"
#include "viberoo/Platform.h"

#include "daisy_seed.h"
#include "controls/nav_encoder.h"
#include "controls/panel_buttons.h"
#include "controls/soft_encoders.h"
#include "controls/uart_midi_input.h"
#include "controls/usb_midi_input.h"
#include "display/ili9488.h"
#include "hardware/pins.h"

#include "dev/sdram.h"

#include <array>
#include <cstdint>
#include <cstring>

namespace
{
volatile const char viberoo_sdk_firmware_marker[] = "VIBEROO SDK";
volatile std::uint32_t viberoo_sdk_firmware_marker_sink = 0;
viberoo::Application* active_application = nullptr;
daisy::DaisySeed seed;
orbit::controls::NavEncoder nav;
orbit::controls::PanelButtons panel;
orbit::controls::SoftEncoders encoders;
orbit::controls::UsbMidiInput usb_midi;
orbit::controls::UartMidiInput uart_midi;
orbit::display::Ili9488 lcd;
DSY_SDRAM_BSS std::array<std::uint16_t, 480 * 320> sdk_framebuffer;

void ServiceFirmwareUpdate(void*)
{
    if(usb_midi.BootloaderRequested())
        daisy::System::ResetToBootloader(
            daisy::System::BootloaderMode::DAISY_INFINITE_TIMEOUT);
}

class DaisyDisplay final : public viberoo::Display
{
  public:
    void Clear(viberoo::Color color) override
    {
        FillRect(0, 0, Width, Height, color);
    }

    void FillRect(std::uint16_t x, std::uint16_t y,
                  std::uint16_t width, std::uint16_t height,
                  viberoo::Color color) override
    {
        if(!width || !height || x >= Width || y >= Height)
            return;
        width = static_cast<std::uint16_t>(width > Width - x ? Width - x : width);
        height = static_cast<std::uint16_t>(height > Height - y ? Height - y : height);
        const std::uint16_t pixel = rgb565(color);
        for(std::uint16_t row = y; row < y + height; ++row)
            for(std::uint16_t column = x; column < x + width; ++column)
                sdk_framebuffer[row * Width + column] = pixel;
    }

    void DrawText(std::uint16_t x, std::uint16_t y,
                  const char* text, viberoo::Color color) override
    {
        if(!text)
            return;
        while(*text)
        {
            DrawGlyph(x, y, *text++, color);
            x += 6;
        }
    }

    void Refresh() override
    {
        lcd.DrawRgb565Frame(sdk_framebuffer.data());
    }

  private:
    static std::array<std::uint8_t, 5> Glyph(char character)
    {
        switch(character)
        {
            case 'A': return {0x7E, 0x0B, 0x09, 0x0B, 0x7E};
            case 'B': return {0x7F, 0x49, 0x49, 0x6B, 0x36};
            case 'C': return {0x7F, 0x63, 0x41, 0x41, 0x41};
            case 'D': return {0x7F, 0x41, 0x41, 0x63, 0x3E};
            case 'E': return {0x7F, 0x6B, 0x49, 0x49, 0x41};
            case 'F': return {0x7F, 0x0B, 0x09, 0x09, 0x01};
            case 'G': return {0x7F, 0x63, 0x49, 0x49, 0x79};
            case 'H': return {0x7F, 0x08, 0x08, 0x08, 0x7F};
            case 'I': return {0x41, 0x63, 0x7F, 0x63, 0x41};
            case 'J': return {0x70, 0x60, 0x41, 0x7F, 0x03};
            case 'K': return {0x7F, 0x08, 0x14, 0x22, 0x41};
            case 'L': return {0x7F, 0x40, 0x40, 0x40, 0x40};
            case 'M': return {0x7F, 0x06, 0x0C, 0x06, 0x7F};
            case 'N': return {0x7F, 0x02, 0x04, 0x08, 0x7F};
            case 'O': return {0x7F, 0x63, 0x41, 0x63, 0x7F};
            case 'P': return {0x7F, 0x19, 0x09, 0x0B, 0x06};
            case 'R': return {0x7F, 0x09, 0x19, 0x2B, 0x46};
            case 'S': return {0x4F, 0x4B, 0x49, 0x69, 0x79};
            case 'T': return {0x01, 0x01, 0x7F, 0x01, 0x01};
            case 'U': return {0x7F, 0x60, 0x40, 0x60, 0x7F};
            case 'V': return {0x1F, 0x20, 0x40, 0x20, 0x1F};
            case 'W': return {0x3F, 0x40, 0x38, 0x40, 0x3F};
            case 'X': return {0x63, 0x14, 0x08, 0x14, 0x63};
            case 'Y': return {0x03, 0x04, 0x78, 0x04, 0x03};
            case 'Z': return {0x61, 0x71, 0x49, 0x47, 0x43};
            case '0': return {0x7F, 0x73, 0x49, 0x67, 0x7F};
            case '1': return {0x42, 0x63, 0x7F, 0x60, 0x40};
            case '2': return {0x79, 0x69, 0x49, 0x4B, 0x4F};
            case '3': return {0x41, 0x49, 0x49, 0x6B, 0x36};
            case '4': return {0x18, 0x14, 0x12, 0x7F, 0x10};
            case '5': return {0x4F, 0x4B, 0x49, 0x69, 0x39};
            case '6': return {0x7F, 0x6B, 0x49, 0x69, 0x79};
            case '7': return {0x01, 0x71, 0x19, 0x0F, 0x03};
            case '8': return {0x77, 0x6B, 0x49, 0x6B, 0x77};
            case '9': return {0x4F, 0x4B, 0x49, 0x6B, 0x7F};
            case '-': return {0x08, 0x08, 0x08, 0x08, 0x08};
            case '.': return {0x00, 0x60, 0x60, 0x00, 0x00};
            case ':': return {0x00, 0x36, 0x36, 0x00, 0x00};
            case ' ': return {0, 0, 0, 0, 0};
            default: return {0, 0, 0, 0, 0};
        }
    }

    void DrawGlyph(std::uint16_t x, std::uint16_t y, char value,
                   viberoo::Color color)
    {
        char upper = value;
        if(upper >= 'a' && upper <= 'z')
            upper = static_cast<char>(upper - 'a' + 'A');
        const auto glyph = Glyph(upper);
        const std::uint16_t pixel = rgb565(color);
        for(std::uint16_t column = 0; column < 5; ++column)
            for(std::uint16_t row = 0; row < 7; ++row)
                if((glyph[column] & (1U << row)) != 0)
                    if(x + column < Width && y + row < Height)
                        sdk_framebuffer[(y + row) * Width + x + column] = pixel;
    }

    static std::uint16_t rgb565(viberoo::Color color)
    {
        return static_cast<std::uint16_t>(
            ((color.r >> 3) << 11) |
            ((color.g >> 2) << 5) |
            (color.b >> 3));
    }
};

DaisyDisplay platform_display;
std::array<bool, 6> encoder_press_state{};
std::array<bool, static_cast<std::size_t>(viberoo::Button::Shift) + 1> button_press_state{};

void SilenceCallback(daisy::AudioHandle::InputBuffer,
                    daisy::AudioHandle::OutputBuffer,
                    std::size_t)
{}

void AudioCallback(daisy::AudioHandle::InputBuffer input,
                  daisy::AudioHandle::OutputBuffer output,
                  std::size_t size)
{
    if(!active_application)
        return;
    auto* left = output[0];
    auto* right = output[1];
    (void)input;
    active_application->ProcessAudio(left, right, size);
}

viberoo::Button MapButton(std::size_t index)
{
    static const viberoo::Button map[] = {
        viberoo::Button::Track1,
        viberoo::Button::Track2,
        viberoo::Button::Track3,
        viberoo::Button::Track4,
        viberoo::Button::Edit,
        viberoo::Button::Play,
        viberoo::Button::Stop,
        viberoo::Button::Mode,
        viberoo::Button::Shift,
    };
    return map[index];
}

orbit::hardware_pins::PanelInput MapPanel(std::size_t index)
{
    static const orbit::hardware_pins::PanelInput map[] = {
        orbit::hardware_pins::PanelInput::Track1,
        orbit::hardware_pins::PanelInput::Track2,
        orbit::hardware_pins::PanelInput::Track3,
        orbit::hardware_pins::PanelInput::Track4,
        orbit::hardware_pins::PanelInput::Edit,
        orbit::hardware_pins::PanelInput::Play,
        orbit::hardware_pins::PanelInput::Stop,
        orbit::hardware_pins::PanelInput::Mode,
        orbit::hardware_pins::PanelInput::Shift,
    };
    return map[index];
}
}

namespace viberoo
{
float Platform::SampleRate()
{
    return seed.AudioSampleRate();
}

std::uint32_t Platform::BlockSize()
{
    return seed.AudioBlockSize();
}

std::uint32_t Platform::Millis()
{
    return daisy::System::GetNow();
}

void Platform::DelayMs(std::uint32_t milliseconds)
{
    seed.DelayMs(milliseconds);
}

void Platform::SetStatusLed(bool enabled)
{
    seed.SetLed(enabled);
}

int Platform::Run(Application& application)
{
    viberoo_sdk_firmware_marker_sink = viberoo_sdk_firmware_marker[0];
    active_application = &application;
    seed.Init(ORBIT_ENABLE_CPU_BOOST != 0);
    if(seed.AudioSampleRate() != 48000.0f)
        seed.SetAudioSampleRate(daisy::SaiHandle::Config::SampleRate::SAI_48KHZ);
    seed.SetAudioBlockSize(48);
    seed.StartAudio(SilenceCallback);

    const orbit::display::Ili9488::Pins lcd_pins = {
        orbit::hardware_pins::lcd_chip_select,
        orbit::hardware_pins::lcd_data_command,
        orbit::hardware_pins::lcd_reset,
        orbit::hardware_pins::lcd_clock,
        orbit::hardware_pins::lcd_mosi,
    };
    if(!lcd.Init(lcd_pins))
    {
        while(true)
        {
            seed.SetLed(true);
            seed.DelayMs(100);
            seed.SetLed(false);
            seed.DelayMs(100);
        }
    }

    nav.Init(orbit::hardware_pins::nav_clock,
             orbit::hardware_pins::nav_data,
             orbit::hardware_pins::nav_button);
    panel.Init(orbit::hardware_pins::hc165_load,
               orbit::hardware_pins::hc165_clock,
               orbit::hardware_pins::hc165_data);
    encoders.Init(orbit::hardware_pins::soft_encoder_a,
                  orbit::hardware_pins::soft_encoder_b);
    usb_midi.Init();
    uart_midi.Init(orbit::hardware_pins::midi_uart_rx,
                   orbit::hardware_pins::midi_uart_tx);
    lcd.SetServiceCallback(ServiceFirmwareUpdate, nullptr);

    application.Init();
    ServiceFirmwareUpdate(nullptr);
    platform_display.Clear(Color::Rgb(0, 0, 0));
    application.Render(platform_display);
    platform_display.Refresh();
    seed.ChangeAudioCallback(AudioCallback);

    std::uint32_t last_render_ms = daisy::System::GetNow();
    for(;;)
    {
        ServiceFirmwareUpdate(nullptr);
        nav.Debounce();
        encoders.Update();
        panel.Update();

        for(std::size_t i = 0; i < encoders.count; ++i)
        {
            const int delta = encoders.Increment(i);
            if(delta != 0)
                application.OnEncoderTurn(i, delta);

            const auto input = static_cast<orbit::hardware_pins::PanelInput>(i);
            const bool held = panel.Pressed(input);
            if(held && !encoder_press_state[i])
                application.OnEncoderPress(i);
            if(!held && encoder_press_state[i])
                application.OnEncoderRelease(i);
            encoder_press_state[i] = held;
        }

        const int nav_delta = nav.Increment();
        if(nav_delta != 0)
            application.OnNavTurn(nav_delta);
        const bool nav_pressed = nav.Pressed();
        static bool nav_press_state = false;
        if(nav_pressed && !nav_press_state)
            application.OnNavPress();
        if(!nav_pressed && nav_press_state)
            application.OnNavRelease();
        nav_press_state = nav_pressed;

        for(std::size_t i = 0; i < button_press_state.size(); ++i)
        {
            const bool held = panel.Pressed(MapPanel(i));
            const auto button = MapButton(i);
            if(held && !button_press_state[i])
                application.OnButtonPress(button);
            if(!held && button_press_state[i])
                application.OnButtonRelease(button);
            button_press_state[i] = held;
        }

        orbit::controls::MidiInputEvent event;
        while(usb_midi.Poll(event))
        {
            ServiceFirmwareUpdate(nullptr);
            MidiMessage message{};
            message.status = static_cast<std::uint8_t>(event.type);
            message.data1 = event.note;
            message.data2 = event.velocity;
            message.cable = 0;
            message.source = MidiMessage::Source::Usb;
            application.OnMidiMessage(message);
        }
        while(uart_midi.Poll(event))
        {
            MidiMessage message{};
            message.status = static_cast<std::uint8_t>(event.type);
            message.data1 = event.note;
            message.data2 = event.velocity;
            message.cable = 0;
            message.source = MidiMessage::Source::Uart;
            application.OnMidiMessage(message);
        }

        application.Update();
        const std::uint32_t now = daisy::System::GetNow();
        if(now - last_render_ms >= 50)
        {
            application.Render(platform_display);
            platform_display.Refresh();
            last_render_ms = now;
        }
        seed.DelayMs(10);
    }
}
}
