#include "WPKneeCalibration.h"
#include <cassert>
#include <iostream>
#include <limits>
int main()
{
    using namespace WPKneeCalibration;
    int samples=0;
    for(int angle=-170;angle<=170;++angle) for(int tilt=-50;tilt<=50;++tilt)
    {
        const double a=angle*Pi/180.0, side=tilt/100.0;
        const double f=-std::sin(a), d=std::cos(a);
        const auto m=Measure(f,side,d),mirror=Measure(f,-side,d);
        assert(m.Valid&&mirror.Valid);
        assert(std::abs(m.FlexDegrees-angle)<1e-10);
        assert(std::abs(m.FlexDegrees-mirror.FlexDegrees)<1e-10);
        assert(std::abs(m.LateralFraction-mirror.LateralFraction)<1e-10);
        assert(m.LateralFraction>=0 && m.LateralFraction<=1);
        assert(ClampTargetDegrees(angle)>=0.0 && ClampTargetDegrees(angle)<=85.0);
        ++samples;
    }
    assert(!Measure(0,0,0).Valid);
    assert(!Measure(0,1,0).Valid);
    assert(!Measure(std::numeric_limits<double>::quiet_NaN(),0,1).Valid);
    assert(ClampTargetDegrees(std::numeric_limits<double>::infinity())==0.0);
    std::cout<<"PASS "<<samples<<" signed knee-angle and mirrored-axis samples\n";
}
