#pragma once
#include <cmath>
#include "Simd.h"

namespace vamp
{
// Keep each residual dot product in its original sequential accumulation
// order, but let the CPU overlap independent rows.
template<int M>
inline void portMatrixTimesCurrent(const double* K,const double (&i)[M],double (&Ki)[M])
{
    int r=0;
    for(;r+4<=M;r+=4)
    {
        const double* k0=K+r*M;
        const double* k1=k0+M;
        const double* k2=k1+M;
        const double* k3=k2+M;
        double a=0.0,b=0.0,c=0.0,d=0.0;
        for(int k=0;k<M;++k){const double v=i[k];a+=k0[k]*v;b+=k1[k]*v;c+=k2[k]*v;d+=k3[k]*v;}
        Ki[r]=a;Ki[r+1]=b;Ki[r+2]=c;Ki[r+3]=d;
    }
    for(;r<M;++r){double a=0.0;for(int k=0;k<M;++k)a+=K[r*M+k]*i[k];Ki[r]=a;}
}

// Contiguous columns for the independent dot products. The accumulation
// order of every row remains identical. A zero current can be omitted
// only when the matrix is finite. Non-finite matrices retain the original
// arithmetic so the existing fault handling still sees invalid results.
template<int M>
inline void portMatrixTimesCurrentT(const double* Kt,const double (&i)[M],double (&Ki)[M], bool finiteK)
{
    static_assert(M%2==0, "Ports are device pairs");
#if VAMP_SIMD_SSE2
    __m128d a[M/2];
    for(int r=0;r<M/2;++r) a[r]=_mm_setzero_pd();
    for(int k=0;k<M;++k)
    {
        if(finiteK && i[k]==0.0) continue;
        const auto v=_mm_set1_pd(i[k]);
        for(int r=0;r<M/2;++r) a[r]=_mm_add_pd(a[r],_mm_mul_pd(_mm_loadu_pd(Kt+k*M+2*r),v));
    }
    for(int r=0;r<M/2;++r) _mm_storeu_pd(Ki+2*r,a[r]);
#else
    for(int r=0;r<M;++r){double a=0.;for(int k=0;k<M;++k)if(!finiteK || i[k]!=0.0)a+=Kt[k*M+r]*i[k];Ki[r]=a;}
#endif
}

// Newton step of the DK port equations  p = p0 + K i(p)  for devices in pairs of ports, as the tubes here: port 2t
// carries a current depending on ports 2t and 2t+1 (plate: Vpk, Vgk), port 2t+1 one depending on itself only (grid).
// With D = dI/dp, block-diagonal 2 x 2 per device ([[d[2t][0], d[2t][1]], [0, d[2t+1][1]]]), the step solves
//        (I - K D) dp = r.
// Written in the current changes q = D dp instead:  (I - D K) q = D r,  dp = r + K q.  A port whose row of D is all
// zero (a grid that does not conduct, a plate below 0 V) has q = 0, so only the ports that conduct are unknowns:
// 6 instead of 12 for six triodes whose grids draw no current, the usual case. The same solution as eliminating
// the full system (identical up to rounding); Gaussian elimination with partial pivoting.
// K: M x M row-major. False if the reduced matrix is singular.
// The active count is dispatched to a fixed-size instance (the same operations in the same order: only unrolled).
template <int M, int N, bool PlatesOnly=false>
inline bool solvePortStepN (const double* K, const double (&d)[M][2], const double (&r)[M], const int* act, double (&dp)[M], const double* Kt);

template <int M>
inline bool solvePortStep (const double* K, const double (&d)[M][2], const double (&r)[M], double (&dp)[M], const double* Kt=nullptr)
{
    int act[M];
    int n = 0;
    for (int k = 0; k < M; k += 2)
    {
        if (d[k][0] != 0.0 || d[k][1] != 0.0) act[n++] = k;
        if (d[k + 1][1] != 0.0) act[n++] = k + 1;
    }
    // Common case: all plates conduct, no grids conduct. The active indices
    // are fixed and can be unrolled without changing the linear solve.
    if(n==M/2)
    {
        bool platesOnly=true;
        for(int k=0;k<M/2;++k) if(act[k]!=2*k) platesOnly=false;
        if(platesOnly) return solvePortStepN<M,M/2,true>(K,d,r,act,dp,Kt);
    }
    switch (n)
    {
        case 0:  for (int k = 0; k < M; ++k) dp[k] = r[k]; return true; // nothing conducts: dp = r
        case 1:  return solvePortStepN<M, 1> (K, d, r, act, dp, Kt);
        case 2:  return solvePortStepN<M, (M < 2 ? M : 2)> (K, d, r, act, dp, Kt);
        case 3:  return solvePortStepN<M, (M < 3 ? M : 3)> (K, d, r, act, dp, Kt);
        case 4:  return solvePortStepN<M, (M < 4 ? M : 4)> (K, d, r, act, dp, Kt);
        case 5:  return solvePortStepN<M, (M < 5 ? M : 5)> (K, d, r, act, dp, Kt);
        case 6:  return solvePortStepN<M, (M < 6 ? M : 6)> (K, d, r, act, dp, Kt);
        case 7:  return solvePortStepN<M, (M < 7 ? M : 7)> (K, d, r, act, dp, Kt);
        case 8:  return solvePortStepN<M, (M < 8 ? M : 8)> (K, d, r, act, dp, Kt);
        case 9:  return solvePortStepN<M, (M < 9 ? M : 9)> (K, d, r, act, dp, Kt);
        case 10: return solvePortStepN<M, (M < 10 ? M : 10)> (K, d, r, act, dp, Kt);
        case 11: return solvePortStepN<M, (M < 11 ? M : 11)> (K, d, r, act, dp, Kt);
        default: return solvePortStepN<M, M> (K, d, r, act, dp, Kt);
    }
}

// Specialize the small Gaussian-elimination steps on the column as well
// as the dimension. Pivot choice, multiplication/addition and summation order
// are unchanged; constant trip counts allow the compiler to unroll/vectorize.
template<int col, int n>
inline bool eliminatePortColumn(double (&a)[n][n+1], double (&invPivot)[n])
{
    int piv=col;
    for(int x=col+1;x<n;++x)
        if(std::abs(a[x][col])>std::abs(a[piv][col])) piv=x;
    if(std::abs(a[piv][col])<1e-300) return false;
    if(piv!=col)
        for(int j=col;j<=n;++j) { const double t=a[col][j]; a[col][j]=a[piv][j]; a[piv][j]=t; }
    invPivot[col]=1.0/a[col][col];
    for(int x=col+1;x<n;++x)
    {
        const double f=a[x][col]*invPivot[col];
        if(f==0.0) continue;
        for(int j=col+1;j<=n;++j) a[x][j]-=f*a[col][j];
    }
    if constexpr(col+1<n) return eliminatePortColumn<col+1,n>(a,invPivot);
    return true;
}

template <int M, int n, bool PlatesOnly>
inline bool solvePortStepN (const double* K, const double (&d)[M][2], const double (&r)[M], const int* act, double (&dp)[M], const double* Kt)
{
    // rows of (I - D K) and D r over the active ports
    double a[n][n + 1];
    for (int x = 0; x < n; ++x)
    {
        const int k = PlatesOnly ? 2*x : act[x];
        const double* Kk = K + k * M;
        if (PlatesOnly || k % 2 == 0)
        {
            const double d0 = d[k][0], d1 = d[k][1];
            const double* Kg = Kk + M;
            for (int y = 0; y < n; ++y) a[x][y] = -(d0 * Kk[PlatesOnly ? 2*y : act[y]] + d1 * Kg[PlatesOnly ? 2*y : act[y]]);
            a[x][n] = d0 * r[k] + d1 * r[k + 1];
        }
        else
        {
            const double d1 = d[k][1];
            for (int y = 0; y < n; ++y) a[x][y] = -d1 * Kk[PlatesOnly ? 2*y : act[y]];
            a[x][n] = d1 * r[k];
        }
        a[x][x] += 1.0;
    }

    double q[n];
    double invPivot[n];
    if constexpr(n>=4 && n<=8)
    {
        if(!eliminatePortColumn<0,n>(a,invPivot)) return false;
    }
    else
    {
        for (int col = 0; col < n; ++col)
        {
            int piv = col;
            for (int x = col + 1; x < n; ++x)
                if (std::abs (a[x][col]) > std::abs (a[piv][col])) piv = x;
            if (std::abs (a[piv][col]) < 1e-300) return false;
            if (piv != col)
                for (int j = col; j <= n; ++j) { const double t = a[col][j]; a[col][j] = a[piv][j]; a[piv][j] = t; }
            invPivot[col] = 1.0 / a[col][col];
            for (int x = col + 1; x < n; ++x)
            {
                const double f = a[x][col] * invPivot[col];
                if (f == 0.0) continue;
                for (int j = col + 1; j <= n; ++j) a[x][j] -= f * a[col][j];
            }
        }
    }
    for (int x = n - 1; x >= 0; --x)
    {
        double s = a[x][n];
        for (int j = x + 1; j < n; ++j) s -= a[x][j] * q[j];
        q[x] = s * invPivot[x];
    }

    if(Kt)
    {
#if VAMP_SIMD_SSE2
        __m128d a[M/2];
        for(int k=0;k<M/2;++k) a[k]=_mm_loadu_pd(r+2*k);
        for(int y=0;y<n;++y)
        {
            const double* col=Kt+(PlatesOnly?2*y:act[y])*M;
            const auto v=_mm_set1_pd(q[y]);
            for(int k=0;k<M/2;++k) a[k]=_mm_add_pd(a[k],_mm_mul_pd(_mm_loadu_pd(col+2*k),v));
        }
        for(int k=0;k<M/2;++k) _mm_storeu_pd(dp+2*k,a[k]);
#else
        for(int k=0;k<M;++k){double a=r[k];for(int y=0;y<n;++y)a+=Kt[act[y]*M+k]*q[y];dp[k]=a;}
#endif
        return true;
    }
    // Independent accumulation chains; each row still visits active ports in
    // the identical order (no cross-row reductions or fused operations).
    int k=0;
    for (; k+4<=M; k+=4)
    {
        const double* k0=K+k*M;
        const double* k1=k0+M;
        const double* k2=k1+M;
        const double* k3=k2+M;
        double s0=r[k], s1=r[k+1], s2=r[k+2], s3=r[k+3];
        for(int y=0;y<n;++y)
        {
            const int a=act[y]; const double v=q[y];
            s0+=k0[a]*v; s1+=k1[a]*v; s2+=k2[a]*v; s3+=k3[a]*v;
        }
        dp[k]=s0; dp[k+1]=s1; dp[k+2]=s2; dp[k+3]=s3;
    }
    for (; k<M; ++k)
    {
        const double* Kk=K+k*M; double s=r[k];
        for(int y=0;y<n;++y) s+=Kk[PlatesOnly ? 2*y : act[y]]*q[y];
        dp[k]=s;
    }
    return true;
}
} // namespace vamp
