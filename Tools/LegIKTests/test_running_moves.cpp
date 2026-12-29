#include "WPRunningMove.h"
#include <cassert>
#include <iostream>
#include <limits>
int main()
{
    using namespace WPRunningMove;
    int count=0;
    for(Move m:{Move::BigBoot,Move::Clothesline,Move::ShoulderBlock})
    for(Support p:{Support::Left,Support::Right})
    {
        Input i{2.5,true,true,false,false,true};
        Controller c;
        auto bad=i;bad.ForwardSpeedMps=1.99;
        assert(!c.Begin(m,p,bad));
        bad=i;bad.FreshContactMeasurement=false;assert(!c.Begin(m,p,bad));
        bad=i;bad.ForwardSpeedMps=std::numeric_limits<double>::quiet_NaN();assert(!c.Begin(m,p,bad));
        bad=i;if(p==Support::Left) bad.LeftSupported=false;else bad.RightSupported=false;
        assert(!c.Begin(m,p,bad));
        assert(c.Begin(m,p,i));
        assert(!c.Begin(m,p,i));
        int hit=0;const auto timing=GetTiming(m);
        const int total=timing.ChamberTicks+timing.ActiveTicks+timing.RecoverTicks;
        for(int tick=0;tick<total;++tick){
            const auto o=c.Tick(i);
            assert(o.PoseWeight>=0&&o.PoseWeight<=1);
            if(o.CollisionWindow){assert(o.State==Phase::Active);++hit;}
            ++count;
        }
        assert(c.Get().State==Phase::Idle);
        assert(hit==timing.ActiveTicks);
        // Every possible interruption must close the collision window immediately.
        for(int t=0;t<total;++t){
            c.Reset();assert(c.Begin(m,p,i));
            for(int j=0;j<t;++j)c.Tick(i);
            auto lost=i;
            switch(t%4){
                case 0: lost.FreshContactMeasurement=false;break;
                case 1: lost.Fallen=true;break;
                case 2: lost.Limp=true;break;
                default: if(p==Support::Left)lost.LeftSupported=false;else lost.RightSupported=false;break;
            }
            const auto out=c.Tick(lost);
            assert(out.State==Phase::Aborted && !out.CollisionWindow && out.PoseWeight==0);
            assert(!c.Begin(m,p,i));
            ++count;
        }
    }
    std::cout<<"PASS "<<count<<" running move phase/abort samples\n";
}
