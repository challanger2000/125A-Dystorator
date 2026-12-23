#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace vamp
{
// Positive normal double power for the two fixed exponents of the tube models.
// The float exponent is decomposed exactly into a binary exponent and mantissa.
// A 256-entry mantissa table and a fifth-order binomial expansion on a tiny
// interval replace exp(log(x)*p). Out-of-range inputs use the original formula.
// The reference-precision path is deliberately not changed.
template<int Kind>
class FastPositivePower
{
    static constexpr double p = Kind == 0 ? 1.4 - 1.0 : 1.35;
    static constexpr int kMinExponent=-64, kMaxExponent=64;
    static constexpr int kBits=8, kCount=1<<kBits;
    static constexpr std::uint64_t kFractionMask=(std::uint64_t(1)<<52)-1;
    static constexpr std::uint64_t kLowMask=(std::uint64_t(1)<<(52-kBits))-1;
    struct Entry { double value, inverse; };
    Entry table[kCount];
    double scale[kMaxExponent-kMinExponent+1];
    FastPositivePower()
    {
        for(int i=0;i<kCount;++i)
        {
            const double b=1.0+double(i)/kCount;
            table[i]={std::exp(p*std::log(b)),1.0/b};
        }
        for(int e=kMinExponent;e<=kMaxExponent;++e)
            scale[e-kMinExponent]=std::exp(p*std::log(std::ldexp(1.0,e)));
    }
    static const FastPositivePower& instance()
    {
        static const FastPositivePower t;
        return t;
    }
public:
    // Called during the existing tube-table preparation, before realtime use.
    static void prepare()
    {
#ifndef DYSTORATOR_REFERENCE_POWER
        (void)instance();
#endif
    }
    static inline double eval(double x,bool eco=false)
    {
#ifdef DYSTORATOR_REFERENCE_POWER
        return std::exp(p*std::log(x));
#else
        static_assert(sizeof(double)==sizeof(std::uint64_t) && std::numeric_limits<double>::is_iec559,
                      "FastPositivePower requires IEEE binary64");
        std::uint64_t bits;
        std::memcpy(&bits,&x,sizeof bits);
        const int e=int((bits>>52)&0x7ff)-1023;
        if ((bits>>63)!=0 || e<kMinExponent || e>kMaxExponent)
            return std::exp(p*std::log(x));
        const auto& t=instance();
        const std::uint64_t frac=bits&kFractionMask;
        const Entry& c=t.table[frac>>(52-kBits)];
        const double u=(double(frac&kLowMask)*0x1p-52)*c.inverse;
        constexpr double c2=p*(p-1.0)/2.0;
        constexpr double c3=c2*(p-2.0)/3.0;
        constexpr double c4=c3*(p-3.0)/4.0;
        constexpr double c5=c4*(p-4.0)/5.0;
        const double polynomial=eco ? 1.0+u*(p+u*c2) : 1.0+u*(p+u*(c2+u*(c3+u*(c4+u*c5))));
        return (c.value*t.scale[e-kMinExponent])*polynomial;
#endif
    }
};
}
