#include "plugin/IdlePolicy.h"
#include <cstdio>
int main()
{
    dyst::IdlePolicy p;
    p.prepare(44100.);
    int n=63;
    // Loud tail and input always keep model awake.
    for(int i=0;i<2000;++i) { if(p.shouldSkip(true,false,false,n)) return 1; p.observe(.01f,n); }
    if(p.isSleeping())return 2;
    for(int i=0;i<100;++i) { p.shouldSkip(true,false,false,n);p.observe(1e-7f,n); }
    if(!p.isSleeping() || !p.shouldSkip(true,false,false,n)) return 3;
    if(p.shouldSkip(false,false,false,1)||p.isSleeping())return 4;
    for(int i=0;i<1500;++i){p.shouldSkip(true,false,false,n);p.observe(0.f,n);}
    if(!p.isSleeping())return 5;
    if(p.shouldSkip(true,true,false,n)||p.isSleeping())return 6;
    for(int i=0;i<1500;++i){p.shouldSkip(true,false,false,n);p.observe(0.f,n);}
    if(!p.isSleeping())return 7;
    if(p.shouldSkip(true,false,true,n)||p.isSleeping())return 8;
    std::puts("PASS: idle policy, loud tail, zero input, immediate wake, noise and automation");
}
