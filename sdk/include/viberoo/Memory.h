#pragma once

#include <cstddef>
#include <cstdint>

namespace viberoo
{
namespace memory
{
// 64 MiB external SDRAM is available on Viberoo-class Daisy Seed boards.
// Placement must be made in the platform implementation/linker when large
// buffers are declared. Small DSP state belongs in DTCM for lowest latency.
constexpr std::size_t ExternalSdramBytes = 64U * 1024U * 1024U;
constexpr std::size_t ExecutableSramBytes = 480U * 1024U;

struct Layout
{
    std::size_t dtcm_bytes;
    std::size_t sdram_bytes;
    std::size_t qspi_bytes;
};
}
}
