#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <limits>
#include "dsp/PortSolve.h"
// Freeze the upstream v1.0.0 solver rather than treating a rewritten oracle
// as reference. Only its namespace is changed for side-by-side testing.
#define vamp original_vamp
#include "reference/PortSolve.h"
#undef vamp

template<int M> bool check()
{
    std::mt19937_64 gen(0x125A+M);
    std::uniform_real_distribution<double> value(-1.,1.);
    for(unsigned mask=0;mask<(1U<<M);++mask)
    {
        for(int variant=0;variant<8;variant++)
        {
            double K[M*M], Kt[M*M], d[M][2]{}, r[M], a[M]{}, b[M]{}, c[M]{};
            for(double& k:K) k=value(gen)*(variant==0?4.:0.05);
            for(double& x:r)x=value(gen);
            for(int j=0;j<M;++j)for(int k=0;k<M;++k)Kt[k*M+j]=K[j*M+k];
            for(int j=0;j<M;j++)
            {
                if(mask&(1U<<j))
                {
                    if(j%2==0)d[j][0]=value(gen);
                    d[j][1]=value(gen);
                }
            }
            const bool x=original_vamp::solvePortStep<M>(K,d,r,a);
            const bool y=vamp::solvePortStep<M>(K,d,r,b);
            const bool z=vamp::solvePortStep<M>(K,d,r,c,Kt);
            if(x!=y || x!=z || (x && (std::memcmp(a,b,sizeof a)||std::memcmp(a,c,sizeof a)))) return false;
            double dot[M], ref[M]{};
            for(int j=0;j<M;j++)for(int k=0;k<M;k++)ref[j]+=K[j*M+k]*r[k];
            vamp::portMatrixTimesCurrent<M>(K,r,dot);
            if(std::memcmp(dot,ref,sizeof dot))return false;
            vamp::portMatrixTimesCurrentT<M>(Kt,r,dot,true);
            if(std::memcmp(dot,ref,sizeof dot))return false;
            for(int k=0;k<M;++k)if((mask&(1U<<k))==0)r[k]=0.0;
            for(int j=0;j<M;++j){ref[j]=0.;for(int k=0;k<M;++k)ref[j]+=K[j*M+k]*r[k];}
            vamp::portMatrixTimesCurrentT<M>(Kt,r,dot,true);
            if(std::memcmp(dot,ref,sizeof dot))return false;
            // Do not suppress a non-finite matrix element multiplied by zero.
            r[0]=0.; Kt[0]=std::numeric_limits<double>::infinity();
            vamp::portMatrixTimesCurrentT<M>(Kt,r,dot,false);
            if(!std::isnan(dot[0]))return false;
        }
    }
    std::printf("M=%d: %u solver and row-product scenarios (plain, transposed, sparse) bit-identical\n",M,8U*(1U<<M));
    return true;
}
int main(){return check<4>()&&check<10>()&&check<12>()?0:1;}
