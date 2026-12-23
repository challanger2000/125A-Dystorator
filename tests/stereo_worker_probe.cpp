// Exploratory native scheduling benchmark, NOT production plugin code.
#include "dsp/Amp5150.h"
#include <chrono>
#include <ctime>
#include <semaphore>
#include <thread>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <memory>

using namespace vamp;
using Clock=std::chrono::steady_clock;
struct Amp {
 Preamp5150 pre; PowerAmp5150 pa{false};
 explicit Amp(double fs){pre.setChannelTrims(54.,1.,1.);pre.prepare(fs);pre.setModeNow(2);pre.setControls(.69,.5,.5,.6,.46);pa.prepare(fs);pa.setControls(.5,.5);pa.beginSupplySettle();auto settle=[&](double s){for(int i=0;i<int(fs*s);++i)processAmp5150(pre,pa,0,1.);};for(int i=0;i<3;i++){settle(.1);pa.resetSupplyAverage();settle(.1);pa.applySupplyDC();}settle(.15);pa.endSupplySettle();}
 void run(const double* x,double* y,int n){for(int i=0;i<n;++i)y[i]=processAmp5150(pre,pa,x[i],1.)/100.;}
};

int main(){for(int fac:{2,4,8})for(int block:{64,256}){
 const int blocks=int(44100*1.5/block),n=block*fac,len=blocks*n; const double fs=44100.*fac,deadline=1000.*block/44100.;
 std::vector<double> x(len),z(len),seqL(len),seqR(len),parL(len),parR(len),timeS,timeP;
 for(int i=0;i<len;i++){double t=i/fs, e=.2*std::exp(-std::fmod(t,.0625)*15);x[i]=e*(sin(6.2831853071795864769*82.4*t)+.5*sin(6.2831853071795864769*123.6*t));z[i]=e*(sin(6.2831853071795864769*97.9*t)+.4*sin(6.2831853071795864769*146.8*t));}
 auto l=std::make_unique<Amp>(fs),r=std::make_unique<Amp>(fs); auto next=Clock::now(); const auto period=std::chrono::nanoseconds(static_cast<long long>(1e9*block/44100.));
 for(int b=0;b<blocks;b++){auto t=Clock::now();l->run(x.data()+b*n,seqL.data()+b*n,n);r->run(z.data()+b*n,seqR.data()+b*n,n);timeS.push_back(std::chrono::duration<double,std::milli>(Clock::now()-t).count());next+=period;std::this_thread::sleep_until(next);}
 l=std::make_unique<Amp>(fs);r=std::make_unique<Amp>(fs);
 std::binary_semaphore start(0),finish(0);int off=0;bool done=false;std::thread helper([&]{for(;;){start.acquire();if(done)break;r->run(z.data()+off,parR.data()+off,n);finish.release();}});
 next=Clock::now();for(int b=0;b<blocks;b++){auto t=Clock::now();off=b*n;start.release();l->run(x.data()+off,parL.data()+off,n);finish.acquire();timeP.push_back(std::chrono::duration<double,std::milli>(Clock::now()-t).count());next+=period;std::this_thread::sleep_until(next);}
 done=true;start.release();helper.join();bool exact=!std::memcmp(seqL.data(),parL.data(),len*8)&&!std::memcmp(seqR.data(),parR.data(),len*8);
 auto report=[&](const char* label,std::vector<double>& t){double sum=0;int misses=0;for(auto v:t){sum+=v;misses+=v>deadline;}std::sort(t.begin(),t.end());std::printf("%s avg %.3f ms p99 %.3f ms max %.3f ms misses %d/%d; ",label,sum/t.size(),t[size_t(.99*(t.size()-1))],t.back(),misses,blocks);};
 std::printf("%dx block=%d deadline=%.3f ms, exact=%s; ",fac,block,deadline,exact?"YES":"NO");report("serial",timeS);report("parallel",timeP);std::printf("\n");std::fflush(stdout);if(!exact)return 1;
}}
