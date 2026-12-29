#pragma once
#include <algorithm>
#include <cmath>

namespace WPRunningMove
{
// Original game-state protocol for grounded running moves, fixed 120 Hz.
// This planner emits blend weights, not body transforms, damage or hit impulses.
// Physics contact/speed measurements must be supplied by a future Chaos adapter.
enum class Move { BigBoot, Clothesline, ShoulderBlock };
enum class Phase { Idle, Chamber, Active, Recover, Aborted };
enum class Support { Left, Right };
struct Timing { int ChamberTicks, ActiveTicks, RecoverTicks; };
inline Timing GetTiming(Move M)
{
    switch(M) {
        case Move::BigBoot:       return {22,18,36};
        case Move::Clothesline:   return {14,20,30};
        case Move::ShoulderBlock:return {12,16,30};
    }
    return {0,0,0};
}
struct Input
{
    double ForwardSpeedMps=0.0;
    bool LeftSupported=false, RightSupported=false, Fallen=false, Limp=false;
    bool FreshContactMeasurement=false;
};
struct Output
{
    Phase State=Phase::Idle;
    Move Type=Move::BigBoot;
    Support Plant=Support::Left;
    double PoseWeight=0.0;
    bool CollisionWindow=false;
};
class Controller
{
    Output State{};
    int Ticks=0;
    bool Supported(const Input& I) const
    {
        return I.FreshContactMeasurement && (State.Plant==Support::Left?I.LeftSupported:I.RightSupported);
    }
    static bool Valid(const Input& I)
    {
        return std::isfinite(I.ForwardSpeedMps)&&!I.Fallen&&!I.Limp;
    }
public:
    const Output& Get() const { return State; }
    void Reset(){ State=Output{}; Ticks=0; }
    bool Begin(Move M, Support Plant, const Input& I)
    {
        if(State.State!=Phase::Idle || !Valid(I)||I.ForwardSpeedMps<2.0 ||
           !I.FreshContactMeasurement || GetTiming(M).ChamberTicks<=0 ||
           !(Plant==Support::Left?I.LeftSupported:I.RightSupported)) return false;
        State={Phase::Chamber,M,Plant,0.0,false};
        Ticks=0;
        return true;
    }
    // Called exactly once per fixed physics step. Request is edge-triggered externally.
    Output Tick(const Input& I)
    {
        if(State.State==Phase::Idle || State.State==Phase::Aborted) return State;
        if(!Valid(I)||!Supported(I)){
            State.State=Phase::Aborted; State.PoseWeight=0.0;
            State.CollisionWindow=false; return State;
        }
        const Timing T=GetTiming(State.Type);
        ++Ticks;
        switch(State.State) {
            case Phase::Chamber:
                State.PoseWeight=std::clamp(Ticks/double(T.ChamberTicks),0.0,1.0)*0.75;
                if(Ticks>=T.ChamberTicks){State.State=Phase::Active;State.PoseWeight=1.0;State.CollisionWindow=true;Ticks=0;}
                break;
            case Phase::Active:
                State.PoseWeight=1.0; State.CollisionWindow=true;
                if(Ticks>=T.ActiveTicks){State.State=Phase::Recover;State.CollisionWindow=false;Ticks=0;}
                break;
            case Phase::Recover:
                State.PoseWeight=std::clamp(1.0-Ticks/double(T.RecoverTicks),0.0,1.0);
                if(Ticks>=T.RecoverTicks) Reset();
                break;
            default: break;
        }
        return State;
    }
};
}
