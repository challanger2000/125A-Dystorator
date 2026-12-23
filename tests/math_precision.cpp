#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include "dsp/FastPositivePower.h"
template<int K> bool verify()
{
    constexpr double ex = K==0?1.4-1.0:1.35;
    double maxRel=0.;
    unsigned long count=0;
    for(int e=-64;e<=64;e++)
    for(int n=0;n<8192;n++)
    {
        const double x=std::ldexp(1.+n/8192.,e);
        const double ref=std::exp(ex*std::log(x));
        const double y=vamp::FastPositivePower<K>::eval(x);
        maxRel=std::max(maxRel,std::abs(y/ref-1.0));
        ++count;
    }
    for(double x:{0.0, std::ldexp(1.,-65), std::ldexp(1.,65),std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN(),-1.0})
    {
        double ref=std::exp(ex*std::log(x)), y=vamp::FastPositivePower<K>::eval(x);
        if(!(ref==y || (std::isnan(ref)&&std::isnan(y))))return false;
    }
    std::printf("power %.17g: %lu points, max relative error %.3g\n",ex,count,maxRel);
    return maxRel<2e-14;
}
int main(){return verify<0>() && verify<1>()?0:1;}
