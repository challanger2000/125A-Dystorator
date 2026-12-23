// Offline circuit-rate test. Input is an analytic coherent sine at the internal
// rate; outputs are raw doubles BEFORE host-rate decimation. This deliberately
// isolates circuit-rate aliasing from the JUCE oversampling filters.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
#include "dsp/Amp5150.h"
#include "dsp/PrecisionDrive.h"

using namespace vamp;
int main(int argc,char** argv)
{
    if(argc!=3){std::fprintf(stderr,"usage: oversampling_probe OUT_DIRECTORY FACTOR\n");return 1;}
    const int factor=std::stoi(argv[2]);
    if(factor!=1&&factor!=2&&factor!=4&&factor!=8&&factor!=16)return 2;
    const double rate=44100.*factor;
    const int n=int(rate), preN=int(rate*.35);
    Preamp5150 pre; PowerAmp5150 pa;
    pre.setChannelTrims(54.,1.,1.);
    pre.prepare(rate);pre.setModeNow(Preamp5150::Red);
    pre.setControls(.69,.5,.5,.6,.46);
    pa.prepare(rate);pa.setControls(.5,.5);
    pa.beginSupplySettle();
    auto settle=[&](double seconds){for(int i=0;i<int(rate*seconds);++i)processAmp5150(pre,pa,0.,1.);};
    for(int pass=0;pass<3;++pass){settle(.1);pa.resetSupplyAverage();settle(.1);pa.applySupplyDC();}
    settle(.15);pa.endSupplySettle();
    struct Case {int hz;double amplitude;};
    const Case cases[]={{997,.25},{2003,.25},{3991,.25},{4999,.25},{2003,.75},{4999,.75}};
    std::vector<double> y(n);
    for(const auto& c:cases)
    {
        const auto start=std::chrono::steady_clock::now();
        // same deterministic excitation before each measurement; let the
        // signal and rail state warm for .35 s, then record exactly 1 s.
        for(int i=-preN;i<n;++i)
        {
            double input=c.amplitude*std::sin(2*kPi*c.hz*i/rate);
            double out=processAmp5150(pre,pa,input,1.)/100.;
            if(!std::isfinite(out))return 3;
            if(i>=0)y[i]=out;
        }
        const auto end=std::chrono::steady_clock::now();
        std::string file=std::string(argv[1])+"/f"+std::to_string(factor)+"-"+std::to_string(c.hz)+"-"+std::to_string(int(c.amplitude*100))+".raw";
        std::ofstream out(file,std::ios::binary);
        out.write(reinterpret_cast<const char*>(y.data()),std::streamsize(y.size()*sizeof(double)));
        if(!out)return 4;
        std::printf("factor=%d hz=%d amp=%.2f seconds=%.6f\n",factor,c.hz,c.amplitude,std::chrono::duration<double>(end-start).count());std::fflush(stdout);
    }
    return 0;
}
