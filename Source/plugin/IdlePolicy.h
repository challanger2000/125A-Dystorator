#pragma once
#include <algorithm>
#include <cmath>

namespace dyst
{
// Silence is literal zero after the input gate, not a threshold on guitar
// signal. Only the already inaudible amplifier tail gets a numerical limit.
class IdlePolicy
{
public:
    void prepare(double rate) noexcept
    {
        inputLimit=std::max(1,static_cast<int>(2.0*rate));
        outputLimit=std::max(1,static_cast<int>(0.1*rate));
        reset();
    }
    void reset() noexcept { inputRun=outputRun=0; sleeping=false; }
    bool shouldSkip(bool zeroInput,bool noise,bool changes,int count) noexcept
    {
        if(!zeroInput || noise || changes) { reset(); return false; }
        inputRun+=std::min(count,inputLimit-inputRun);
        return sleeping;
    }
    void observe(float ampPeak,int count) noexcept
    {
        // About -114 dBFS peak before cabinet/volume controls. A measurable
        // physical ripple may keep the full amp running at extreme settings.
        if(std::isfinite(ampPeak) && ampPeak<=2e-6f)
            outputRun+=std::min(count,outputLimit-outputRun);
        else outputRun=0;
        sleeping=inputRun>=inputLimit && outputRun>=outputLimit;
    }
    bool isSleeping() const noexcept { return sleeping; }
private:
    int inputLimit=1, outputLimit=1, inputRun=0, outputRun=0;
    bool sleeping=false;
};
}
