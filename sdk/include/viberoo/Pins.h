#pragma once

namespace viberoo
{
// Canonical public control identifiers. Physical Daisy GPIO assignments are
// intentionally not exposed to applications.
struct Hardware
{
    static constexpr unsigned EncoderCount = 6;
    static constexpr unsigned PanelButtonCount = 9;
    static constexpr unsigned DisplayWidth = 480;
    static constexpr unsigned DisplayHeight = 320;
};
}
