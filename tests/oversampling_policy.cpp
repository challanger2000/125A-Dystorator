#include "dsp/AmpOversampling.h"
#include <cstdio>

int main()
{
    using namespace vamp;
    struct Case { double rate; int reference, economy, low, off; };
    const Case cases[] = {
        {22050,8,4,2,2}, {32000,8,4,2,2}, {44100,8,4,2,1}, {48000,8,4,2,1},
        {88200,4,4,2,1}, {96000,4,4,2,1}, {176400,2,2,2,1}, {192000,2,2,2,1}
    };
    for (const auto& c: cases)
    {
        int reference = 1 << ampOversamplingStages(c.rate);
        int economy = 1 << ampOversamplingStages(c.rate, AmpQuality::Economy);
        int explicitReference = 1 << ampOversamplingStages(c.rate, AmpQuality::Reference);
        int low = 1 << ampOversamplingStages(c.rate, AmpQuality::Low);
        int off = 1 << ampOversamplingStages(c.rate, AmpQuality::Off);
        if(reference != c.reference || economy != c.economy || explicitReference != reference || low!=c.low || off!=c.off)
            return 1;
        std::printf("%.0f Hz reference %dx economy %dx low %dx off %dx\n", c.rate, reference, economy, low, off);
    }
    return 0;
}
