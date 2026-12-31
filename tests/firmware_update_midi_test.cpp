#include "controls/midi_input.h"

#include <cassert>
#include <cstddef>
#include <cstdint>

namespace
{
struct FakeTransport
{
    struct Config {};
    using Receiver = void (*)(std::uint8_t*, std::size_t, void*);
    static Receiver receiver;
    static void* context;

    void Init(const Config&) {}
    void StartRx(Receiver callback, void* arg)
    {
        receiver = callback;
        context = arg;
    }
    bool RxActive() const { return true; }
    void FlushRx() {}
    void Tx(std::uint8_t*, std::size_t) {}

    static void Send(std::uint8_t* bytes, std::size_t size)
    {
        receiver(bytes, size, context);
    }
};

FakeTransport::Receiver FakeTransport::receiver = nullptr;
void* FakeTransport::context = nullptr;

template <bool Enable>
class TestInput : public orbit::controls::MidiInput<FakeTransport, Enable>
{
  public:
    void Init() { this->InitTransport({}); }
};

void SendRequest()
{
    std::uint8_t bytes[] = {
        0xf0, 0x7d, 0x53, 0x51, 0x01, 0x30, 'D', 'F', 'U', 0x4f, 0xf7};
    FakeTransport::Send(bytes, sizeof(bytes));
}
}

int main()
{
    TestInput<true> usb;
    usb.Init();
    assert(!usb.BootloaderRequested());

    std::uint8_t wrong[] = {
        0xf0, 0x7d, 0x53, 0x51, 0x01, 0x30, 'D', 'F', 'U', 0x4e, 0xf7};
    FakeTransport::Send(wrong, sizeof(wrong));
    assert(!usb.BootloaderRequested());
    orbit::controls::MidiInputEvent event{};
    assert(usb.Poll(event));
    assert(event.type == orbit::controls::MidiInputEventType::SystemExclusive);

    for(int i = 0; i < 128; ++i)
    {
        std::uint8_t note[] = {0x90, 60, 100};
        FakeTransport::Send(note, sizeof(note));
    }
    assert(usb.DroppedEvents() > 0);
    SendRequest();
    assert(usb.BootloaderRequested());
    usb.DiscardPending();
    assert(usb.BootloaderRequested());

    TestInput<false> uart;
    uart.Init();
    SendRequest();
    assert(!uart.BootloaderRequested());
    assert(uart.Poll(event));
    assert(event.type == orbit::controls::MidiInputEventType::SystemExclusive);

    usb.Init();
    assert(!usb.BootloaderRequested());
    SendRequest();
    assert(usb.BootloaderRequested());
    assert(usb.Poll(event));
    assert(event.type == orbit::controls::MidiInputEventType::SystemExclusive);
}
