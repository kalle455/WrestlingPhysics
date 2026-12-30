#include "WPStride.h"
#include <cassert>
#include <iostream>
#include <limits>

using namespace WPStride;

static Sample Start(int Hz=120)
{
    Sample I;
    I.Dt=1./Hz;
    I.Speed=.55;
    I.Pelvis.Position={0,0,.89};
    for (int J=0;J<2;++J)
    {
        Foot& F=I.Feet[J];
        F.Position={.07,J==0?-.12:.12,.07};
        F.Contact=true;
        F.Load=J==0?170.:760.;
    }
    return I;
}

static void Begin(State& S, Sample& I)
{
    for (int N=0; N<40 && !S.Active; ++N)
    {
        const auto C=Advance(S,I);
        assert(C.Supported && C.Leg[0].Valid && C.Leg[1].Valid);
        assert(C.Drive.Size()<=650.001 && C.Drive.Z==0);
        for (const Vec& V:C.Force) assert(V.Finite() && V.Size()<=1730.001);
    }
    assert(S.Active);
}

static void Complete(State& S, Sample& I)
{
    const int K=S.Next;
    Begin(S,I);
    Foot& F=I.Feet[K];
    F.Contact=false;
    F.Load=0.;
    F.Clearance=.045;
    for (int J=0; S.Time<.39 && J<100; ++J)
    {
        F.Position.X+=(S.End.X-S.Start.X)*I.Dt/.40;
        F.Position.Z=.115;
        const Command C=Advance(S,I);
        assert(C.Swing==K && C.Landed==-1);
    }
    assert(S.Cleared);
    F.Position=S.End;
    F.Contact=true;
    F.Clearance=0.;
    F.Load=760.;
    I.Feet[1-K].Load=170.;
    assert(Advance(S,I).Landed==-1); // One touch cannot confirm a landing.
    for (int J=0; J<12 && S.Active; ++J) Advance(S,I);
    assert(!S.Active && S.Next==1-K && S.Aborts==0);
}

int main()
{
    for (int Hz : {30,60,120})
    {
        Sample I=Start(Hz);
        State S;
        for (int J=0; J<12; ++J)
        {
            Complete(S,I);
            I.Pelvis.Position.X=I.Feet[1-S.Next].Position.X-.19;
            assert(S.Landings==J+1);
        }
        I.Speed=0.;
        Complete(S,I);
        assert(S.Closings==1 && S.Landings==12);
        for (int J=0; J<200; ++J) assert(Advance(S,I).Swing==-1);
    }
    for (int Fault=0;Fault<5;++Fault)
    {
        Sample I=Start();
        State S;
        Begin(S,I);
        auto& F=I.Feet[0];
        for (int J=0; J<145 && S.Active; ++J)
        {
            F.Position.X=std::min(S.End.X,F.Position.X+.008);
            // Sliding, interrupted lift, missing load, hard landing, or loss of stance.
            const bool Air=J<45 && Fault!=0 && (Fault!=1 || J%2==0);
            F.Contact=!Air;
            F.Clearance=Air?.04:0.;
            F.Load=(Air || Fault==2)?0.:300.;
            F.Velocity.Z=Fault==3?-1.:0.;
            if (Fault==4) I.Feet[1].Load=0.;
            assert(Advance(S,I).Landed==-1);
        }
        assert(S.Aborts==1 && S.Landings==0 && S.Next==0);
    }
    {
        Sample I=Start();
        State S;
        I.Feet[1].Load=30.;
        for (int J=0; J<240; ++J) assert(Advance(S,I).Swing==-1);
        for (auto& F:I.Feet) F.Contact=false;
        const auto C=Advance(S,I);
        assert(!C.Supported && C.Drive.Size()==0 && C.Force[0].Size()==0 && C.Force[1].Size()==0);
    }
    for (int Fault=0;Fault<6;++Fault)
    {
        Sample I=Start();
        State S;
        Begin(S,I);
        const double Bad=std::numeric_limits<double>::quiet_NaN();
        if (Fault==0) I.Pelvis.Position.Z=.42;
        if (Fault==1) I.Feet[1].Velocity.Y=Bad;
        if (Fault==2) I.Speed=Bad;
        if (Fault==3) I.Dt=.08;
        if (Fault==4) I.Feet[0].Load=-100.;
        if (Fault==5) I.Dt=0.;
        const auto C=Advance(S,I);
        assert(!C.Supported && !S.Active && C.Drive.Size()==0);
    }
    std::cout<<"Stride controller tests passed\n";
}
