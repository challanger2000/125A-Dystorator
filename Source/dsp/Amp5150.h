#pragma once
#include "PowerAmp5150.h"
#include "Preamp5150.h"

namespace vamp
{
// One sample of preamp -> post-gain (Master) -> power amp, with the preamp running on the power amp's supply
// rails: it gets V1+ / V2+ as they are now and reports what it draws, which sags them for the next sample.
// post: channel post-gain trim (AmpSim kChannelPost). Returns volts across the speaker.
inline double processAmp5150 (Preamp5150& pre, PowerAmp5150& pa, double vin, double post)
{
    pre.setRails (pa.getRailV1(), pa.getRailV2());
    const double v = pre.process (vin) * post;
    double i1, i2;
    pre.railCurrents (i1, i2);
    pa.setPreampLoad (i1, i2);
    return pa.process (v);
}
// Eco only: the complete preamp retains its selected oversampling rate.
// The nonlinear power circuit and supply step at half that rate (never
// below 2x in the plugin). 17-tap halfbands give exactly 16 high-rate
// samples of combined filter delay. No allocation, no shared channel state.
struct EcoHalfband
{
    static constexpr double c[17]={0,-0.0018122365770621186,0,0.015604176001819797,0,-0.066202814737715276,0,0.30241087531295763,0.5,0.30241087531295763,0,-0.066202814737715276,0,0.015604176001819797,0,-0.0018122365770621186,0};
    double z[34]{};int pos=0;
    void push(double x){z[pos]=z[pos+17]=x;if(++pos==17)pos=0;}
    double eval()const {const double* p=z+pos;return c[8]*p[8]+c[1]*(p[1]+p[15])+c[3]*(p[3]+p[13])+c[5]*(p[5]+p[11])+c[7]*(p[7]+p[9]);}
};
struct EcoRateBridge
{
    EcoHalfband down,up;
    static constexpr int latency(int factor) noexcept {return factor>=4?16/factor:0;}
    bool odd=false;double load1=0.,load2=0.;
    double run(Preamp5150& pre,PowerAmp5150& pa,double x,double post=1.0)
    {
        pre.setRails(pa.getRailV1(),pa.getRailV2());
        down.push(pre.process(x)*post);
        double i1,i2; pre.railCurrents(i1,i2);load1+=i1;load2+=i2;
        double out=0.0;
        if(odd){pa.setPreampLoad(load1*.5,load2*.5);load1=load2=0.;out=pa.process(down.eval());}
        up.push(odd?out*2.:0.);
        odd=!odd;return up.eval();
    }
};
} // namespace vamp
