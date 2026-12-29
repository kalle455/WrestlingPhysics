#include "WPLegIK.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
int main()
{
    using WPLegIK::SolveSpatial;
    int samples=0; double maxError=0;
    for(int x=-60;x<=60;x+=4) for(int y=-60;y<=60;y+=4) for(int d=20;d<=100;d+=4){
        const auto s=SolveSpatial(x,y,d,39,38);
        const auto m=SolveSpatial(x,-y,d,39,38);
        assert(s.Valid && m.Valid);
        assert(std::abs(s.Roll)<=0.436333 && std::abs(s.Thigh)<=0.785399);
        assert(s.Flex>=0.087266-1e-6 && s.Flex<=1.48353+1e-6);
        const double kx=39*std::sin(s.Thigh), kd=39*std::cos(s.Thigh);
        const double ky=kd*std::sin(s.Roll), kz=kd*std::cos(s.Roll);
        double e=std::max(std::abs(std::hypot(kx,ky,kz)-39),std::abs(std::hypot(s.AnkleX-kx,s.AnkleSide-ky,s.AnkleDown-kz)-38));
        maxError=std::max(e,maxError);
        assert(e<1e-8 && std::abs(s.AnkleSide+m.AnkleSide)<1e-8);
        assert(std::abs(s.AnkleX-m.AnkleX)<1e-8 && std::abs(s.AnkleDown-m.AnkleDown)<1e-8);
        ++samples;
    }
    const auto reachable=SolveSpatial(0,15,73,39,38);
    assert(reachable.Valid && std::hypot(reachable.AnkleX,reachable.AnkleSide-15,reachable.AnkleDown-73)<1e-8);
    assert(!SolveSpatial(0,std::numeric_limits<double>::quiet_NaN(),70,39,38).Valid);
    assert(!SolveSpatial(0,0,70,0,38).Valid);
    const auto limited=SolveSpatial(0,80,40,39,38);
    assert(limited.Valid && limited.AnkleSide<80);
    std::cout<<"PASS "<<samples<<" spatial targets; max segment error "<<maxError<<" cm\n";
}
