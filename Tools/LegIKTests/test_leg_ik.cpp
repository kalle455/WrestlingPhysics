#include "WPLegIK.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
int main()
{
    using WPLegIK::Solve;
    const auto neutral=Solve(0,76,39,38);
    assert(neutral.Valid && std::abs(neutral.AnkleX)<1e-8 && std::abs(neutral.AnkleDown-76)<1e-8);
    assert(neutral.Flex>0 && neutral.Thigh>0);
    const auto unreachable=Solve(0,100,39,38);
    assert(unreachable.Valid && unreachable.AnkleDown<77 && unreachable.Flex>0);
    assert(!Solve(0,0,-1,38).Valid);
    assert(!Solve(std::numeric_limits<double>::quiet_NaN(),0,39,38).Valid);
    assert(!Solve(0,0,39,std::numeric_limits<double>::infinity()).Valid);
    int samples=0; double maxError=0;
    for(int x=-100;x<=100;x+=2) for(int d=-20;d<=100;d+=2){
        const auto s=Solve(x,d,39,38);
        assert(s.Valid && std::isfinite(s.AnkleX) && std::isfinite(s.AnkleDown));
        assert(s.Thigh>=-0.785399 && s.Thigh<=0.785399);
        assert(s.Flex>=0.087266-1e-6 && s.Flex<=1.48353+1e-6);
        const double kneeX=39*std::sin(s.Thigh), kneeD=39*std::cos(s.Thigh);
        const double a=std::hypot(kneeX,kneeD),b=std::hypot(s.AnkleX-kneeX,s.AnkleDown-kneeD);
        maxError=std::max(maxError,std::max(std::abs(a-39),std::abs(b-38)));
        assert(maxError<1e-8);
        ++samples;
    }
    std::cout<<"PASS "<<samples<<" target samples; max link-length error "<<maxError<<" cm\n";
}
