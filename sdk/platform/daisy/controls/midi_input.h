#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "daisy_seed.h"
#include "controls/bootloader_request.h"
#include "hid/midi_parser.h"

namespace orbit::controls
{
enum class MidiInputEventType : std::uint8_t
{
    NoteOn,
    NoteOff,
    PitchBend,
    ControlChange,
    SystemExclusive,
};

struct MidiInputEvent
{
    MidiInputEventType type;
    std::uint8_t       channel;
    std::uint8_t       note;
    std::uint8_t       velocity;
    // Signed MIDI pitch bend: -8192 at minimum, 0 at center, +8191 at maximum.
    std::int16_t value = 0;
    std::uint8_t controller = 0;
    std::uint8_t control_value = 0;
    std::uint8_t sysex_size = 0;
    std::array<std::uint8_t, SYSEX_BUFFER_LEN> sysex_data{};
};

// Shared parser and bounded event queue for USB and 31.25 kbaud UART MIDI.
// Keeping both transports on the same queue policy prevents dense controller
// streams from displacing Note Off events.
template <typename Transport, bool DetectBootloaderRequest = false>
class MidiInput
{
  public:
    using EventType = MidiInputEventType;
    using Event = MidiInputEvent;

    bool BootloaderRequested() const { return bootloader_requested_; }

    // Returns true if receive had stopped and was restarted.
    bool Service()
    {
        if(transport_.RxActive())
            return false;
        parser_.Reset();
        transport_.FlushRx();
        transport_.StartRx(ReceiveBytes, this);
        return true;
    }

    bool Poll(Event& event)
    {
        const std::uint8_t read = read_index_;
        if(read == write_index_)
            return false;
        event = queue_[read];
        __DMB();
        read_index_ = static_cast<std::uint8_t>((read + 1) % queue_capacity);
        return true;
    }

    void Send(std::uint8_t* bytes, std::size_t size)
    {
        transport_.Tx(bytes, size);
    }

    void DiscardPending()
    {
        const std::uint8_t write = write_index_;
        __DMB();
        read_index_ = write;
    }

    std::uint32_t DroppedEvents() const { return dropped_events_; }
    std::uint32_t CoalescedContinuousEvents() const
    {
        return coalesced_continuous_events_;
    }
    std::uint32_t ThrottledContinuousEvents() const
    {
        return throttled_continuous_events_;
    }
    std::uint8_t QueueHighWater() const { return queue_high_water_; }

  protected:
    void InitTransport(const typename Transport::Config& config)
    {
        parser_.Init();
        read_index_ = 0;
        write_index_ = 0;
        dropped_events_ = 0;
        coalesced_continuous_events_ = 0;
        throttled_continuous_events_ = 0;
        queue_high_water_ = 0;
        bootloader_requested_ = false;
        transport_.Init(config);
        transport_.StartRx(ReceiveBytes, this);
    }

  private:
    static void ReceiveBytes(std::uint8_t* bytes,
                             std::size_t   size,
                             void*         context)
    {
        static_cast<MidiInput*>(context)->ParseBytes(bytes, size);
    }

    void ParseBytes(const std::uint8_t* bytes, std::size_t size)
    {
        for(std::size_t index = 0; index < size; ++index)
        {
            daisy::MidiEvent midi_event;
            if(!parser_.Parse(bytes[index], &midi_event))
                continue;

            if(midi_event.type == daisy::NoteOn)
            {
                const auto note = midi_event.AsNoteOn();
                PushFromInterrupt({note.velocity == 0 ? EventType::NoteOff
                                                      : EventType::NoteOn,
                                   static_cast<std::uint8_t>(note.channel),
                                   note.note,
                                   note.velocity});
            }
            else if(midi_event.type == daisy::NoteOff)
            {
                const auto note = midi_event.AsNoteOff();
                PushFromInterrupt({EventType::NoteOff,
                                   static_cast<std::uint8_t>(note.channel),
                                   note.note,
                                   note.velocity});
            }
            else if(midi_event.type == daisy::PitchBend)
            {
                const auto bend = midi_event.AsPitchBend();
                PushFromInterrupt({EventType::PitchBend,
                                   static_cast<std::uint8_t>(bend.channel),
                                   0,
                                   0,
                                   bend.value});
            }
            else if(midi_event.type == daisy::ControlChange)
            {
                const auto control = midi_event.AsControlChange();
                PushFromInterrupt(
                    {EventType::ControlChange,
                     static_cast<std::uint8_t>(control.channel),
                     0,
                     0,
                     0,
                     control.control_number,
                     control.value});
            }
            else if(midi_event.type == daisy::SystemCommon
                    && midi_event.sc_type == daisy::SystemExclusive)
            {
                const auto message = midi_event.AsSystemExclusive();
                if(DetectBootloaderRequest
                   && IsBootloaderRequest(message.data, message.length))
                    bootloader_requested_ = true;
                Event event{};
                event.type = EventType::SystemExclusive;
                event.sysex_size = static_cast<std::uint8_t>(message.length);
                for(std::uint8_t byte = 0; byte < event.sysex_size; ++byte)
                    event.sysex_data[byte] = message.data[byte];
                PushFromInterrupt(event);
            }
        }
    }

    void PushFromInterrupt(const Event& event)
    {
        const std::uint8_t write = write_index_;
        const bool continuous
            = event.type == EventType::PitchBend
              || (event.type == EventType::ControlChange
                  && event.controller >= 22 && event.controller <= 28);
        if(continuous && write != read_index_)
        {
            const std::uint8_t last
                = write == 0 ? queue_capacity - 1 : write - 1;
            // Never rewrite the entry currently owned by the consumer.
            if(last != read_index_ && queue_[last].type == event.type
               && queue_[last].channel == event.channel
               && (event.type != EventType::ControlChange
                   || queue_[last].controller == event.controller))
            {
                queue_[last] = event;
                ++coalesced_continuous_events_;
                return;
            }
        }
        const std::uint8_t depth
            = write >= read_index_ ? write - read_index_
                                   : queue_capacity - read_index_ + write;
        if(depth > queue_high_water_)
            queue_high_water_ = depth;
        // Reserve sixteen slots for notes and transport actions.
        if(continuous && depth >= queue_capacity - 16)
        {
            ++throttled_continuous_events_;
            return;
        }
        const std::uint8_t next
            = static_cast<std::uint8_t>((write + 1) % queue_capacity);
        if(next == read_index_)
        {
            ++dropped_events_;
            return;
        }
        queue_[write] = event;
        __DMB();
        write_index_ = next;
        if(static_cast<std::uint8_t>(depth + 1) > queue_high_water_)
            queue_high_water_ = static_cast<std::uint8_t>(depth + 1);
    }

    static constexpr std::uint8_t queue_capacity = 128;
    Transport transport_;
    daisy::MidiParser parser_;
    std::array<Event, queue_capacity> queue_{};
    volatile std::uint8_t read_index_ = 0;
    volatile std::uint8_t write_index_ = 0;
    volatile std::uint32_t dropped_events_ = 0;
    volatile std::uint32_t coalesced_continuous_events_ = 0;
    volatile std::uint32_t throttled_continuous_events_ = 0;
    volatile std::uint8_t queue_high_water_ = 0;
    volatile bool bootloader_requested_ = false;
};
} // namespace orbit::controls
