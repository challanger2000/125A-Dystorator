// Native deterministic comparison probe. Build twice against frozen and candidate
// source headers with the same compiler/flags; compare double output files.
// Does not exercise JUCE oversampling filters, host callbacks or VST3 packaging.
#include <algorithm>
#include <chrono>
#include <ctime>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
#include "dsp/Amp5150.h"
#include "dsp/PrecisionDrive.h"

using namespace vamp;
int main(int argc, char** argv)
{
    if (argc != 4 && argc != 5) { std::fprintf(stderr, "usage: parity_probe OUT.raw FACTOR SCENARIO [oversampled-f64-mono.raw]\n"); return 1; }
    const int factor = std::stoi(argv[2]), scenario = std::stoi(argv[3]);
    if ((factor != 1 && factor != 2 && factor != 4 && factor != 8) || scenario < 0 || scenario > 5) return 2;
    const double fs = 44100.0 * factor;
    std::vector<double> x(size_t(fs * 0.75));
    if (argc == 5)
    {
        std::ifstream in(argv[4], std::ios::binary);
        if (!in.read(reinterpret_cast<char*>(x.data()), std::streamsize(x.size()*sizeof(double)))) return 3;
    }
    else for (size_t j=0;j<x.size();j++)
    {
        const double t=double(j)/fs;
        const double env = std::fmod(t,0.25)<0.2 ? std::exp(-std::fmod(t,0.0625)*30.) : 0.;
        double f=82.4;
        if(t>0.5) f=164.8;
        x[j]=env*(0.2*std::sin(2*kPi*f*t)+0.1*std::sin(2*kPi*1.5*f*t)+0.06*std::sin(2*kPi*3.*f*t));
    }
    Preamp5150 pre;
#ifdef DYSTORATOR_PRODUCTION_POWER
    PowerAmp5150 pa(false);
#else
    PowerAmp5150 pa;
#endif
    const bool eco = std::getenv("DYSTORATOR_ECO_MODEL") != nullptr;
    const bool hybrid=eco && factor>=4;
    EcoRateBridge bridge;
    auto proc=[&](double v){return hybrid?bridge.run(pre,pa,v):processAmp5150(pre,pa,v,1.0);};
    pre.setEcoMode(eco);pa.setEcoMode(eco);
    const int channel = scenario % 3;
    pre.setChannelTrims(54.0,1.0,1.0);
    pre.prepare(fs); pre.setModeNow(channel);
    pre.setControls(0.69,0.5,0.5,0.6,0.46);
    pa.prepare(hybrid?fs*.5:fs); pa.setControls(0.5,0.5);
    // Follow the shared-rail settling sequence from the original wrapper.
    pa.beginSupplySettle();
    auto settle=[&](double seconds){for(int i=0;i<int(fs*seconds);++i) proc(0.0);};
    for(int pass=0;pass<3;++pass){settle(0.1);pa.resetSupplyAverage();settle(0.1);pa.applySupplyDC();}
    settle(0.15);pa.endSupplySettle();
    PrecisionDrive pd; TubeScreamer9 ts;
    pd.prepare(fs); ts.prepare(fs);
    pd.setControls(0.0,0.5,3,0.7); ts.setControls(0.0,0.5,0.7);
    std::vector<double> y(x.size());
    const auto start=std::chrono::steady_clock::now();
    const auto cpuStart=std::clock();
    for (size_t i=0;i<x.size();++i)
    {
        if(i==x.size()/3 && scenario>=3) {
            pre.setControls(0.91,0.35,0.65,0.4,0.67); pa.setControls(0.72,0.35);
        }
        if(i==2*x.size()/3 && scenario>=3){
            pre.setMode((channel+1)%3); pre.setCrunch(false); pre.setBright(false);
        }
        double v=x[i]*(scenario>=3?1.5:1.0);
        if(scenario==3 || scenario==5)v=pd.process(v);
        else if(scenario==4)v=ts.process(v);
        y[i]=proc(v)/100.0;
        if(!std::isfinite(y[i])) return 4;
    }
    const double cpuSeconds=double(std::clock()-cpuStart)/CLOCKS_PER_SEC;
    const double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::ofstream out(argv[1], std::ios::binary); out.write(reinterpret_cast<const char*>(y.data()),std::streamsize(y.size()*sizeof(double)));
    if(!out) return 5;
    std::printf("factor=%d scenario=%d samples=%zu seconds=%.9f cpu=%.9f\n",factor,scenario,y.size(),elapsed,cpuSeconds);
}
