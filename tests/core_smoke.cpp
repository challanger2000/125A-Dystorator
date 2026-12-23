#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
#include "dsp/Amp5150.h"
#include "dsp/CabMatch.h"
#include "dsp/InputGate.h"
#include "dsp/PrecisionDrive.h"

using namespace vamp;
int main()
{
    // Native core-only test: not a JUCE/VST3 or in-DAW performance measurement.
    int passed = 0;
    for (int factor : { 1, 2, 4, 8 })
    for (int channel : { Preamp5150::Clean, Preamp5150::Blue, Preamp5150::Red })
    {
        const double fs = 44100.0 * factor;
        const int n = int(fs * 0.25);
        Preamp5150 pre;
        PowerAmp5150 pa;
        pre.setChannelTrims(54.0, 1.0, 1.0);
        pre.prepare(fs);
        pre.setModeNow(channel);
        pre.setControls(0.69, 0.5, 0.5, 0.6, 0.46);
        pa.prepare(fs);
        pa.setControls(0.5, 0.5);
        // Keep excitation independent from the original calibration tests.
        std::vector<double> x(n);
        for (int i = 0; i < n; ++i)
        {
            const double t = i/fs;
            const double env = std::exp(-std::fmod(t, 0.0625)*30.);
            x[i] = env*(0.2*std::sin(2*kPi*82.4*t)+0.1*std::sin(2*kPi*123.6*t));
        }
        double sq = 0., peak = 0.;
        const auto start = std::chrono::steady_clock::now();
        for (double v : x)
        {
            double y = processAmp5150(pre, pa, v, 1.0) / 100.0;
            if (!std::isfinite(y)) return 1;
            peak = std::max(peak, std::abs(y));
            sq += y*y;
        }
        const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        if (!(sq > 1e-12 && peak < 100.0)) return 2;
        std::printf("PASS channel=%d factor=%d peak=%.6f core load=%.1f%%\n", channel, factor, peak, elapsed/0.25*100.0);
        ++passed;
    }
    {
        PrecisionDrive pd; TubeScreamer9 ts;
        pd.prepare(176400.0); ts.prepare(176400.0);
        pd.setControls(0.0,0.5,3,0.7); ts.setControls(0.0,0.5,0.7);
        double a=0,b=0;
        for (int i=0;i<17640;i++)
        {
            double x=0.25*std::sin(2*kPi*220*i/176400.);
            double p=pd.process(x), t=ts.process(x);
            if (!std::isfinite(p)||!std::isfinite(t)) return 3;
            a+=p*p;b+=t*t;
        }
        if(a<=1e-12||b<=1e-12) return 4;
        std::puts("PASS both pedal models"); ++passed;
    }
    {
        InputGate gate; gate.prepare(44100.0);
        std::vector<float> x(44100,1e-5f); gate.process(x.data(),int(x.size()),-50.0f,20.0f);
        if(!std::isfinite(x.back()) || std::abs(x.back())>1e-7f) return 5;
        std::puts("PASS input gate closes on quiet input"); ++passed;
    }
    {
        Biquad f[5]; setupFallbackCab(f,44100.0);
        double power=0;
        for (int i=0;i<4096;i++)
        {
            float x=i==0?1.f:0.f;
            for(auto& q:f)x=q.process(x);
            if(!std::isfinite(x))return 6;
            power+=double(x)*x;
        }
        if(power<=1e-12)return 7;
        float ir[] = {1.f,0.f,0.f,0.f}, quieter[] = {0.25f,0.f,0.f,0.f};
        double a=cabMatchGain(ir,4,44100.0), b=cabMatchGain(quieter,4,44100.0);
        if(!(a>0&&std::isfinite(a)&&std::abs(b/a-4.0)<1e-6))return 8;
        std::puts("PASS built-in cab and IR level match"); ++passed;
    }
    std::printf("Core smoke: %d/15 PASS\n",passed);
    return passed==15?0:9;
}
