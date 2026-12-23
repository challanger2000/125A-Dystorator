#pragma once

namespace vamp
{
// Reference preserves the original automatic minimum circuit rate.
// Economy caps the original policy at 4x; it is deliberately opt-in.
enum class AmpQuality { Reference, Economy };

constexpr int ampOversamplingStages(double sampleRate, AmpQuality quality = AmpQuality::Reference) noexcept
{
    constexpr double minReferenceRate = 352800.0;
    int stages = 1;
    while (sampleRate * (1 << stages) < minReferenceRate && stages < 3)
        ++stages;
    if (quality == AmpQuality::Economy && stages > 2)
        stages = 2;
    return stages;
}
}
