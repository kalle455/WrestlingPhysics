#pragma once
// Experimental flat-ground assisted gait. Frame: forward, right, up; SI units.
// No engine types. Both the probe and the Unreal pawn call Advance once per sample.
#include "WPLegIK.h"

namespace WPStride
{
// PD gains in N m per radian, N m s per radian, N m.
struct Gains { double Spring, Damping, Limit; };
inline constexpr Gains Spine{160,4,90}, Leg{260,9,145}, Ankle{80,1.3,55},
    Small{22,.75,18}, Upright{450,11,175}, Cervical{150,1.45,55};
struct Vec
{
    double X=0, Y=0, Z=0;
    Vec operator+(Vec B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Vec operator-(Vec B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    Vec operator*(double S) const { return {X*S,Y*S,Z*S}; }
    double Size() const { return std::sqrt(X*X+Y*Y+Z*Z); }
    Vec Limit(double Max) const { const double L=Size(); return L>Max ? *this*(Max/L) : *this; }
    bool Finite() const { return std::isfinite(X) && std::isfinite(Y) && std::isfinite(Z); }
};
struct Body { Vec Position, Velocity; };
struct Foot : Body
{
    double Clearance=0, Load=0;
    bool Contact=false;
    bool Loaded() const { return Contact && Load>=25.0; }
};
struct Sample
{
    Body Pelvis;
    Foot Feet[2];
    double Speed=0, Dt=0;
};
struct State
{
    int Next=0, Landings=0, Aborts=0, Closings=0;
    bool Active=false, Cleared=false, Closing=false, ShouldClose=false;
    double Time=0, Ready=0, Air=0, Touch=0, Lost=0, Peak=0;
    double Weight=0, AirStartX=0;
    int AirSamples=0, TouchSamples=0;
    Vec Start, End;
};
struct Command
{
    Vec Drive, Force[2], Goal[2];
    double ArmSwing=0;
    WPLegIK::SpatialSolution Leg[2];
    int Swing=-1, Landed=-1;
    bool Supported=false;
};
inline double Smooth(double T)
{
    T=std::clamp(T,0.,1.);
    return T*T*(3-2*T);
}
inline Command Advance(State& S, const Sample& I)
{
    Command C;
    const auto& P=I.Pelvis;
    if (!(I.Dt>0 && I.Dt<=0.05) || !P.Position.Finite() || !P.Velocity.Finite() ||
        !std::isfinite(I.Speed) || P.Position.Z<0.48)
    {
        S={};
        return C;
    }
    for (const auto& F:I.Feet)
        if (F.Load<0 || !F.Position.Finite() || !F.Velocity.Finite() || !std::isfinite(F.Clearance) || !std::isfinite(F.Load))
        {
            S={};
            return C;
        }
    const double Dt=I.Dt;
    const double Speed=std::clamp(I.Speed,0.,.55);
    const bool Walking=Speed>.05;
    const int K=S.Next, B=1-K;
    const auto& F=I.Feet[K];
    const auto& Base=I.Feet[B];
    C.Supported=F.Loaded() || Base.Loaded();
    constexpr double Duration=.46, Transfer=.12;
    if (!S.Active)
    {
        // Settle a staggered stance once after release, never initiate a stride at idle.
        const bool Close=!Walking && S.ShouldClose && Base.Position.X-F.Position.X>.17;
        S.Ready=(Walking || Close) && Base.Loaded() && F.Loaded() ? std::min(.2,S.Ready+Dt) : 0.;
        const double Total=Base.Load+F.Load;
        const double Fraction=Total>0 ? Base.Load/Total : 0.;
        S.Weight=S.Ready>0 ? S.Weight+(Fraction-S.Weight)*std::min(Dt/.04,1.) : 0.;
        if (S.Ready>=Transfer && S.Weight>=.55)
        {
            S.Closing=Close;
            S.ShouldClose=false;
            S.Start=F.Position;
            S.End={Base.Position.X+(Close?0.:std::clamp(Speed*(Duration+Transfer),.12,.32)),
                   P.Position.Y+(K==0?-.12:.12),.07};
            S.Time=S.Air=S.Touch=S.Lost=S.Peak=S.Ready=S.Weight=0.;
            S.AirSamples=S.TouchSamples=0;
            S.Active=true;
            S.Cleared=false;
        }
    }
    if (S.Active)
    {
        S.Time+=Dt;
        S.Lost=Base.Loaded()?0.:S.Lost+Dt;
        const bool Air=!F.Contact && F.Clearance>=.02 && Base.Loaded();
        if (Air && S.Air==0.) S.AirStartX=F.Position.X;
        S.Air=Air ? S.Air+Dt : 0.;
        S.AirSamples=Air?S.AirSamples+1:0;
        if (Air) S.Peak=std::max(S.Peak,F.Clearance);
        // Require continuous forward travel in the air. Sliding on a floor cannot qualify.
        if (S.AirSamples>=2 && S.Air>=.025 && F.Position.X-S.AirStartX>=.05) S.Cleared=true;
        const bool Touch=S.Cleared && F.Loaded() && F.Position.X-S.Start.X>=.05 &&
            (S.Closing ? std::abs(F.Position.X-Base.Position.X)<=.09 : F.Position.X-Base.Position.X>=.05) &&
            (F.Position-S.End).Size()<=.115 &&
            std::abs(F.Velocity.Z)<.45 && S.Time>=Duration*.65;
        S.Touch=Touch?S.Touch+Dt:0.;
        S.TouchSamples=Touch?S.TouchSamples+1:0;
        if (S.Lost>.08 || S.Time>Duration+.4)
        {
            S.Active=false;
            ++S.Aborts;
        }
        else if (S.TouchSamples>=2 && S.Touch>=1./30.)
        {
            S.Active=false;
            C.Landed=K;
            if (S.Closing) ++S.Closings;
            else { ++S.Landings; S.ShouldClose=true; }
            S.Next=B;
        }
    }
    if (!C.Supported) return C;
    C.ArmSwing=std::clamp((I.Feet[1].Position.X-I.Feet[0].Position.X)*.72,-.3,.3);
    C.Swing=S.Active?K:-1;
    const double T=std::clamp(S.Time/Duration,0.,1.);
    const double Shift=S.Active?1.-Smooth((T-.72)/.25):Smooth(S.Ready/Transfer);
    double Share=.5+.5*Shift;
    if (!Base.Loaded()) Share=0.;
    else if (!F.Loaded()) Share=1.;
    // Pelvis/foot pairs sum to zero linear force. Their separated application
    // points can create moments. Drive and torso torques are external assists.
    const double Extension=std::clamp(600.+8500.*(.907-P.Position.Z)-650.*P.Velocity.Z,0.,1300.);
    for (int J=0;J<2;++J)
    {
        const auto& FootBody=I.Feet[J];
        const Vec Hip=P.Position+Vec{0,J==0?-.12:.12,-.02};
        Vec Goal=FootBody.Position;
        Goal.Z=.07;
        C.Force[J].Z=-Extension*(J==B?Share:1.-Share);
        if (J==C.Swing)
        {
            Goal=S.Start+(S.End-S.Start)*Smooth(T);
            Goal.Z=.065+.135*std::pow(std::sin(3.141592653589793*T),2);
            const Vec V=(S.End-S.Start)*(6*T*(1-T)/Duration);
            C.Force[J]=C.Force[J]+((Goal-FootBody.Position)*2700.+(V-FootBody.Velocity)*85.).Limit(430.);
        }
        C.Goal[J]=Goal;
        const Vec Delta=Goal+Vec{-.07,0,.06}-Hip;
        C.Leg[J]=WPLegIK::SolveSpatial(Delta.X,Delta.Y,-Delta.Z,.39,.38);
    }
    const Vec Mid=(Base.Position+F.Position)*.5;
    // Brake as the pelvis outruns its support. Do not anchor to spawn coordinates.
    const double Desired=S.Active?Speed:std::min(Speed,std::max(0.,(.09+Base.Position.X-P.Position.X)*4.));
    const double X=Walking ? (Desired-P.Velocity.X)*750.+(Base.Position.X-.07-P.Position.X)*350. :
                             (Mid.X-.052-P.Position.X)*2300.-P.Velocity.X*700.;
    C.Drive=Vec{X,(Mid.Y+.25*Shift*(Base.Position.Y-Mid.Y)-P.Position.Y)*2200.-P.Velocity.Y*600.,0}.Limit(650.);
    return C;
}
}
