#include "WPStanceControl.h"
#include <cassert>
#include <iostream>
#include <limits>
int main()
{
    using namespace WPStanceControl;
    TransferFilter f;
    for(int i=0;i<8;++i) assert(!f.Tick(true,800,200,1000,0.02,0.6));
    assert(f.Tick(true,800,200,1000,0.02,0.6));
    assert(!f.Tick(false,800,200,1000,0.02,0.6));
    assert(f.ReadyTicks==0 && f.TotalN==0);
    for(int i=0;i<20;++i) assert(!f.Tick(true,400,600,1000,0.02,0.6));
    f.Reset();
    for(int i=0;i<20;++i) assert(!f.Tick(true,800,200,1000,0.08,0.6));
    f.Reset();
    int releases=0;
    for(int i=0;i<30;++i) if(f.Tick(true,i%2?750:590,i%2?250:410,1000,0.02,0.6)) ++releases;
    assert(releases>0);
    assert(!f.Tick(true,0,1000,1000,0.02,0.6));
    assert(!f.Tick(true,std::numeric_limits<double>::quiet_NaN(),0,1000,0.02,0.6));
    assert(f.TotalN==0);
    assert(CaptureHorizonSeconds(0.8)>0.28);
    assert(CaptureHorizonSeconds(0.8)<0.29);
    assert(CaptureHorizonSeconds(-1)==0);
    assert(CaptureHorizonSeconds(std::numeric_limits<double>::infinity())==0);
    int samples=0;
    for(int load=0;load<=1000;load+=10) for(int gap=0;gap<=20;++gap)
    {
        f.Reset();
        for(int i=0;i<30;++i) {
            const bool ready=f.Tick(true,load,1000-load,1000,gap/100.0,0.6);
            if(ready) assert(load>=600 && gap<8 && f.ReadyTicks==6);
            assert(f.StanceN>=0 && f.TotalN>=f.StanceN-1e-10);
            ++samples;
        }
    }
    std::cout<<"PASS "<<samples<<" load-filter samples and boundary cases\n";
}
