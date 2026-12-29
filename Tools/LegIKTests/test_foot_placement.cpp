#include "WPFootPlacement.h"
#include <cassert>
#include <iostream>
#include <limits>
int main()
{
    using namespace WPFootPlacement;
    int samples=0;
    for(int x=-50;x<=50;++x) for(int y=-50;y<=50;++y) for(bool moving:{false,true})
    {
        Point pelvis{0.0,y/100.0},stance{0,0},capture{x/100.0,0};
        const auto l=AdaptiveTarget(pelvis,stance,capture,true,moving);
        const auto r=AdaptiveTarget({pelvis.X,-pelvis.Y},stance,capture,false,moving);
        assert(l.Valid==r.Valid);
        if(l.Valid) {
            assert(std::abs(l.Position.X-r.Position.X)<1e-10);
            assert(std::abs(l.Position.Y+r.Position.Y)<1e-10);
            assert(std::hypot(l.Position.X-pelvis.X,l.Position.Y-pelvis.Y)<=0.3000000001);
            assert(l.Position.Y<=-0.10 && r.Position.Y>=0.10);
        }
        const auto ml=MicrostepTarget(pelvis,stance,true);
        const auto mr=MicrostepTarget({pelvis.X,-pelvis.Y},stance,false);
        assert(ml.Valid==mr.Valid);
        if(ml.Valid){
            assert(std::abs(ml.Position.X-mr.Position.X)<1e-10);
            assert(std::abs(ml.Position.Y+mr.Position.Y)<1e-10);
            assert(std::hypot(ml.Position.X-pelvis.X,ml.Position.Y-pelvis.Y)<=0.1400000001);
            assert(ml.Position.Y<=-0.10);
        }
        const auto d=RetargetDelta(pelvis,l.Position,0.4);
        assert(std::hypot(d.X,d.Y)<=0.0030000001);
        assert(RetargetDelta(pelvis,l.Position,0.65).X==0.0);
        ++samples;
    }
    assert(AirborneTravelObserved(2,0.05));
    assert(!AirborneTravelObserved(1,0.05));
    assert(!AirborneTravelObserved(2,0.049));
    assert(!AirborneTravelObserved(2,std::numeric_limits<double>::quiet_NaN()));
    LandingGate gate;
    for(int i=0;i<3;++i)assert(!gate.Tick(true,0.1,0.2));
    assert(gate.Tick(true,0.1,0.2));
    assert(!gate.Tick(false,0.1,0.2));
    for(int i=0;i<3;++i)assert(!gate.Tick(true,0.1,0.2));
    assert(!gate.Tick(true,0.13,0.0));
    assert(!gate.Tick(true,0.0,-0.35));
    assert(!gate.Tick(true,std::numeric_limits<double>::quiet_NaN(),0.0));
    std::cout<<"PASS "<<samples<<" mirrored placement samples and landing boundary checks\n";
}
