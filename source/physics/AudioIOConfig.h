#pragma once

// Design premises for bpbp1 audio I/O.
// Project verdict remains FAILED until Gate F.

#include <cstdint>

namespace bpbp1 {

// Sample rate: host/device selectable up to 384 kHz.
static constexpr double kMinSampleRateHz = 44100.0;
static constexpr double kMaxSampleRateHz = 384000.0;

// Bit depth: 16 / 24 / 32 bit are supported preferences.
// Real-time processing uses float32 or float64 internally; the host/device
// performs conversion to integer PCM (16/24/32) when required.
enum class BitDepth : std::uint8_t
{
    Bit16 = 16,
    Bit24 = 24,
    Bit32 = 32
};

inline bool isSupportedSampleRate (double srHz) noexcept
{
    return srHz >= kMinSampleRateHz && srHz <= kMaxSampleRateHz;
}

inline bool isSupportedBitDepth (int bits) noexcept
{
    return bits == 16 || bits == 24 || bits == 32;
}

inline constexpr int kDefaultBitDepth = 32;
inline constexpr double kDefaultSampleRateHz = 48000.0;

} // namespace bpbp1
