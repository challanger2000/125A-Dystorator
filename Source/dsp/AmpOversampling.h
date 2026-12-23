#pragma once

namespace vamp
{
// All selections cap the original reference rate policy; no change to the
// circuit model. The numeric values are also the persisted maximum factors.
enum class AmpQuality { Off = 1, Low = 2, Economy = 4, Reference = 8 };

constexpr int ampOversamplingStages(double sampleRate, AmpQuality quality = AmpQuality::Reference) noexcept
{
    constexpr double minReferenceRate = 352800.0;
    int stages = 1;
    while (sampleRate * (1 << stages) < minReferenceRate && stages < 3)
        ++stages;
    const int cap = static_cast<int>(quality);
    // Never request a lower circuit rate than 44.1 kHz on a low-rate host.
    while (stages > 0 && (1 << stages) > cap && sampleRate * (1 << (stages - 1)) >= 44100.0) --stages;
    return stages;
}
}
