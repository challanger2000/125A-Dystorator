#include "dsp/AmpOversampling.h"
#include <cstdio>

int main()
{
    using namespace vamp;
    struct Case { double rate; int reference, economy; };
    const Case cases[] = {
        {22050,8,4}, {32000,8,4}, {44100,8,4}, {48000,8,4},
        {88200,4,4}, {96000,4,4}, {176400,2,2}, {192000,2,2}
    };
    for (const auto& c: cases)
    {
        int reference = 1 << ampOversamplingStages(c.rate);
        int economy = 1 << ampOversamplingStages(c.rate, AmpQuality::Economy);
        int explicitReference = 1 << ampOversamplingStages(c.rate, AmpQuality::Reference);
        if(reference != c.reference || economy != c.economy || explicitReference != reference)
            return 1;
        std::printf("%.0f Hz reference %dx economy %dx\n", c.rate, reference, economy);
    }
    return 0;
}
