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
    auto Rounded=[&](double W,double H,double D,double R,int Tone,double CX=0.,double Rear=0.){
        Mold(CX,0.,Rear,W-2.*R,H,D-Rear,Tone);
        Mold(CX,0.,Rear,W,H-2.*R,D-Rear-.02,Tone);
        for(double K:{-1.,1.})for(double S:{-1.,1.})
            Lens(CX+K*(W*.5-R),S*(H*.5-R),Rear,2.*R,D-Rear-.04,Tone);
    };
    auto USB=[&](double X,double Bottom,double Z){
        Mold(X,Bottom+.024,Z-.18,.96,.06,.36,Iron);
        Mold(X,Bottom+.012,Z-.126,.84,.05,.252,0x101215);
        Mold(X,Bottom,Z-.027,.61,.038,.054,Alloy);
    };
    auto Plug=[&](double X,double End,double Z){
        Mold(X,End-.77,Z-.36,.98,1.54,.72,0xa7b0b1);
        Mold(X,End-1.42,Z-.41,1.02,.21,.82,Alloy);
        Mold(X,End-.88,Z-.47,.44,.98,.14,0x8a969d);
        for(int J=0;J<6;++J)Mold(X+(J-2.5)*.126,End-.36,Z+.36,.066,.60,.028,0xddb462);
    };
    if(ExternalReader(Model)){
        if(Model==M::TrackerIR || Model==M::Tracker){
            const bool First=Model==M::Tracker;
            const double Y=First?.57:0.;
            Rounded(First?3.7:3.5,First?5.5:3.5,1.91,.31,First?0x22589b:Coal);
            Lens(0.,Y,1.91,3.18,.16,First?0x2d65a5:0x3e4547);
            Lens(0.,Y,2.07,2.92,.07,Coal);
            Lens(0.,Y,2.14,1.77,.035,0x3a3b40);
            for(double K:{-1.,1.})Lens(.348*K,Y,2.175,.47,.025,0x080a0c);
            if(First)Print("ECO",0.,-1.86,1.95,.49,Chalk);
            USB(0.,First?-2.75:-1.75,1.);
        }else if(Model==M::TrackerP1){
            Rounded(5.,5.,2.15,.39,Coal);
            Mold(0.,2.61,.14,2.28,.32,1.87,Iron);
            Mold(0.,2.76,.49,1.41,.054,1.10,0x090b0e);
            for(int J=0;J<6;++J)Mold((J-2.5)*.126,2.793,1.23,.066,.035,.23,0xcfac65);
            Print("EVERHOME",0.,.50,2.17,.45,Alloy);
            Print("ECO P1",0.,-.77,2.17,.36,Alloy);
            USB(0.,-2.5,1.06);
        }else if(Model==M::Tibber){
            // Stow the separate optical head and lead inside the 29 mm
            // depth. The circular button on the front is not the sensor.
            Rounded(3.6,10.,2.73,1.75,0x313236,0.,.20);
            Lens(0.,3.2,.06,3.02,.16,0x4c5052);
            Lens(0.,3.2,.032,2.77,.04,Coal);
            for(double K:{-1.,1.})Lens(K*.396,3.2,0.,.51,.045,0x080a0b);
            auto Tail=[&](double X1,double Y1,double X2,double Y2,double End=.123){
                Beam(At(X1,Y1,.123),At(X2,Y2,End),.132*Scale,Graphite,true);
            };
            Tail(0.,1.77,-.32,1.12);
            Tail(-.32,1.12,-.39,.69);
            Tail(-.39,.69,-.27,.33);
            Tail(-.27,.33,.13,.04);
            Tail(.13,.04,.30,-.41,.24);
            Lens(0.,3.2,2.73,2.95,.09,0x16181b);
            Lens(0.,3.2,2.82,2.71,.08,0x393a3e);
            Print("TIBBER",0.,3.2,2.91,.41,Dark);
            Lens(0.,1.79,2.82,.12,.04,Lamp);
        }else if(Model==M::ZenD0 || Model==M::ZenP1){
            // 37 x 98.47 x 26 mm bodies. Fold the lead along the case,
            // within the 72 x 100 mm named-meter insert plus its margin.
            const bool Optical=Model==M::ZenD0;
            const double X=Optical?-1.31:-.86,Tip=Optical?2.16:1.88;
            Rounded(3.7,9.847,2.48,.94,Chalk,X);
            Rounded(3.53,9.69,2.6,.88,0x232429,X,2.41);
            Print("ZENDURE",X,-3.23,2.62,.45,Chalk);
            Lens(X,-2.16,2.6,.18,.04,Lamp);
            USB(X-.76,-4.9235,1.55);
            auto Wire=[&](double A,double B,double C,double E){
                Beam(At(A,B,.93),At(C,E,.93),.245*Scale,Chalk,true);
            };
            Wire(X,-4.69,X,-4.93);
            Wire(X,-4.93,X+.24,-5.07);
            Wire(X+.24,-5.07,Tip-.74,-5.07);
            Wire(Tip-.74,-5.07,Tip-.29,-4.89);
            Wire(Tip-.29,-4.89,Tip-.06,-4.54);
            Wire(Tip-.06,-4.54,Tip,-4.22);
            Wire(Tip,-4.22,Tip,Optical?1.87:2.41);
            if(Optical){
                Lens(Tip,3.,.28,2.64,.91,Chalk);
                Lens(Tip,3.,1.19,2.26,.09,Alloy);
                Lens(Tip,3.,1.28,1.86,.04,White);
                for(double K:{-1.,1.})Lens(Tip+.36*K,3.,1.32,.42,.04,Iron);
            }else Plug(Tip,3.93,.93);
        }else{
            // HWE-P1 and EcoFlow P1-MT. Length includes the six-contact plug.
            const bool EcoP=Model==M::EcoP1;
            const double R=EcoP?2.17:2.30,Top=EcoP?4.6:4.4,Z=EcoP?2.:1.5;
            const double Cy=R-Top;
            const int Tone=EcoP?Coal:White;
            Lens(0.,Cy,0.,2.*R,Z-.25,Tone);
            Lens(0.,Cy,Z-.25,2.*R-.24,.11,Tone);
            Lens(0.,Cy,Z-.14,EcoP?2.94:2.65,.06,EcoP?0x101113:Lamp);
            Lens(0.,Cy,Z-.08,EcoP?2.76:2.40,.08,Tone);
            if(EcoP){
                Mold(0.,Cy+2.32,.34,1.74,1.07,1.34,Coal);
                Print("ECOFLOW",0.,Cy+2.4,1.7,.28,White);
                Lens(0.,Cy,Z,.52,.025,Iron);
                Lens(0.,Cy,Z+.025,.44,.025,Coal);
                Mold(0.,Cy+.89,Z,.12,.38,.04,Lamp);
                Beam(At(2.11,Cy,1.),At(2.17,Cy,1.),.36*Scale,Iron,true);
            }
            Beam(At(0.,Cy+R-.23,Z*.5),At(0.,Top-1.4,Z*.5),.44*Scale,Tone,true);
            Plug(0.,Top,Z*.5);
            USB(0.,-Top,Z*.5);
        }
        return;
    }
    if(Model==M::HitKit){
        // HIT-(5–20)L-G3 manual p.43. Meter-1T-G3, two-CT-port edition.
        // Meter-G3 Fig. 2-1: the 90 mm body has an 18.2 mm terminal.
        constexpr double Mid=-.91;
        for(double K:{-1.,1.})Mold(0.,Mid+K*3.1375,0.,1.8,2.725,.5,Chalk);
        Mold(0.,Mid,.5,1.8,9.,4.5,Chalk);
        Mold(0.,Mid,5.,1.8,4.5,1.94,Chalk);
        Mold(0.,Mid,6.94,1.57,4.13,.038,White);
        Mold(-.11,4.48,1.,1.07,1.78,2.,0x377b55);
        for(int J=0;J<4;++J){
            const double Z=1.25+.5*J;
            Beam(At(-.11,5.35,Z),At(-.11,5.41,Z),.33*Scale,Alloy,true);
        }
        Mold(-.11,3.59,3.15,1.07,.04,1.03,Graphite);
        for(double Z:{1.86,3.08})Mold(0.,-5.39,Z,1.08,.04,.99,Graphite);
        Print("HOYMILES",0.,Mid+1.59,6.984,.174,0x25457e);
        for(int J=0;J<3;++J){
            Mold(.39,Mid+.64-.78*J,6.978,.25,.25,.022,Lamp);
            Print(J==0?"RUN":J==1?"COM":"E",-.2,Mid+.64-.78*J,6.984,.195,0x25457e);
        }
        Print("METER",0.,Mid-1.58,6.984,.21,0x25457e);
        return;
    }
    const bool Yds=Model==M::Yds,LY=Model==M::Dtsu71,DHS=Model==M::Dhsu;
    const bool Wide=Yds || LY || DHS;
    const bool Anker=Model==M::Solix,EF=Model==M::Eco,DoubleCT=Model==M::EcoDual;
    const bool Shelly=Model==M::Shelly;
    // SunEnergyXT version notes name the Pro EM-50 (SPEM-002CEBEU50).
    const bool EM=Model==M::Shelly50;
    const bool Pro=EM || Model==M::ShellyPro || Model==M::Shelly400 || Model==M::Shelly63 || Model==M::EcoShelly;
    const bool Hoy=Model==M::HoyCT,Zen3=Model==M::ZenCT;
    const double W=Wide?7.2:Zen3?3.65:EF?3.6:Anker?3.5:DoubleCT?2.:Shelly?2.2:1.9;
    const double H=Yds?10.1:DHS?9.93:LY?10.:Zen3?9.1:Anker?9.5:EF || DoubleCT?9.:Shelly?7.3:Hoy?9.45:9.4;
    const double D=Wide?6.6:Zen3?6.4:Anker?7.:EF || DoubleCT?6.6:Shelly?5.7:Hoy?6.85:6.9;
    const int BaseTone=Anker || EF || DoubleCT?Coal:Chalk;
    const double Step=D-2.11;
    auto Screw=[&](double X,double Y,double Z,double Size){
        Lens(X,Y,Z,Size,.04,Graphite);
        Lens(X,Y,Z+.04,Size*.77,.022,Alloy);
        Mold(X,Y,Z+.062,.62*Size,.072,.016,Iron);
    };
    auto Port=[&](double X,double Y,double Z,double Width,double Height){
        Mold(X,Y,Z,Width,Height,.11,Iron);
        Mold(X,Y,Z+.11,Width-.12,Height-.13,.018,0x0e1114);
    };
    auto Antenna=[&](double X){
        Mold(X,2.77,Step,.61,.58,.72,0xb59554);
        Beam(At(X,2.93,Step+.52),At(X,H*.5-.07,Step+.52),.72*Scale,0x17181a,true);
    };
    for(double S:{-1.,1.})Mold(0.,S*(H+3.5)*.25,0.,W,(H-3.5)*.5,.7,BaseTone);
    Mold(0.,0.,.7,W,H,Step-.7,BaseTone);
    Mold(0.,0.,Step,W-.03,4.52,1.94,BaseTone);
    Mold(0.,0.,D-.17,W-.11,4.37,.13,BaseTone);
    if(Zen3){
        // ZDSMCT 36.5 x 91 x 64. 3 x 120 A plus 3 x 50 A inputs.
        // Six receptacles do not imply six included current clamps.
        Mold(0.,0.,D-.04,W-.18,4.24,.032,0x242528);
        for(int J=-3;J<=3;J+=2)Screw(.422*J,3.8,Step,.57);
        for(double K:{-1.,1.})for(double Y:{-3.88,3.12})Screw(1.48*K,Y,Step,.37);
        for(int J=-1;J<=1;++J){
            Lens(.94*J,-.26,D-.008,.21,.012,Lamp);
            for(int Row=0;Row<2;++Row){
                const double X=J*(Row?.69:.79),Z=1.94+Row*1.14;
                Mold(X,-4.535,Z,.62,.045,.58,Iron);
                Mold(X,-4.554,Z+.07,.49,.024,.44,0x101214);
            }
            Mold(.79*J,-3.9,Step,.48,.28,.05,Iron);
        }
        Print("ZENDURE",-.58,.85,D,.33,White);
        Lens(.86,.95,D-.008,.65,.025,Chalk);
        Print("PWR",-.97,-.64,D,.16,Alloy);
        Print("IOT",0.,-.64,D,.16,Alloy);
        Print("LINK",.97,-.64,D,.16,Alloy);
        return;
    }
    if(Wide){
        // Huawei PCN: DTSU71 has ribbed terminal shields. Use the blue
        // DHSU1079-CT face in the same PCN (green also appears in guides).
        const int Stripe=Yds?0x1085b9:LY?0x16418a:0x14a9ce;
        if(LY){
            for(double K:{-1.,1.}){
                Mold(0.,3.59*K,Step,6.99,2.58,.18,White);
                for(int J=-5;J<=5;++J)Mold(.57*J,3.64*K,Step+.18,.42,1.98,.039,0xd5d6d3);
            }
        }else{
            for(int J=-3;J<=3;J+=2)Screw(.72*J,4.07,Step,.52);
            Mold(0.,-3.05,Step,4.41,.63,.1,Yds?0x427b57:Alloy);
            for(int J=0;J<8;++J){
                const double X=(J-3.5)*.526;
                Screw(X,-3.05,Step+.10,.35);
                if(Yds)Mold(X,-4.42,Step,.49,.48,.06,J<2?Gold:J<4?Leaf:J<6?0xb43b47:Alloy);
            }
        }
        Mold(0.,1.84,D-.04,6.90,.32,.034,Stripe);
        if(Yds)Mold(-2.39,1.63,D-.04,2.12,.18,.04,Stripe);
        if(LY)Mold(0.,-1.94,D-.04,6.87,.14,.035,Stripe);
        Print(Yds?"YDS60":LY?"DTSU71":"DHSU CT",-2.44,1.84,D,.195,White);
        const double LCD=LY?5.26:4.83;
        Mold(.59,.32,D-.04,LCD,1.61,.029,Graphite);
        Mold(.59,.32,D-.011,LCD-.16,1.46,.013,Live?0x9cae98:0x56675a);
        Lens(-1.43,-1.23,D-.04,.24,.05,Lamp);
        for(int J=-1;J<=1;++J){
            const double X=.90+J*1.28;
            if(Yds)Mold(X,-1.23,D-.04,.91,.61,.058,Stripe);
            else Lens(X,-1.23,D-.04,.66,.058,Stripe);
            // DTSU71 has outlined keys and a return symbol. The other
            // two sensors use filled SET, ESC and right-arrow keys.
            if(LY)Lens(X,-1.23,D+.018,.544,.012,Chalk);
            const int Glyph=LY?Stripe:White;
            auto Stroke=[&](double A,double B,double C,double E){
                Beam(At(X+A,-1.23+B,D+.045),At(X+C,-1.23+E,D+.045),.054*Scale,Glyph,true);
            };
            if(J<0)Print("SET",X,-1.23,D+.04,.15,Glyph);
            else if(J==0 && !LY)Print("ESC",X,-1.23,D+.04,.15,Glyph);
            else if(J==0){
                Stroke(.03,-.15,.13,-.06);
                Stroke(.13,-.06,.12,.068);
                Stroke(.12,.068,.016,.143);
                Stroke(.016,.143,-.115,.096);
                Stroke(-.115,.096,-.144,-.005);
                Stroke(-.144,-.005,-.197,.084);
                Stroke(-.144,-.005,-.044,.023);
            }else if(LY){
                Stroke(-.08,.14,-.08,-.14);
                Stroke(-.08,.14,.15,0.);
                Stroke(-.08,-.14,.15,0.);
            }else{
                Stroke(-.17,0.,.16,0.);
                for(double K:{-1.,1.})Stroke(.16,0.,.047,K*.10);
            }
        }
        return;
    }
    if(EF || Anker){
        // EF-EM-P3-120 manual p.3, A17X7311 product sheet p.14.
        Mold(0.,0.,D-.04,W-.22,4.19,.028,0x1c1e20);
        Antenna(EF?.79:-1.08);
        for(double A:{-1.,1.}){
            const double X=EF?-.98+.28*A:.52+.37*A;
            Screw(X,3.82,Step,.43);
            if(EF)Mold(X,4.49,2.22,.42,.03,.45,0x0c0d0e);
        }
        if(EF){
            Mold(.72,4.485,1.86,1.40,.035,1.09,0x0e1011);
            for(int I=0;I<8;++I)Mold(.72+(I-3.5)*.125,4.511,2.53,.057,.014,.29,0xc0a259);
            for(int J=-3;J<=3;J+=2)Screw(.371*J,-3.87,Step,.52);
            auto SideText=[&](double U,double V,double T){return At(-1.07+T/Scale,-V/Scale,D-U/Scale);};
            DeviceLettering(SideText,"ECOFLOW",0.,0.,0.,.34*Scale,0.,Chalk);
            for(int I=0;I<3;++I)Lens(.86,1.14-.65*I,D-.012,.16,.02,Lamp);
            Mold(.86,-.98,D-.012,.26,.49,.041,Iron);
        }else{
            Print("ANKER",0.,1.34,D,.35,Chalk);
            Print("SOLIX",0.,.94,D,.22,Alloy);
            for(int J=-1;J<=1;++J)Lens(-.44+.48*J,-1.,D-.012,.16,.02,Lamp);
            Lens(.87,-1.,D-.012,.55,.033,Iron);
            Print("SMART METER",0.,-1.69,D,.18,Alloy);
            for(int J=-4;J<=4;++J)Mold(.34*J,-3.41,Step,.07,1.66,.08,Iron);
            Mold(-.96,-4.75,2.1,1.13,.035,.97,Graphite);
            for(int J=0;J<4;++J){
                const double X=-.01+.44*J;
                Beam(At(X,-4.738,2.53),At(X,-4.76,2.53),.36*Scale,Graphite,true);
            }
        }
        return;
    }
    if(Pro){
        // C,N and A,B on staggered green blocks. IA,IB and IC,IN
        // below, with the Ethernet port on the end instead of the face.
        for(int Row=0;Row<2;++Row){
            const double Y=2.93+Row*1.14,Z=Step+.88*(1-Row);
            Mold(0.,Y,Step,1.71,.89,Z-Step+.13,EM && !Row?Chalk:0x378557);
            if(EM && Row)Mold(0.,-Y,Step,1.71,.89,.13,0x266da2);
            for(double K:{-1.,1.}){
                if(!EM || Row)Screw(.416*K,Y,Z+.13,.45);
                if(EM && Row)Screw(.416*K,-Y,Z+.13,.45);
                else Port(.421*K,-Y,Z,.78,.69);
            }
            if(!Row)Mold(0.,-Y,Step,1.74,.81,Z-Step,Chalk);
        }
        Mold(0.,-4.684,1.31,1.48,.06,1.18,Iron);
        Mold(0.,-4.72,1.43,1.29,.032,.91,0x171a1d);
        for(int I=0;I<8;++I)Mold((I-3.5)*.123,-4.742,2.01,.058,.02,.28,0xc0a259);
        for(int J=0;J<(EM?5:4);++J){
            const double Y=1.79-.38*J-(!EM && J==3?.37:0.);
            Lens(.52,Y,D-.04,.155,.029,Lamp);
            Print(J==0?"POWER":J==1?"WIFI":J==2?"LAN":EM && J==3?"OUT":"COUNT",-.17,Y,D,.196,Dark);
        }
        Print("SHELLY",0.,-.43,D,.27,Dark);
        // The 3EM sets share this cover. The selected CT bundle is
        // identified by the existing product name on the packing list.
        Lens(0.,-1.27,D-.04,.56,.018,Alloy);
        Lens(0.,-1.27,D-.022,.48,.016,Chalk);
        Print("RESET",0.,-1.84,D,.19,Iron);
        return;
    }
    if(Shelly){
        // Original 3EM: six screw terminals opposite four CT inputs.
        for(int I=0;I<6;++I){
            const double Z=.90+.46*I;
            Beam(At(0.,3.635,Z),At(0.,3.66,Z),.35*Scale,Iron,true);
            Mold(0.,3.657,Z-.037,.22,.022,.074,Alloy);
        }
        for(int J=0;J<4;++J)Mold(0.,-3.645,.78+.67*J,.84,.042,.53,Iron);
        Print("SHELLY",0.,1.67,D,.29,Iron);
        Print("3EM",0.,1.29,D,.27,Teal);
        Mold(0.,-.52,D-.04,.55,.18,.027,Lamp);
        return;
    }
    if(Hoy){
        Mold(0.,1.69,D-.04,1.70,.56,.027,0x284f8c);
        Print("HOYMILES",0.,1.69,D,.215,White);
        for(int J=0;J<3;++J){
            Mold(.27,.44-.44*J,D-.04,.34,.15,.035,Lamp);
            Mold(.64,.44-.44*J,D-.04,.19,.074,.034,Iron);
        }
        Lens(-.26,-1.47,D-.04,.71,.023,Iron);
        Lens(-.26,-1.47,D-.017,.60,.015,Chalk);
        // HMeter-CT-T120-RW Rev. 1.3, section 2.3. The upper circle
        // receives the antenna. Terminal pitches are illustrative.
        Lens(-.26,2.83,Step,.51,.041,Alloy);
        Lens(-.26,2.83,Step+.041,.34,.018,Iron);
        Lens(-.26,2.83,Step+.059,.19,.014,Graphite);
        Mold(0.,H*.5-.008,2.86,1.26,.04,1.04,Iron);
        for(double K:{-1.,1.})Mold(0.,H*.5+.018,3.215+.225*K,.84,.022,.33,Graphite);
        // End-entry CT plug and separate L1/L2/L3/N spring block.
        Mold(0.,-H*.5+.012,3.27,1.06,.053,.96,Iron);
        Mold(0.,-H*.5-.016,3.35,.88,.018,.79,Graphite);
        Mold(0.,-H*.5+.008,.79,1.26,.041,2.31,Iron);
        for(int J=0;J<4;++J){
            const double Z=1.135+.54*J;
            Mold(.16,-H*.5-.017,Z-.18,.66,.021,.36,Graphite);
            Mold(-.37,-H*.5-.017,Z-.16,.23,.021,.32,Chalk);
        }
        return;
    }
    if(DoubleCT){
        // EFDualChannelCT. Each of the two CT group sockets accepts a
        // three-phase lead. The remote antenna is a separate accessory.
        Mold(0.,-.20,D-.04,1.71,3.33,.034,0x151619);
        Print("ECOFLOW",0.,1.86,D,.242,Alloy);
        for(int J=0;J<3;++J){
            Lens(-.46,.86-.62*J,D-.006,.18,.018,Lamp);
            Mold(.16,.86-.62*J,D-.006,.28,.074,.017,Alloy);
        }
        Mold(0.,-1.22,D-.006,.64,.41,.026,Iron);
        Print("RST",0.,-1.22,D+.024,.15,White);
        Lens(-.21,2.87,Step,.41,.08,0xb08a4d);
        for(double K:{-1.,1.}){
            Print(K>0.?"CT1":"CT2",0.,3.84*K,Step+.03,.24,Alloy);
            Mold(0.,4.49*K,2.70,1.37,.04,1.27,Graphite);
            Mold(0.,4.49*K,1.35,1.33,.04,1.09,K>0.?0xde591c:Iron);
        }
    }
}
