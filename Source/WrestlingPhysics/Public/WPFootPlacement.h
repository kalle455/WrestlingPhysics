#pragma once
#include <algorithm>
#include <cmath>

namespace WPFootPlacement
{
// Horizontal positions in metres, fixed heading. Y is lateral.
struct Point { double X=0.0, Y=0.0; };
inline bool Finite(Point P) { return std::isfinite(P.X) && std::isfinite(P.Y); }
inline Point Limit(Point P, double Max)
{
    if (!Finite(P) || !std::isfinite(Max) || Max<0.0) return {};
    const double L=std::hypot(P.X,P.Y);
    if (!std::isfinite(L)) return {};
    if (L>Max && L>0.0) { P.X*=Max/L; P.Y*=Max/L; }
    return P;
}
struct Target { Point Position{}; bool Valid=false; };
// Nominal 20 cm lateral separation, maximum 30 cm pelvis-relative reach.
// If both bounds cannot be satisfied, the caller must retain a previously valid goal or abort.
inline Target AdaptiveTarget(Point Pelvis, Point Stance, Point Capture, bool Left, bool Moving)
{
    if (!Finite(Pelvis)||!Finite(Stance)||!Finite(Capture)) return {};
    const double X=Moving?std::clamp(Capture.X-Pelvis.X+0.07,0.06,0.18):
                          std::clamp(Capture.X-Pelvis.X,-0.12,0.12);
    const double Side=Left?-1.0:1.0;
    const Point Delta=Limit({X,Stance.Y+Side*0.20-Pelvis.Y},0.30);
    const Point P{Pelvis.X+Delta.X,Pelvis.Y+Delta.Y};
    return {P,Finite(P) && Side*(P.Y-Stance.Y)>=0.10};
}
// Smaller follow-up target relative to the measured free foot, not pelvis displacement.
inline Target MicrostepTarget(Point Swing,Point Stance,bool Left)
{
    if (!Finite(Swing)||!Finite(Stance)) return {};
    const double Side=Left?-1.0:1.0;
    const Point Delta=Limit({0.09,Stance.Y+Side*0.20-Swing.Y},0.14);
    const Point P{Swing.X+Delta.X,Swing.Y+Delta.Y};
    return {P,Finite(P) && Side*(P.Y-Stance.Y)>=0.10};
}
// Diagnostic distinction, not a proof of a complete gait cycle.
inline bool AirborneTravelObserved(int NoContactSamples,double HorizontalTravelM)
{
    return NoContactSamples>=2 && std::isfinite(HorizontalTravelM) && HorizontalTravelM>=0.05;
}
inline Point RetargetDelta(Point Current,Point Revised,double Phase)
{
    if (!Finite(Current)||!Finite(Revised)||!std::isfinite(Phase)||Phase<0.0||Phase>=0.65) return {};
    return Limit({Revised.X-Current.X,Revised.Y-Current.Y},0.003);
}
struct LandingGate
{
    int ReadyTicks=0;
    void Reset(){ ReadyTicks=0; }
    bool Tick(bool Contact,double HorizontalErrorM,double VerticalSpeedMps)
    {
        const bool Ready=Contact && std::isfinite(HorizontalErrorM) &&
             std::isfinite(VerticalSpeedMps) && HorizontalErrorM>=0.0 &&
             HorizontalErrorM<0.13 && std::abs(VerticalSpeedMps)<0.35;
        ReadyTicks=Ready?std::min(ReadyTicks+1,4):0;
        return ReadyTicks>=4;
    }
};
}
