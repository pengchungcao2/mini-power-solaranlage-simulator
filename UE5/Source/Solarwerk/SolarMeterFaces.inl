// The same physical cover is visible in the insert and on the service post.
// Dimensions in cm. Device selection, connectivity and wiring stay in Build.
// The markings are abbreviated, without a fabricated reading or serial number.
static bool NamedMeter(const solar::Build& B)
{
    return B.meterId!=solar::meterchoice::Id::Legacy && B.meterId!=solar::meterchoice::Id::LegacyLan;
}
static bool ExternalReader(solar::meterchoice::Id Model)
{
    using M=solar::meterchoice::Id;
    return Model==M::TrackerIR || Model==M::Tracker || Model==M::TrackerP1 || Model==M::Tibber ||
        Model==M::ZenD0 || Model==M::ZenP1 || Model==M::Wizard || Model==M::EcoP1;
}
void MeterFace(FVector Foot,FQuat Rotation,solar::meterchoice::Id Model,bool Live,double Scale=1.)
{
    using namespace solarpaint;
    using M=solar::meterchoice::Id;
    constexpr int Chalk=0xedeeeb,Coal=0x292c30,Teal=0x158f9c,Leaf=0x62ae78;
    const int Lamp=Live?0x60dbb4:0x36434c;
    auto At=[&](double X,double Y,double Z){return Foot+Rotation.RotateVector({Y*Scale,X*Scale,Z*Scale});};
    auto Mold=[&](double X,double Y,double Z,double W,double H,double D,int Tone){
        Part(At(X,Y,Z+D*.5),{H*Scale,W*Scale,D*Scale},Tone,Rotation);
    };
    auto Lens=[&](double X,double Y,double Z,double Diam,double D,int Tone){
        Part(At(X,Y,Z+D*.5),{Diam*Scale,Diam*Scale,D*Scale},Tone,Rotation,1);
    };
    auto Print=[&](const char* Word,double X,double Y,double Z,double Size,int Tone){
        auto Plane=[&](double U,double V,double T){return At(X+V/Scale,Y+T/Scale,Z-U/Scale);};
        DeviceLettering(Plane,Word,0.,0.,0.,Size*Scale,0.,Tone);
    };
    auto Rounded=[&](double W,double H,double D,double R,int Tone){
        Mold(0.,0.,0.,W-2.*R,H,D,Tone);
        Mold(0.,0.,0.,W,H-2.*R,D-.02,Tone);
        for(double K:{-1.,1.})for(double S:{-1.,1.})
            Lens(K*(W*.5-R),S*(H*.5-R),0.,2.*R,D-.04,Tone);
    };
    const bool EverIR=Model==M::TrackerIR || Model==M::Tracker;
    const bool EverP1=Model==M::TrackerP1;
    const bool Tibber=Model==M::Tibber;
    const bool ZenIR=Model==M::ZenD0,ZenPort=Model==M::ZenP1;
    if(ExternalReader(Model)){
        // External readers have no terminal rows or LCD. The narrow, tall
        // readers use different shells from the magnetic, round IR heads.
        if(EverIR){
            Lens(0.,0.,0.,3.5,2.,Coal);
            Lens(0.,0.,2.,3.34,.14,0x3e4547);
            Lens(0.,0.,2.14,3.09,.06,Coal);
            Print("ECO",0.,.23,2.24,.47,Chalk);
            Lens(0.,-.67,2.2,.22,.04,Lamp);
        }else if(Tibber || ZenIR || ZenPort){
            const double W=Tibber?3.6:3.7,H=Tibber?10.:9.847,D=Tibber?2.9:2.6;
            Rounded(W,H,D,1.31,Tibber?Dark:Chalk);
            Lens(0.,2.69,D-.04,2.65,.11,Tibber?Iron:Alloy);
            Lens(0.,2.69,D+.07,2.29,.08,Tibber?Coal:White);
            Lens(0.,2.69,D+.15,.39,.04,Lamp);
            if(Tibber){
                Print("PULSE",0.,-2.95,D+.04,.52,White);
                for(int J=0;J<3;++J)Mold(0.,-.75+.33*J,D,1.25-.3*J,.11,.04,Teal);
            }else{
                Print("ZENDURE",0.,-.8,D+.04,.43,Dark);
                Print(ZenIR?"D0":"P1",0.,-2.12,D+.05,.67,Dark);
                if(ZenIR)Lens(0.,-3.74,D-.03,.68,.09,Iron);
                else Mold(0.,-3.74,D,1.11,.47,.06,Iron);
            }
        }else if(Model==M::Wizard){
            // HomeWizard's status ring surrounds the centre button.
            Lens(0.,0.,0.,5.4,1.91,White);
            Lens(0.,0.,1.91,5.17,.13,Chalk);
            Lens(0.,0.,2.04,3.67,.08,Lamp);
            Lens(0.,0.,2.12,3.27,.09,Chalk);
            Lens(0.,0.,2.21,.96,.08,White);
        }else{
            Rounded(EverP1?5.:4.4,EverP1?5.3:5.7,2.2,.66,EverP1?Coal:Chalk);
            Lens(0.,1.22,2.2,.42,.07,Lamp);
            Print(EverP1?"ECO":"ECOFLOW",0.,0.,2.25,.48,EverP1?White:Dark);
            Print("P1",0.,-1.11,2.25,.51,EverP1?White:Dark);
        }
        return;
    }
    if(Model==M::Shelly50){
        // Shelly EM is a compact module rather than a Pro DIN housing.
        Rounded(3.9,3.6,1.7,.45,0x429074);
        Mold(0.,-1.11,1.68,3.45,.76,.14,0x246e59);
        for(int J=-2;J<=2;++J)Lens(J*.66,-1.11,1.82,.38,.07,Alloy);
        Print("SHELLY",0.,.86,1.74,.44,White);
        Lens(0.,-.12,1.7,.31,.05,Lamp);
        return;
    }
    const bool Yds=Model==M::Yds;
    const bool Wide=Yds || Model==M::Dtsu71 || Model==M::Dhsu || Model==M::HitKit;
    const bool Anker=Model==M::Solix,EF=Model==M::Eco,DoubleCT=Model==M::EcoDual;
    const bool Shelly=Model==M::Shelly;
    const bool Pro=Model==M::ShellyPro || Model==M::Shelly400 || Model==M::Shelly63 || Model==M::EcoShelly;
    const bool Hoy=Model==M::HoyCT,Zen3=Model==M::ZenCT;
    // Zendure ZDSMCT (Smart Meter 3CT), H x W x D = 91 x 36.5 x 64 mm.
    // This selection is the two-module model, not the narrow 3CT-S.
    const double W=Wide?7.2:Zen3?3.65:EF || Anker?3.6:DoubleCT?2.:Shelly?2.2:1.9;
    const double H=Wide?10.:Zen3?9.1:Anker?9.5:EF || DoubleCT?9.:Shelly?7.3:Hoy?9.45:9.4;
    const double D=Wide?6.6:Zen3?6.4:Anker?6.65:EF || DoubleCT?6.6:Shelly?5.7:Hoy?6.85:6.9;
    const int BaseTone=Anker || Zen3?Coal:Pro?0x343b40:Chalk;
    for(double S:{-1.,1.})Mold(0.,S*(H+3.5)*.25,0.,W,(H-3.5)*.5,.7,BaseTone);
    Mold(0.,0.,.7,W,H,D-2.81,BaseTone);
    Mold(0.,0.,D-2.11,W-.03,4.52,1.94,BaseTone);
    if(Zen3){
        Mold(0.,0.,D-.17,W-.11,4.37,.13,0x353639);
        for(int J=-3;J<=3;J+=2){
            Lens(.422*J,3.55,D-2.11,.57,.07,Iron);
            Mold(.422*J,3.55,D-2.04,.34,.075,.04,Alloy);
        }
        for(int J=-1;J<=1;++J){
            Mold(1.10*J,-3.65,D-2.11,.8,.74,.19,Iron);
            Mold(1.10*J,-3.65,D-1.92,.59,.48,.02,0x151619);
            Lens(1.01*J,-.30,D-.04,.24,.04,Lamp);
        }
        Print("ZENDURE",-.51,.9,D-.03,.36,Chalk);
        Lens(1.,.8,D-.04,.55,.02,Iron);
        Lens(1.,.8,D-.02,.43,.02,Alloy);
        Print("3CT",0.,-1.28,D-.03,.26,Alloy);
        return;
    }
    if(Wide){
        const int Stripe=Yds?Teal:Model==M::Dtsu71?0x1684bb:Model==M::Dhsu?0x2d61a6:Dark;
        for(double S:{-1.,1.}){
            Mold(0.,3.64*S,D-2.11,7.08,2.62,.12,White);
            for(int J=-3;J<=3;J+=2){
                Lens(.81*J,3.91*S,D-1.99,.63,.047,Iron);
                Mold(.81*J,3.91*S,D-1.943,.42,.08,.04,Alloy);
            }
        }
        Mold(0.,0.,D-.17,7.02,4.41,.11,White);
        Mold(0.,1.83,D-.06,6.91,.54,.06,Stripe);
        Print(Yds?"YDS60":Model==M::Dtsu71?"DTSU":Model==M::Dhsu?"DHSU CT":"HIT",0.,1.83,D+.03,.34,Chalk);
        const double LCD=Model==M::Dtsu71?5.94:4.77;
        Mold(.23,.27,D-.06,LCD,1.86,.066,Graphite);
        Mold(.23,.27,D+.006,LCD-.17,1.71,.031,Live?0xb7c9b2:0x586354);
        Lens(-2.61,-1.37,D-.06,.24,.085,Lamp);
        for(int I=-1;I<=1;++I) {
            Mold(.39+1.47*I,-1.37,D-.06,1.16,.71,.12,Stripe);
            Mold(.39+1.47*I,-1.37,D+.06,.57,.11,.04,White);
        }
        return;
    }
    const int Accent=Pro?0x307ab6:Anker?0x37b8e4:Hoy?0x2879a5:Shelly?Leaf:Dark;
    for(double S:{-1.,1.}){
        const double Y=(H*.5+2.25)*.5*S;
        const int N=W>3.?4:2;
        Mold(0.,Y,D-2.11,W-.19,H*.5-2.41,.16,Pro || Shelly?0x49975b:Iron);
        for(int J=0;J<N;++J){
            const double X=(J-.5*(N-1))*(W-.19)/N;
            Lens(X,Y,D-1.95,.49,.065,Graphite);
            Mold(X,Y,D-1.885,.31,.073,.038,Alloy);
        }
    }
    Mold(0.,0.,D-.17,W-.13,4.33,.16,BaseTone);
    Mold(0.,1.65,D-.01,W-.19,.76,.07,Accent);
    const char* Brand=Anker?"ANKER":Hoy?"H":Shelly || Pro?"3EM":DoubleCT?"ECO":EF?"ECOFLOW":"3CT";
    Print(Brand,0.,1.65,D+.09,W>3.?.41:.37,White);
    if(Pro){
        Print(Model==M::Shelly400?"400":Model==M::Shelly63?"63":Model==M::EcoShelly?"ECO":"PRO",0.,.91,D+.04,.34,White);
        Mold(0.,-1.49,D-.01,1.39,.94,.06,Iron);
        Mold(0.,-1.49,D+.05,1.14,.73,.041,Graphite);
        for(int I=-2;I<=2;++I)Mold(I*.17,-1.71,D+.091,.065,.26,.033,0xbfa977);
    }else{
        Lens(0.,-1.47,D-.01,.83,.08,Iron);
        Lens(0.,-1.47,D+.07,.67,.06,BaseTone);
    }
    const int N=DoubleCT?2:Pro?4:3;
    for(int I=0;I<N;++I){
        Lens(W*.21,.48-I*.41,D-.01,.22,.048,Lamp);
        Mold(-W*.11,.48-I*.41,D-.01,W*.26,.085,.044,Pro || Anker?Alloy:Iron);
    }
}
