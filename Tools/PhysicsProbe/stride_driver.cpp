// Build outside the Unreal module. Line-oriented IPC for stride_probe.gd.
#include "WPStride.h"
#include <iostream>

int main()
{
    using namespace WPStride;
    State States[3];
    int Id;
    auto Read=[](Vec& A) { std::cin>>A.X>>A.Y>>A.Z; };
    auto Write=[](Vec A) { std::cout<<' '<<A.X<<' '<<A.Y<<' '<<A.Z; };
    std::cout.precision(12);
    for (const auto& G : {Spine,Leg,Ankle,Small,Upright,Cervical})
        Write({G.Spring,G.Damping,G.Limit});
    std::cout<<std::endl;
    while (std::cin>>Id)
    {
        if (Id<1 || Id>2) return 1;
        Sample I;
        std::cin>>I.Dt>>I.Speed;
        Read(I.Pelvis.Position);
        Read(I.Pelvis.Velocity);
        for (auto& F:I.Feet)
        {
            Read(F.Position);
            Read(F.Velocity);
            std::cin>>F.Clearance>>F.Load>>F.Contact;
        }
        if (!std::cin) return 2;
        State& S=States[Id];
        const Command C=Advance(S,I);
        std::cout<<C.Supported<<' '<<C.Swing<<' '<<C.Landed<<' '<<S.Landings<<' '<<S.Aborts<<' '<<S.Peak;
        Write(C.Drive);
        for (int J=0;J<2;++J)
        {
            Write(C.Force[J]);
            Write(C.Goal[J]);
            const auto& L=C.Leg[J];
            Write({L.Thigh,L.Flex,L.Roll});
        }
        std::cout<<' '<<C.ArmSwing<<' '<<S.Closings<<' '<<S.Closing<<std::endl;
    }
}
