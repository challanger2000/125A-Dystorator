#pragma once
#include <algorithm>
#include <cmath>
#include "DKCircuit.h"
namespace vamp {
template<int M>
struct AffineEco
{
    bool valid=false;
    int delay=0, n=0, act[M], perm[M];
    double response[(M+2)*(2*M)];
    double lu[M][M],invDiag[M],centerP[M],centerI[M],centerP0[M],D[M][2],screen[2],ds[2];
    void clear(){valid=false;delay=0;}
    bool build(const double* K,const double (&p)[M],const double (&i)[M],const double (&d)[M][2],const double* scr)
    {
        valid=false;n=0;
        for(int j=0;j<M;++j)
        {
            centerP[j]=p[j];centerI[j]=i[j];D[j][0]=d[j][0];D[j][1]=d[j][1];
            double ki=0.;for(int k=0;k<M;++k)ki+=K[j*M+k]*i[k];
            centerP0[j]=p[j]-ki;
            if(d[j][0]!=0.0||d[j][1]!=0.0||(M==10&&(j==4||j==6)))act[n++]=j;
        }
        for(int t=0;t<2;++t)
        {
            const int j=4+t*2;screen[t]=scr[t];
            if constexpr(M==10) { if (!(scr[t]>100.0 && std::isfinite(scr[t]))) return false; ds[t]=(1.35*i[j]-p[j+1]*d[j][1])/scr[t]; }
            else ds[t]=0.;
        }
        for(int a=0;a<n;++a)
        {
            int k=act[a];perm[a]=a;
            for(int b=0;b<n;++b)lu[a][b]=(a==b?1.:0.)-(k%2?d[k][1]*K[k*M+act[b]]:d[k][0]*K[k*M+act[b]]+d[k][1]*K[(k+1)*M+act[b]]);
        }
        for(int j=0;j<n;++j)
        {
            int piv=j;for(int a=j+1;a<n;++a)if(std::abs(lu[a][j])>std::abs(lu[piv][j]))piv=a;
            if(!std::isfinite(lu[piv][j])||std::abs(lu[piv][j])<1e-20)return false;
            if(piv!=j){for(int b=0;b<n;++b)std::swap(lu[piv][b],lu[j][b]);std::swap(perm[piv],perm[j]);}
            invDiag[j]=1./lu[j][j];
            for(int a=j+1;a<n;++a){double f=(lu[a][j]*=invDiag[j]);for(int b=j+1;b<n;++b)lu[a][b]-=f*lu[j][b];}
        }
        // The entire local small-signal state-space response is now constant.
        // Form its columns once, not a triangular solve on every audio sample.
        for(int col=0;col<M+2;++col)
        {
            double rhs[M]{},q[M]{};
            for(int a=0;a<n;++a)
            {
                const int k=act[a];
                if(col<M){if(k%2){if(col==k)rhs[a]=D[k][1];}else{if(col==k)rhs[a]=D[k][0];else if(col==k+1)rhs[a]=D[k][1];}}
                else if constexpr(M==10){if(k==4+2*(col-M))rhs[a]=ds[col-M];}
            }
            for(int a=0;a<n;++a){double y=rhs[perm[a]];for(int b=0;b<a;++b)y-=lu[a][b]*q[b];q[a]=y;}
            for(int a=n-1;a>=0;--a){double y=q[a];for(int b=a+1;b<n;++b)y-=lu[a][b]*q[b];q[a]=y*invDiag[a];}
            double* out=response+col*(2*M);
            for(int k=0;k<M;++k){double v=col==k?1.:0.;for(int a=0;a<n;++a)v+=K[k*M+act[a]]*q[a];out[k]=v;out[M+k]=0.;}
            for(int a=0;a<n;++a)out[M+act[a]]=q[a];
        }
        for (double v:response) if (!std::isfinite(v)) return false;
        valid=true;return true;
    }
    template<class P0>
    bool run(const P0& p0,const double* scr,double (&p)[M],double (&i)[M]) const
    {
        constexpr double sm=1.5;
        if(std::abs(scr[0]-screen[0])>sm||std::abs(scr[1]-screen[1])>sm)return false;
        double r[M+2],dp[2*M];
        for(int k=0;k<M;++k)r[k]=p0[k]-centerP0[k];
        r[M]=scr[0]-screen[0];r[M+1]=scr[1]-screen[1];
        DKCircuit::matVecT(response,2*M,2*M,M+2,r,dp);
        for(int k=0;k<M;k+=2)
        {
            bool pent=M==10&&(k==4||k==6);
            const double bP=pent?20.:4.;
            const double bG=pent?.6:.03;
            if(!(std::abs(dp[k])<bP&&std::abs(dp[k+1])<bG&&centerP[k]+dp[k]>10.0))return false;
            // Do not linearize across grid conduction or near the flyback knee.
            if(centerP[k+1]>0.05&&centerP[k+1]<0.45)return false;
            if((centerP[k+1]-.25)*(centerP[k+1]+dp[k+1]-.25)<0.)return false;
        }
        for(int k=0;k<M;++k) if (!std::isfinite(dp[k]+dp[M+k])) return false;
        for(int k=0;k<M;++k){p[k]=centerP[k]+dp[k];i[k]=centerI[k]+dp[M+k];}
        return true;
    }
};
}
