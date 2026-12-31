#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace orbit::controls
{
// libDaisy's MIDI parser removes the F0 and F7 framing bytes.
inline bool IsBootloaderRequest(const std::uint8_t* data, std::size_t size)
{
    constexpr std::uint8_t request[]
        = {0x7d, 0x53, 0x51, 0x01, 0x30, 'D', 'F', 'U', 0x4f};
    return data != nullptr && size == sizeof(request)
           && std::equal(request, request + size, data);
}
} // namespace orbit::controls
