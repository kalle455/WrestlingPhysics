#include "WPStanceControl.h"
#include <cassert>
#include <iostream>
#include <limits>
int main()
{
    using namespace WPStanceControl;
    assert(LandingDampingN(-1,0)==45);
    assert(LandingDampingN(-5,0)==90);
    assert(LandingDampingN(1,2)==0);
    assert(LandingDampingN(-1,-2)==0);
    assert(LandingDampingN(-1,0,-1)==0);
    assert(LandingDampingN(std::numeric_limits<double>::quiet_NaN(),0)==0);
    assert(TransferReady(600,400,1000,0.19,0.6));
    assert(!TransferReady(600,400,1000,0.20,0.6));
    assert(!TransferReady(300,100,1000,0.10,0.6));
    assert(!TransferReady(500,500,1000,0.10,0.6));
    assert(!TransferReady(600,-1,1000,0.10,0.6));
    int count=0;
    for(int f=-300;f<=300;++f) for(int p=-100;p<=100;++p) {
        const double foot=f/100.0,pelvis=p/100.0;
        const double d=LandingDampingN(foot,pelvis);
        assert(d>=0 && d<=90);
        assert(d*(foot-pelvis)<=1e-10); // equal/opposite forces dissipate relative energy
        ++count;
    }
    std::cout<<"PASS "<<count<<" dissipative damping samples plus boundary cases\n";
}
