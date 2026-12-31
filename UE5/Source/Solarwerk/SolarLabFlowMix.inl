// Same shell for the comparison, catalogue photo, unpacking and final AC stack.
// Origin on the mounting surface. Only the Pro also has direct PV input.
void MixHousing(const solar::LabModel& Model,FVector Base,FQuat Rot,bool Powered)
{
    using namespace solarpaint;
    constexpr int Carbon=0x1e2025,Seal=0x111318,Screen=0x101217,Silver=0x9ea0a6,Steel=0x67696e,Pearl=0xdedfdc;
    const bool MixSmall=std::string_view(Model.key)=="sf3000mixacplus",MixPro=Model.coupling==0;
    const double TW=Model.width,TD=Model.depth,TH=Model.height;
    const double Front=-TD*.5,Rear=TD*.5,Edge=TW*.5;
    const double TopZ=TH,BaseZ=6.6,Joint=TH-10.5,DisplayZ=TH-4.83;
    auto At=[&](double X,double Y,double Z){return Base+Rot.RotateVector({X,Y,Z});};
    #include "SolarEnclosureParts.inl"
    // Twin wheels, axle yokes, rear brackets and inset side grips.
    for(double S:{-1.,1.}){
        const double Y=S*Edge;
        for(double K:{-1.,1.}){
            const double U=K*TD*.301,V=S*TW*.414;
            Block(U,V,BaseZ-.57,5.7,6.1,1.14,Graphite);
            Beam(At(U,V,BaseZ-1.),At(U,V,3.32),1.96,Silver,true);
            Block(U,V,3.35,4.4,2.4,1.47,Steel);
            for(double L:{-1.,1.}){
                Beam(At(U+1.6,V+L*.52,2.35),At(U+1.6,V+L*1.94,2.35),4.7,Rubber,true);
                Beam(At(U+1.6,V+L*1.93,2.35),At(U+1.6,V+L*2.15,2.35),1.48,Silver,true);
            }
        }
        // Butt the steel leg against the silver return at Rear - 0.39 cm.
        Block(Rear-2.58,Y+.19*S,TopZ-3.1,4.38,.5,1.9,Steel);
        Block(Rear-.18,Y+2.2*S,TopZ-3.1,.42,4.4,1.9,Silver);
        Block(-.85,Y,TH*.493,12.,.34,3.8,Seal);
        Block(-.85,Y+.2*S,TH*.493+1.08,11.98,.51,1.48,Steel);
        if(S<0. && MixSmall)continue;
        for(int I=0;I<5;++I)for(int J=0;J<9;++J)
            Block(5.6+I,Y,.589*TH+J*2.9,.4,.29,1.9,Graphite);
        Block(-2.3,Y+.08*S,.735*TH,10.2,.23,.345*TH,Steel);
        Block(-2.3,Y+.22*S,.735*TH,9.7,.16,.338*TH,0x95999f);
    }
    Case(0.,0.,(BaseZ+Joint)*.5,TD,TW,Joint-BaseZ,.91,0x9ea5ae);
    Block(0.,0.,Joint,TD-.92,TW-.95,.36,Graphite);
    Case(0.,0.,Joint+5.31,TD,TW,10.38,.79,0xb7b9be);
    for(int I=-16;I<=16;++I)Block(0.,1.3*I,TopZ+.02,TD-2.45,.19,.09,Steel);
    Beam(At(TD*.308,-TW*.277,TopZ),At(TD*.308,-TW*.277,TopZ+2.11),.94,Seal,true);
    DeviceLettering(At,"ZENDURE",Front-.1,-TW*.313,DisplayZ,1.29,0.,Graphite);
    Cap(Front-.06,0.,DisplayZ,.25,TW*.29,4.29,2.03,Steel);
    Cap(Front-.21,0.,DisplayZ,.16,TW*.28,4.06,1.97,Screen);
    const int Glow=Powered?0x73ebc9:0x323d46;
    for(int I=-2;I<=2;++I)Block(Front-.34,I*.55,DisplayZ,.12,.34,1.02,Glow);
    for(double S:{-1.,1.})Disk(Front-.27,S*TW*.091,DisplayZ,.12,.43,Glow);
    Disk(Front-.01,TW*.328,DisplayZ,.24,2.18,Steel);
    Disk(Front-.26,TW*.328,DisplayZ,.09,1.73,Pearl);
    Block(Front-.04,0.,BaseZ+4.,.1,TW-2.8,.19,Steel);
    DeviceLettering(At,MixSmall?"SOLARFLOW 3000 MIX AC+":MixPro?"SOLARFLOW 4000 MIX PRO":"SOLARFLOW 4000 MIX AC+",
         Front-.11,0.,BaseZ+2.,.92,0.,Pearl);
    // The small unit has its grid connection on the upper row. Both
    // 4000 models put it on the next row beside the covered outlet.
    auto MixSocket=[&](double X,double Z,bool Covered){
        // The 23.8 mm pin enters the round socket through a 27 mm opening.
        // Keep the square flange outside the pin's insertion path.
        for(double S:{-1.,1.}){
            Block(X+S*1.625,Edge+.35,Z,.55,.69,3.6,Graphite);
            Block(X,Edge+.35,Z+S*1.575,2.7,.69,.45,Graphite);
        }
        Beam(At(X,Edge+.02,Z),At(X,Edge+1.5,Z),2.82,Seal,true);
        if(Covered)Block(X,Edge+1.57,Z,3.52,.47,3.53,Carbon);
    };
    const auto Grid=solar::labGridPort(Model);
    MixSocket(Grid.x,Grid.height,false);
    if(!MixSmall)MixSocket(.4,.702*TH,true);
    MixSocket(-2.3,.609*TH,true);
    for(double X:{-4.6,.4}){
        if(X>0. && MixSmall)continue;
        Beam(At(X,Edge+.19,.792*TH),At(X,Edge+1.37,.792*TH),2.06,Carbon,true);
    }
    if(!MixSmall){
        for(double F:{MixPro?.856:.795,MixPro?.61:.668}){
            const double X=-(MixPro?4.2:2.),Z=TH*F;
            Beam(At(X,-Edge-.21,Z),At(X,-Edge-1.55,Z),2.86,Graphite,true);
            Block(X,-Edge-1.68,Z,.91,1.07,3.79,Seal);
        }
    }
}
