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
// Shared by the reader and the fixed socket on the house meter. Coordinates
// in cm from the panel centre, at the end of the six-contact plug or jack.
struct FMeterP1Seat { double X,Y,Z; };
static FMeterP1Seat MeterP1Seat(solar::meterchoice::Id Model)
{
    using M=solar::meterchoice::Id;
    if(Model==M::ZenP1)return {1.88,1.976,.93};
    if(Model==M::Wizard)return {0.,4.4,.75};
    if(Model==M::EcoP1)return {0.,4.6,1.};
    if(Model==M::TrackerP1)return {0.,2.777,1.24};
    return {};
}
void MeterFace(FVector Foot,FQuat Rotation,solar::meterchoice::Id Model,bool Live,double Scale=1.,bool Mounted=false)
{
    using namespace solarpaint;
    using M=solar::meterchoice::Id;
    constexpr int Chalk=0xedeeeb,Coal=0x292c30,Leaf=0x62ae78;
    const int Lamp=Live?0x60dbb4:0x36434c;
    // Both magnetic trackers are turned over for mounting. Contact lenses
    // point at the meter, the label faces out even while power is off.
    const bool Reversed=Mounted && (Model==M::TrackerIR || Model==M::Tracker);
    auto At=[&](double X,double Y,double Z){
        return Foot+Rotation.RotateVector({Y*Scale,(Reversed?-X:X)*Scale,(Reversed?2.2-Z:Z)*Scale});
    };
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
    auto SideMark=[&](const char* Word,double X,double Y,double Z,double Size){
        const double Sign=X>0.?1.:-1.;
        auto Plane=[&](double U,double V,double T){return At(X+Sign*U/Scale,Y+T/Scale,Z-Sign*V/Scale);};
        DeviceLettering(Plane,Word,0.,0.,0.,Size*Scale,0.,Iron);
    };
    auto Rounded=[&](double W,double H,double D,double R,int Tone,double CX=0.,double Rear=0.){
        Mold(CX,0.,Rear,W-2.*R,H,D-Rear,Tone);
        Mold(CX,0.,Rear,W,H-2.*R,D-Rear-.02,Tone);
        for(double K:{-1.,1.})for(double S:{-1.,1.})
            Lens(CX+K*(W*.5-R),S*(H*.5-R),Rear,2.*R,D-Rear-.04,Tone);
    };
    auto USB=[&](double X,double Bottom,double Z){
        Mold(X,Bottom+.03,Z-.18,.96,.06,.36,Iron);
        Mold(X,Bottom+.018,Z-.126,.84,.05,.252,0x101215);
        Mold(X,Bottom+.006,Z-.027,.61,.038,.054,Alloy);
    };
    auto Plug=[&](double X,double End,double Z){
        Mold(X,End-.77,Z-.36,.98,1.54,.72,0xa7b0b1);
        Mold(X,End-1.42,Z-.41,1.02,.21,.82,Alloy);
        Mold(X,End-.4,Z-.47,.44,.32,.14,0x8a969d);
        for(double K:{-1.,1.}){
            Beam(At(X+.09*K,End-.39,Z-.45),At(X+.09*K,End-1.29,Z-.64),.19*Scale,Alloy);
            Mold(X+.31*K,End-1.05,Z+.36,.12,.43,.042,Iron);
        }
        Mold(X,End-1.3,Z-.68,.47,.12,.08,Alloy);
        for(int J=0;J<6;++J)Mold(X+(J-2.5)*.126,End-.36,Z+.36,.066,.60,.028,0xddb462);
    };
    auto Socket=[&](double X,double Y,double Z,double W,double D,int Contacts=0){
        const double Sign=Y>0.?1.:-1.;
        Mold(X,Y-.019*Sign,Z-D*.5,W,.045,D,Iron);
        Mold(X,Y+.004*Sign,Z-D*.5+.06,W-.11,.012,D-.12,0x101215);
        Mold(X,Y+.008*Sign,Z-D*.46,W*.45,.008,D*.12,Graphite);
        for(int I=0;I<Contacts;I++)
            Mold(X+(I-(Contacts-1)*.5)*.11,Y+.012*Sign,Z+.12*D,.054,.009,.21*D,0xc0a259);
    };
    if(ExternalReader(Model)){
        auto BackLabel=[&](const char* Word,double Y,double Z,double Size,int Tone){
            auto Plane=[&](double U,double V,double T){return At(-V/Scale,Y+T/Scale,Z+U/Scale);};
            DeviceLettering(Plane,Word,0.,0.,0.,Size*Scale,0.,Tone);
        };
        if(Model==M::TrackerIR || Model==M::Tracker){
            const bool First=Model==M::Tracker;
            if(First){
                // First generation, 2023 Basic Tutorials photos 0078–0080.
                // Single round shoulder and orange band on the broad label.
                Mold(0.,-.8,.052,3.7,3.9,1.65,0x244e99);
                Mold(.77,1.805,.052,2.16,1.89,1.65,0x244e99);
                Lens(-.218,1.118,.052,3.264,1.65,0x244e99);
                Lens(-.128,.89,1.67,3.37,.49,0x234d9b);
                for(double K:{-1.,1.})Lens(-.128+.351*K,.89,2.16,.5,.04,Graphite);
                Mold(0.,-.286,.039,2.85,3.42,.015,0x224684);
                Mold(0.,.153,.024,2.85,.67,.015,0xe29d3c);
                BackLabel("EVERHOME",.92,.025,.213,Chalk);
                BackLabel("ECOTRACKER",.153,.016,.257,Chalk);
            }else{
                // https://everhome.cloud/res/img/ecotracker_ir.png
                Rounded(3.5,3.5,1.9,.26,Coal,0.,.029);
                Lens(0.,0.,1.86,3.23,.28,0x333437);
                // Leave the two optical windows recessed below the magnet.
                for(int J=0;J<24;++J){
                    const double A=UE_PI*J/12.;
                    Part(At(1.22*FMath::Sin(A),1.22*FMath::Cos(A),2.17),
                        {.763*Scale,.421*Scale,.06*Scale},0x333437,
                        Rotation*FQuat(FVector::UpVector,Reversed?-A:A));
                }
                Lens(0.,0.,2.14,1.71,.006,Graphite);
                Lens(0.,0.,2.146,1.61,.005,Coal);
                for(double K:{-1.,1.})Lens(.317*K,0.,2.151,.362,.013,0x080a0c);
                BackLabel("EVERHOME",.30,.016,.213,Alloy);
                BackLabel("ECOTRACKER IR",-.70,.014,.175,Alloy);
            }
            USB(0.,First?-2.75:-1.75,1.);
        }else if(Model==M::TrackerP1){
            // everHome's P1 has a raised central spine. The patterned
            // side has no label. The socket is a stepped female RJ12.
            Rounded(5.,5.06,1.79,.31,Coal,0.,.032);
            BackLabel("EVERHOME",.30,.017,.24,Alloy);
            BackLabel("ECOTRACKER P1",-.70,.015,.226,Alloy);
            Mold(0.,0.,1.79,2.10,5.06,.27,0x37383a);
            for(double X:{-1.7,0.,1.7})for(int Row=0;Row<4;++Row){
                const double Z=X==0.?2.06:1.79;
                const double Y=(Row-1.5)*1.20;
                const auto Twist=Rotation*FQuat(FVector::UpVector,UE_PI*.25);
                // Bevelled ridges leave opposing highlights on each facet.
                for(double K:{-1.,1.}){
                    const double T=K*.204;
                    const double A=K*.148;
                    Part(At(X+T*.707,Y+T*.707,Z+.04),{.417*Scale,.82*Scale,.13*Scale},
                        K>0.?0x3e3f42:0x333438,Twist*FQuat(FVector::RightVector,A));
                }
            }
            Mold(0.,2.46,.06,2.10,.59,2.,Coal);
            Mold(0.,2.755,.45,1.66,.018,1.45,Iron);
            Mold(0.,2.764,.80,1.225,.012,.88,0x090b0e);
            Mold(0.,2.764,.58,.84,.012,.22,0x090b0e);
            Mold(0.,2.764,.46,.59,.012,.12,0x090b0e);
            for(int J=0;J<6;++J)Mold((J-2.5)*.126,MeterP1Seat(Model).Y-.004,1.36,.066,.008,.23,0xcfac65);
            USB(0.,-2.53,1.06);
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
            Lens(0.,3.2,2.82,2.71,.051,0x393a3e);
            Print("TIBBER",.31,3.2,2.88,.31,Graphite);
            Beam(At(-.75,3.56,2.89),At(-1.07,3.2,2.89),.061*Scale,Graphite);
            Beam(At(-1.07,3.2,2.89),At(-.61,3.2,2.89),.061*Scale,Graphite);
            Beam(At(-.61,3.2,2.89),At(-.94,2.84,2.89),.061*Scale,Graphite);
            Lens(0.,1.79,2.82,.12,.05,Lamp);
        }else if(Model==M::ZenD0 || Model==M::ZenP1){
            // 37 x 98.47 x 26 mm bodies. Fold the lead along the case,
            // within the 72 x 100 mm named-meter insert plus its margin.
            const bool Optical=Model==M::ZenD0;
            const auto Seat=MeterP1Seat(Model);
            const double X=Optical?-1.31:-.86,Tip=Optical?2.16:Seat.X;
            Rounded(3.7,9.847,2.48,.94,Chalk,X,.008);
            Rounded(3.53,9.69,2.6,.88,0x232429,X,2.41);
            Print("ZENDURE",X,-3.17,2.6,.32,Chalk);
            for(double K:{-1.,1.}){
                Lens(X+.194*K,-2.69,2.596,.422,.012,Chalk);
                Lens(X+.194*K,-2.69,2.608,.29,.008,Coal);
                Beam(At(X+.17*K,-3.79,2.6),At(X,-4.05,2.6),.055*Scale,Alloy);
                Mold(X+1.14*K,0.,0.,.029,7.89,.025,Alloy);
                Mold(X,3.945*K,0.,2.28,.029,.025,Alloy);
            }
            Lens(X,-2.16,2.6,.18,.02,Lamp);
            USB(X-.76,-4.9235,1.55);
            auto Wire=[&](double A,double B,double C,double E,double EndZ=.93){
                Beam(At(A,B,.93),At(C,E,EndZ),.245*Scale,Chalk,true);
            };
            Wire(X,-4.69,X,-4.93);
            Wire(X,-4.93,X+.24,-5.07);
            Wire(X+.24,-5.07,Tip-.74,-5.07);
            Wire(Tip-.74,-5.07,Tip-.29,-4.89);
            Wire(Tip-.29,-4.89,Tip-.06,-4.54);
            Wire(Tip-.06,-4.54,Tip,-4.22);
            if(Optical){
                // Zendure D0 manual p.4, installation step 5. Turn only
                // the probe so its two windows contact the meter at Z=0.
                constexpr double Window=1.32+.04;
                auto Head=[&](double A,double Z,double Diam,double D,int Tone){
                    Lens(A,1.576,Mounted?Window-(Z+D):Z,Diam,D,Tone);
                };
                Wire(Tip,-4.22,Tip,.41,Mounted?Window-(.28+.91*.5):.93);
                Head(Tip,.28,2.64,.91,Chalk);
                Head(Tip,1.19,2.26,.09,Alloy);
                Head(Tip,1.28,1.86,.04,White);
                for(double K:{-1.,1.})Head(Tip+.36*K,1.32,.42,.04,Iron);
            }else{
                Wire(Tip,-4.22,Tip,.52);
                Plug(Tip,Seat.Y,Seat.Z);
            }
        }else{
            // HWE-P1 and EcoFlow P1-MT. Length includes the six-contact plug.
            const bool EcoP=Model==M::EcoP1;
            const auto Seat=MeterP1Seat(Model);
            const double R=EcoP?2.17:2.30,Top=Seat.Y,Z=2.*Seat.Z;
            const double Cy=R-Top;
            const int Tone=EcoP?Coal:White;
            Lens(0.,Cy,0.,2.*R,Z-.46,Tone);
            for(int I=1;I<=4;++I){
                const double A=I*UE_PI*.125;
                const double Front=Z-.46+.42*FMath::Sin(A);
                const double Back=Z-.46+.42*FMath::Sin(A-UE_PI*.125);
                Lens(0.,Cy,Back,2.*R-.84*(1.-FMath::Cos(A)),Front-Back,Tone);
            }
            if(EcoP){
                Lens(0.,Cy,Z-.04,2.92,.013,0x101113);
                Lens(0.,Cy,Z-.027,2.78,.008,Tone);
                Mold(0.,Cy+2.32,.34,1.74,1.07,1.34,Coal);
                Print("ECOFLOW",0.,Cy+2.4,1.7,.28,White);
                Lens(0.,Cy,Z-.019,.52,.009,Iron);
                Lens(0.,Cy,Z-.01,.44,.01,Coal);
                Mold(0.,Cy+.89,Z-.019,.15,.41,.019,Lamp);
                Beam(At(2.11,Cy,1.),At(2.17,Cy,1.),.23*Scale,Graphite,true);
                Beam(At(0.,Cy+R-.23,Z*.5),At(0.,Top-1.4,Z*.5),.44*Scale,Tone,true);
            }else{
                // HomeWizard product photo. The lower 60 degrees are open.
                Lens(0.,Cy,Z-.04,2.276,.04,Chalk);
                auto Ring=[&](int I){
                    const double A=(I-8)*UE_PI/24.;
                    return At(1.184*FMath::Cos(A),Cy+1.184*FMath::Sin(A),Z-.03);
                };
                for(int I=0;I<40;++I)Beam(Ring(I),Ring(I+1),.084*Scale,Lamp,true);
                const double Start=Cy+R-.23;
                Mold(0.,(Start+Top-1.4)*.5,Z*.5-.129,.615,Top-1.4-Start,.258,Tone);
            }
            Plug(Seat.X,Top,Seat.Z);
            USB(0.,-Top,Z*.5);
        }
        return;
    }
    if(Model==M::HitKit){
        // HIT-(5–20)L-G3 manual p.43. Meter-1T-G3, two-CT-port edition.
        // Meter-G3 Fig. 2-1: the 90 mm body has an 18.2 mm terminal.
        constexpr double Mid=-.91;
        for(double K:{-1.,1.}){
            Mold(0.,Mid+K*3.1375,0.,1.8,2.725,.6,Chalk);
            Mold(.894*K,Mid,6.886,.012,2.93,.077,Iron);
            Mold(.07,Mid+K*3.47,5.,.163,.523,.1,White);
            Mold(0.,Mid+K*1.82,.22,1.56,.16,.38,Alloy);
        }
        Mold(0.,Mid,.6,1.8,9.,4.4,Chalk);
        Mold(0.,Mid,5.,1.8,4.5,1.94,Chalk);
        Mold(0.,Mid,6.94,1.57,4.13,.038,White);
        Mold(-.11,4.48,1.,1.07,1.78,2.,0x377b55);
        for(int J=0;J<4;++J){
            const double Z=1.25+.5*J;
            Beam(At(-.11,5.35,Z),At(-.11,5.39,Z),.37*Scale,0x1d3c27,true);
            Beam(At(-.11,5.37,Z),At(-.11,5.403,Z),.273*Scale,Alloy,true);
            Mold(-.11,5.403,Z-.021,.21,.014,.042,Graphite);
            Mold(.428,3.99,Z-.096,.017,.12,.192,Graphite);
        }
        // Meter-G3 p.13 specifies eight RS485 positions. The CT jacks
        // follow the contact strokes in fig.3-2, not a wiring specification.
        Socket(-.11,3.59,3.66,1.193,1.03,8);
        for(double Z:{2.446,3.688})Socket(0.,-5.41,Z,1.08,.99,6);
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
    if(Model==M::Shelly){
        // Current Shelly KB photo, image-20220920-071052: a rounded
        // 22 mm housing, two slim indicators and six side-access screws.
        Mold(0.,0.,.60,2.2,5.14,4.49,Chalk);
        for(double K:{-1.,1.}){
            Lens(0.,K*2.54,.60,2.193,4.485,Chalk);
            Mold(0.,K*2.175,0.,2.05,.85,.61,Chalk);
            Lens(0.,K*2.702,0.,1.80,.61,Chalk);
            Lens(0.,K*1.27,5.,2.02,.68,Chalk);
            Mold(0.,K*1.51,5.68,.59,.19,.011,Alloy);
            Mold(0.,K*1.51,5.691,.49,.124,.009,Live?(K>0.?Leaf:0xbd4546):Iron);
        }
        Mold(0.,0.,5.,2.02,2.544,.68,Chalk);
        Mold(0.,0.,5.68,.022,4.43,.006,Alloy);
        for(int I=0;I<6;++I){
            const double Z=4.545-.692*I;
            auto Bore=[&](double X,double Depth,double Diam,int Tone){
                Beam(At(X,2.562,Z),At(X-Depth,2.562,Z),Diam*Scale,Tone,true);
            };
            Bore(-1.04,.04,.528,Alloy);
            Bore(-1.064,.032,.46,0x216440);
            Bore(-1.068,.032,.31,Alloy);
            Mold(-1.098,2.562,Z-.135,.013,.049,.27,Graphite);
            Beam(At(0.,3.59,Z),At(0.,3.65,Z),.44*Scale,0x172b22,true);
            SideMark(I==0?"N":I==1?"VA":I==2?"VB":I==3?"VC":I==4?"I":"O",-1.098,2.938,Z,.17);
        }
        for(int I=0;I<4;++I){
            const double Z=4.395-.936*I;
            SideMark(I==0?"IA":I==1?"IB":I==2?"IC":"IN",-1.097,-2.671,Z,.19);
            Mold(0.,-3.52,Z-.394,1.08,.242,.788,Iron);
            for(double K:{-1.,1.}){
                Mold(.235*K,-3.633,Z-.265,.368,.034,.53,Graphite);
                Mold(.235*K,-3.652,Z+.037,.091,.009,.125,0xc0a259);
            }
        }
        return;
    }
    // SunEnergyXT version notes name the Pro EM-50 (SPEM-002CEBEU50).
    const bool EM=Model==M::Shelly50;
    const bool Pro=EM || Model==M::ShellyPro || Model==M::Shelly400 || Model==M::Shelly63 || Model==M::EcoShelly;
    const bool Hoy=Model==M::HoyCT,Zen3=Model==M::ZenCT;
    const double W=Wide?7.2:Zen3?3.65:EF?3.6:Anker?3.5:DoubleCT?2.:1.9;
    const double H=Yds?10.1:DHS?9.93:LY?10.:Zen3?9.1:Anker?9.5:EF || DoubleCT?9.:Hoy?9.45:9.4;
    const double D=Wide?6.6:Zen3?6.4:Anker?7.:EF || DoubleCT?6.6:Hoy?6.85:6.9;
    const int BaseTone=Anker || EF || DoubleCT?Coal:Chalk;
    const double Step=D-(Wide?(Yds?1.6:DHS?1.3:1.4):Pro?1.4:2.11);
    auto Screw=[&](double X,double Y,double Z,double Size){
        Lens(X,Y,Z,Size,.04,Graphite);
        Lens(X,Y,Z+.04,Size*.77,.022,Alloy);
        Mold(X,Y,Z+.062,.62*Size,.072,.016,Iron);
    };
    auto Port=[&](double X,double Y,double Z,double Width,double Height){
        Mold(X,Y,Z,Width,Height,.11,Iron);
        Mold(X,Y,Z+.11,Width-.12,Height-.13,.018,0x0e1114);
        for(double K:{-1.,1.})Mold(X+.16*K,Y,Z+.128,.072,.16,.026,0xaf996e);
    };
    auto Antenna=[&](double X){
        Mold(X,H*.5-1.7,Step,.64,.59,.74,0xb59554);
        for(int I=0;I<6;++I){
            const double Y=H*.5-1.46+I*.245;
            Beam(At(X,Y,Step+.49),At(X,Y+.24,Step+.49),(.798-.034*I)*Scale,0x17181a,true);
        }
    };
    auto SwitchIcon=[&](double X,double Y,double Z,double Size,int Tint,int Inside){
        Lens(X,Y,Z,Size,.009,Tint);
        Lens(X,Y,Z+.009,Size*.69,.006,Inside);
        Mold(X,Y+Size*.42,Z+.015,Size*.45,Size*.36,.003,Inside);
        Mold(X,Y+Size*.28,Z+.018,Size*.15,Size*.65,.005,Tint);
    };
    auto RadioIcon=[&](double X,double Y,double Z,double Size,int Tint){
        Mold(X,Y,Z-.004,.18*Size,Size,.009,Tint);
        for(double K:{-1.,1.})for(double S:{-1.,1.})
            Beam(At(X+K*.63*Size,Y,Z),At(X+K*.39*Size,Y+S*.53*Size,Z),.16*Size*Scale,Tint);
    };
    auto WifiIcon=[&](double X,double Y,double Z,double Size,int Tint){
        Lens(X,Y-Size*.37,Z-.006,.19*Size,.012,Tint);
        for(double K:{-1.,1.})for(double R:{.36,.63,.90})
            Beam(At(X,Y+(R-.37)*Size,Z),At(X+K*.7*R*Size,Y+(.72*R-.37)*Size,Z),.136*Size*Scale,Tint);
    };
    auto EndPrint=[&](const char* Word,double X,double Z,double Size,int Tint,bool Top=false){
        const double Sign=Top?1.:-1.;
        auto Plane=[&](double U,double V,double T){return At(X+V/Scale,Sign*(H*.5+.013-U/Scale),Z-Sign*T/Scale);};
        DeviceLettering(Plane,Word,0.,0.,0.,Size*Scale,0.,Tint);
    };
    for(double S:{-1.,1.})Mold(0.,S*(H+3.5)*.25,0.,W,(H-3.5)*.5,.7,BaseTone);
    Mold(0.,0.,.7,W,H,Step-.7,BaseTone);
    Mold(0.,0.,Step,W-.03,4.52,D-Step-.17,BaseTone);
    Mold(0.,0.,D-.17,W-.11,4.37,.13,BaseTone);
    if(Zen3){
        // ZDSMCT v2 §4.2, p.5. The N position beside IL3-IL1 is shown
        // separately from the six CT inputs. No change to supplied CTs.
        Mold(0.,0.,D-.04,W-.18,4.24,.032,0x242528);
        for(int I=0;I<4;++I){
            const double X=.733*(I-1.5);
            Screw(X,3.8,Step,.524);
            Mold(X,4.25,Step,.39,.31,.016,Graphite);
            Print(I==0?"N":I==1?"L3":I==2?"L2":"L1",X,4.25,Step+.03,.174,White);
        }
        for(double K:{-1.,1.})for(double Y:{-4.18,3.15})Screw(1.5*K,Y,Step,.47);
        for(int Row:{3,4})for(int I=0;I<Row;++I){
            const double X=(I-(Row-1)*.5)*.765,Z=Row==3?3.77:2.39;
            Mold(X,-4.535,Z-.382,.723,.037,.764,Iron);
            Mold(X,-4.554,Z-.317,.587,.011,.634,Row==4 && !I?0x101215:0x101214);
            for(double K:{-1.,1.}){
                Mold(X,-4.56,Z+.152*K-.14,.304,.007,.28,Alloy);
                Mold(X,-4.564,Z+.152*K-.07,.147,.004,.14,Graphite);
            }
            if(Row==3){
                Mold(X,-4.246,Step,.48,.32,.034,Graphite);
                Print(I==0?"L3":I==1?"L2":"L1",X-.03,-4.246,Step+.051,.174,White);
                Beam(At(X+.129,-4.226,Step+.051),At(X+.157,-4.159,Step+.051),.021*Scale,White);
                Print("50A",X,-3.918,Step+.022,.157,Iron);
            }else{
                Mold(X,-4.55,1.67,.448,.013,.32,Graphite);
                EndPrint(I==0?"N":I==1?"IL3":I==2?"IL2":"IL1",X,1.83,.148,White);
                EndPrint("120A",X,1.468,.137,Iron);
            }
        }
        for(double K:{-1.,1.}){
            Lens(-.578+K*.169,1.3,D-.008,.364,.014,White);
            Lens(-.578+K*.169,1.3,D+.006,.238,.008,Coal);
            Mold(-.578+K*.169,1.3,D+.014,.167,.033,.005,White);
        }
        Mold(-.747,1.3,D+.014,.033,.167,.005,White);
        Print("ZENDURE",-.58,.85,D,.33,White);
        Lens(.86,.95,D-.008,.65,.025,Chalk);
        const int Led=Live?Lamp:Alloy;
        auto Stroke=[&](double X1,double Y1,double X2,double Y2,int Tint){
            Beam(At(X1,Y1,D+.009),At(X2,Y2,D+.009),.033*Scale,Tint);
        };
        Stroke(-.89,.058,-1.036,-.18,Led);
        Stroke(-1.04,-.18,-.893,-.18,Led);
        Stroke(-.937,-.368,-.791,-.129,Led);
        Stroke(-.939,-.129,-.791,-.129,Led);
        WifiIcon(0.,-.156,D+.009,.363,Led);
        Mold(.914,-.156,D-.008,.36,.36,.014,Led);
        Stroke(.751,-.156,.835,-.156,Coal);
        Stroke(.835,-.156,.886,-.044,Coal);
        Stroke(.886,-.044,.953,-.247,Coal);
        Stroke(.953,-.247,1.009,-.156,Coal);
        Stroke(1.009,-.156,1.074,-.156,Coal);
        Print("POWER",-.914,-.53,D,.147,Alloy);
        Print("IOT",0.,-.53,D,.147,Alloy);
        Print("ZENLINK",.914,-.53,D,.128,Alloy);
        return;
    }
    if(Wide){
        // Huawei PCN: DTSU71 has ribbed terminal shields. Use the blue
        // DHSU1079-CT face in the same PCN (green also appears in guides).
        const int Stripe=Yds?0x1085b9:LY?0x16418a:0x14a9ce;
        if(LY){
            for(double K:{-1.,1.}){
                Mold(0.,3.59*K,Step,6.99,2.58,.18,White);
                for(int J=-5;J<=5;++J)Mold(.57*J,3.64*K,Step+.18,.491,1.96,.039,0xd5d6d3);
                Mold(0.,2.4*K,Step+.18,5.4,.182,.098,Alloy);
                for(double A:{-1.,1.})Mold(2.74*A,2.4*K,Step+.18,.24,.37,.11,White);
            }
        }else{
            for(double K:{-1.,1.})for(double A:{-1.,1.}){
                Mold(3.26*K,(H*.5-1.30)*A,Step,.515,2.58,.38,White);
                Mold(3.59*K,3.16*A,3.07,.022,.58,.236,Iron);
            }
            Mold(0.,-3.05,Step,5.45,1.37,.023,0xcacdc9);
            for(int I=0;I<4;++I){
                const double X=(I-1.5)*1.54;
                Screw(X,4.07,Step,.52);
                if(DHS)Print(I==0?"3":I==1?"6":I==2?"9":"10",X,4.54,Step+.022,.185,Iron);
            }
            if(Yds){
                Print("CT CURRENT INPUT",-.49,-3.79,Step+.028,.146,Iron);
                Print("RS485",1.47,-3.79,Step+.028,.146,Iron);
            }
            Mold(0.,-3.05,Step,4.41,.63,.1,Yds?0x427b57:Alloy);
            for(int J=0;J<8;++J){
                const double X=(J-3.5)*.526;
                Screw(X,-3.05,Step+.10,.35);
                if(Yds)Mold(X,-4.42,Step,.49,.48,.06,J<2?Gold:J<4?Leaf:J<6?0xb43b47:Alloy);
                else{
                    constexpr const char* Numbers[]={"13","14","16","17","19","21","24","25"};
                    Print(Numbers[J],X,-3.65,Step+.029,.168,Graphite);
                }
            }
        }
        Mold(0.,1.84,D-.04,6.90,.32,.034,Stripe);
        if(Yds)Mold(-2.39,1.63,D-.04,2.12,.18,.04,Stripe);
        if(LY)Mold(0.,-1.94,D-.04,6.87,.14,.035,Stripe);
        Print(Yds?"YDS60-C24":LY?"DTSU71":"DHSU1079-CT",-2.36,1.84,D-.001,.184,White);
        Print("SMART POWER SENSOR",1.52,1.36,D-.02,.163,Graphite);
        if(LY)Print("250A/50mA   50/60Hz",.59,-.615,D-.02,.154,Graphite);
        else Print("250A/50mA",-2.65,.32,D-.02,.138,Graphite);
        const double LCD=LY?5.26:4.83;
        Mold(.59,.32,D-.04,LCD,1.61,.029,Graphite);
        Mold(.59,.32,D-.011,LCD-.16,1.46,.013,Live?0x9cae98:0x56675a);
        Lens(-1.43,-1.23,D-.04,.24,.05,Lamp);
        for(int J=-1;J<=1;++J){
            const double X=.90+J*1.28;
            if(Yds)Mold(X,-1.23,D-.04,.91,.61,.031,Stripe);
            else Lens(X,-1.23,D-.04,.66,.031,Stripe);
            // DTSU71 has outlined keys and a return symbol. The other
            // two sensors use filled SET, ESC and right-arrow keys.
            if(LY)Lens(X,-1.23,D-.009,.544,.009,Chalk);
            const int Glyph=LY?Stripe:White;
            auto Stroke=[&](double A,double B,double C,double E){
                Beam(At(X+A,-1.23+B,D+.006),At(X+C,-1.23+E,D+.006),.045*Scale,Glyph,true);
            };
            if(J<0)Print("SET",X,-1.23,D+.003,.15,Glyph);
            else if(J==0 && !LY)Print("ESC",X,-1.23,D+.003,.15,Glyph);
            else if(J==0){
                Stroke(.03,-.15,.13,-.06);
                Stroke(.13,-.06,.12,.068);
                Stroke(.12,.068,.016,.143);
                Stroke(.016,.143,-.115,.096);
                Stroke(-.115,.096,-.144,-.005);
                Stroke(-.144,-.005,-.197,.084);
                Stroke(-.144,-.005,-.044,.023);
            }else if(LY){
                for(int I=0;I<6;++I)
                    Mold(X-.082+I*.04,-1.23,D,.041,.294-.048*I,.015,Glyph);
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
            Screw(X,EF?3.82:4.04,Step,.43);
            if(EF){
                Mold(X,4.49,2.22,.42,.03,.45,0x0c0d0e);
                EndPrint(A<0.?"B":"A",X,1.94,.18,Chalk,true);
            }else Print(A<0.?"A":"B",X,4.45,Step+.018,.196,Chalk);
        }
        if(EF){
            Mold(.72,4.485,1.86,1.40,.035,1.09,0x0e1011);
            for(int I=0;I<8;++I)Mold(.72+(I-3.5)*.125,4.511,2.53,.057,.014,.29,0xc0a259);
            for(int I=0;I<4;++I){
                const double X=(I-1.5)*.758;
                Screw(X,-3.87,Step,.52);
                Print(I==0?"L1":I==1?"L2":I==2?"L3":"N",X,-3.21,Step+.014,.16,Chalk);
            }
            for(int J=-9;J<=9;++J)Mold(.178*J,2.26,Step+.11,.047,.015,1.68,Iron);
            for(double S:{-1.,1.})for(double K:{-1.,1.})
                Mold(1.795*S,3.06*K,2.09,.02,.60,.19,Graphite);
            auto SideText=[&](const char* Word,double X,double Size){
                auto Plane=[&](double U,double V,double T){return At(X+T/Scale,-V/Scale,D-U/Scale);};
                DeviceLettering(Plane,Word,0.,0.,0.,Size*Scale,0.,Chalk);
            };
            SideText("ECOFLOW",-1.07,.293);
            SideText("SMART METER",1.4,.202);
            for(int I=0;I<3;++I)Lens(.86,1.14-.65*I,D-.012,.188,.02,Lamp);
            SwitchIcon(.86,.888,D-.012,.16,Alloy,Coal);
            WifiIcon(.86,.238,D,.171,Alloy);
            Print("485",.86,-.42,D,.131,Alloy);
            Mold(.86,-.98,D-.012,.26,.49,.041,Iron);
        }else{
            Print("ANKER",0.,1.34,D,.35,Chalk);
            Print("SOLIX",0.,.94,D,.22,Alloy);
            for(int J=-1;J<=1;++J)Mold(-.44+.48*J,-.917,D-.012,.20,.20,.02,Lamp);
            SwitchIcon(-.92,-1.23,D-.012,.18,Alloy,Coal);
            RadioIcon(-.44,-1.23,D,.18,Alloy);
            Print("485",.04,-1.23,D,.141,Alloy);
            Lens(.854,-.917,D-.012,.59,.017,Iron);
            Lens(.854,-.917,D+.005,.46,.009,Coal);
            SwitchIcon(.854,-.917,D+.014,.32,Alloy,Coal);
            for(int J=-12;J<=12;++J){
                const double X=J*.2,A=std::max(-.50,-1.56-X),B=std::min(.50,1.56-X);
                if(B>A)Beam(At(X+A,-3.25+A,Step+.014),At(X+B,-3.25+B,Step+.014),.082*Scale,Iron);
            }
            Mold(0.,-3.57,Step+.055,.58,.41,.018,Graphite);
            Print("CT",0.,-3.57,Step+.088,.216,White);
            Socket(0.,-4.75,4.15,1.22,.93);
            for(int J=0;J<4;++J){
                const double X=(J-1.5)*.71;
                Beam(At(X,-4.72,2.53),At(X,-4.76,2.53),.36*Scale,Graphite,true);
                Screw(X,-4.07,Step,.43);
                Print(J==0?"L1":J==1?"L2":J==2?"L3":"N",X,-4.49,Step+.017,.181,Chalk);
            }
        }
        return;
    }
    if(Pro){
        // C,N and A,B on staggered green blocks. IA,IB and IC,IN
        // below, with the Ethernet port on the end instead of the face.
        for(int Row=0;Row<2;++Row){
            const double Y=2.93+Row*1.14,Z=Step+.88*(1-Row);
            if(EM && !Row){
                Mold(0.,Y,Step,1.63,.83,.09,Alloy);
                for(double K:{-1.,1.})Mold(.81*K,Y,Step,.139,.93,.91,Chalk);
                Mold(0.,Y-.41,Step,1.71,.125,.91,Chalk);
            }else Mold(0.,Y,Step,1.71,.89,Z-Step+.13,0x378557);
            if(EM && Row)Mold(0.,-Y,Step,1.71,.89,.13,0x266da2);
            for(double K:{-1.,1.}){
                if(!EM || Row){
                    Screw(.416*K,Y,Z+.13,.45);
                    Print(EM?(K<0.?"O":"I"):Row?(K<0.?"C":"N"):(K<0.?"A":"B"),
                        .416*K,Y-.337,Z+.138,.151,Chalk);
                }
                if(EM && Row){
                    Screw(.416*K,-Y,Z+.13,.45);
                    Print(K<0.?"N":"L",.416*K,-Y+.34,Z+.14,.147,Chalk);
                }else{
                    Port(.421*K,-Y-.079,Z,.78,.61);
                    Print(Row?(K<0.?"IC":"IN"):(K<0.?"IA":"IB"),
                        .416*K,-Y+.32,Z+.141,.155,Chalk);
                }
            }
            if(!Row)Mold(0.,-Y,Step,1.74,.81,Z-Step,Chalk);
        }
        Mold(0.,-4.68,1.31,1.48,.05,1.18,Iron);
        Mold(0.,-4.706,1.43,1.29,.012,.91,0x171a1d);
        for(int I=0;I<8;++I)Mold((I-3.5)*.123,-4.716,2.01,.058,.009,.28,0xc0a259);
        for(double K:{-1.,1.}){
            Mold(.95,2.3*K,1.99,.008,.024,2.92,Iron);
            Mold(.95,0.,3.45+1.46*K,.008,4.6,.024,Iron);
        }
        SideMark(EM?"O     I":"C     N",.951,1.79,3.45,.24);
        if(!EM)SideMark("A     B",.951,1.09,3.45,.24);
        SideMark("SHELLY",.951,0.,3.45,.24);
        SideMark("IA    IB",.951,-1.09,3.45,.24);
        SideMark(EM?"N     L":"IC    IN",.951,-1.79,3.45,.24);
        SideMark("LAN",.951,-4.1,3.45,.24);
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
    if(Hoy){
        Mold(0.,1.69,D-.04,1.70,.56,.027,0x284f8c);
        Print("HOYMILES",0.,1.69,D,.215,White);
        Print("THREE-PHASE",0.,1.217,D-.012,.128,Dark);
        Print("SMART METER",0.,.97,D-.012,.124,Dark);
        for(int J=0;J<3;++J){
            Mold(.27,.44-.44*J,D-.04,.34,.15,.035,Lamp);
            if(J==1)Print("485",.644,0.,D-.015,.117,Iron);
            else if(J==0)SwitchIcon(.64,.44,D-.036,.163,Iron,Chalk);
            else RadioIcon(.64,-.44,D-.01,.16,Iron);
        }
        Lens(-.26,-1.47,D-.04,.71,.023,Iron);
        Lens(-.26,-1.47,D-.017,.60,.015,Chalk);
        Mold(-.26,-1.47,D-.002,.027,.38,.012,Iron);
        for(double K:{-1.,1.}){
            Beam(At(-.26,-1.47+.19*K,D+.005),At(-.147,-1.47+.095*K,D+.005),.025*Scale,Iron);
            Beam(At(-.147,-1.47+.095*K,D+.005),At(-.37,-1.47-.098*K,D+.005),.025*Scale,Iron);
        }
        // HMeter-CT-T120-RW Rev. 1.3, section 2.3. The upper circle
        // receives the antenna. Terminal pitches are illustrative.
        Lens(-.26,2.83,Step,.51,.041,Alloy);
        Lens(-.26,2.83,Step+.041,.34,.018,Iron);
        Lens(-.26,2.83,Step+.059,.19,.014,Graphite);
        Mold(0.,H*.5-.015,2.86,1.26,.032,1.04,Iron);
        for(double K:{-1.,1.}){
            Mold(0.,H*.5+.005,3.215+.225*K,.84,.011,.33,Graphite);
            Mold(.042,H*.5+.01,3.33+.225*K,.32,.006,.097,0xc0a259);
        }
        // End-entry CT plug and separate L1/L2/L3/N spring block.
        Socket(0.,-H*.5,3.75,1.06,.96);
        Mold(0.,-H*.5+.015,.79,1.26,.034,2.31,Iron);
        for(int J=0;J<4;++J){
            const double Z=1.135+.54*J;
            Mold(.16,-H*.5-.004,Z-.18,.66,.012,.36,Graphite);
            Mold(.16,-H*.5-.01,Z-.077,.38,.004,.154,0xc0a259);
            Mold(-.37,-H*.5-.004,Z-.16,.23,.012,.32,Chalk);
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
            if(J==2)Print("485",.16,-.38,D,.131,Alloy);
            else if(J==0)SwitchIcon(.16,.86,D-.006,.177,Alloy,Coal);
            else WifiIcon(.16,.24,D,.175,Alloy);
        }
        Mold(0.,-1.22,D-.006,.64,.41,.026,Iron);
        Print("RESET",0.,-1.22,D+.028,.123,White);
        Lens(-.21,2.87,Step,.41,.08,0xb08a4d);
        Lens(-.21,2.87,Step+.08,.28,.017,0x725d35);
        Lens(-.21,2.87,Step+.097,.14,.012,Graphite);
        Print("WIFI",.36,2.87,Step+.018,.136,Alloy);
        for(double K:{-1.,1.}){
            Print(K>0.?"CT1":"CT2",0.,3.84*K,Step+.03,.24,Alloy);
            Socket(0.,4.5*K,3.90,1.33,1.10);
            Mold(0.,4.49*K,2.04,1.33,.029,1.09,Iron);
            Mold(0.,4.507*K,2.16,1.13,.008,.846,K>0.?0xde591c:Alloy);
            Mold(0.,4.511*K,2.32,.968,.004,.52,K>0.?0x833810:Iron);
            for(double A:{-1.,1.})Mold(.998*A,3.06*K,2.09,.009,.48,.15,Graphite);
        }
    }
}

// The storage rack already carries its own instrument. Keep it off the
// house panel and preserve generic labels on historical LAN/radio orders.
static bool HasServiceMeter(const solar::Build& B)
{
    return B.needsMeter() && !B.hasACStore() && (NamedMeter(B) || B.solixMeter() || B.dtsuMeter());
}
static solar::meterchoice::Id ServiceMeterId(const solar::Build& B)
{
    using M=solar::meterchoice::Id;
    return B.solixMeter()?M::Solix2:B.dtsuMeter()?M::Dtsu:B.meterId;
}
// The front of the plate is the common datum for first installation,
// replacement and operation. The HIT top terminal offsets its DIN slot.
void MeterSupport(FVector Plate,FQuat Q,solar::meterchoice::Id Model)
{
    using M=solar::meterchoice::Id;
    if(!ExternalReader(Model)){
        const auto F=Q.GetAxisX(),Up=Q.GetAxisZ();
        const auto Centre=Plate+Up*(Model==M::HitKit?-.91:0.);
        Part(Centre-F*.29,{.58,11.6,3.46},solarpaint::Zinc,Q);
        for(double K:{-1.,1.})Part(Centre-F*.40+Up*(1.56*K),{.36,11.6,.24},solarpaint::Alloy,Q);
        return;
    }
    const auto Seat=MeterP1Seat(Model);
    if(!Seat.Z)return;
    const auto At=[&](double X,double Y,double Z){
        return Plate+Q.RotateVector({-Z,Seat.X+X,Seat.Y+Y});
    };
    const auto Block=[&](double X,double Y,double Z,double W,double H,double D,int Tone){
        Part(At(X,Y,Z),{D,W,H},Tone,Q);
    };
    const bool Patch=Model==M::TrackerP1;
    const double Z=Seat.Z,Tip=Patch?2.1:0.,Depth=Z+.59;
    if(Patch){
        // everHome supplies an RJ12 patch lead between two female sockets.
        for(int J=0;J<6;++J)Block((J-2.5)*.126,.008,Z+.235,.051,.016,.18,0xc19654);
        Block(0.,.208,Z,.98,.384,.72,0xa7b0b1);
        for(double Y:{.47,1.19})Block(0.,Y,Z,.995,.16,.76,0x303134);
        Beam(At(0.,.54,Z),At(0.,1.13,Z),.304,0x16181a,true);
        Block(0.,Tip-.42,Z,.98,.84,.72,0xa7b0b1);
        for(int J=0;J<6;++J)Block((J-2.5)*.126,Tip-.36,Z+.374,.066,.60,.028,0xddb462);
    }
    // Downward-facing P1 receptacle with a latch recess and six springs.
    constexpr int Edge=0x5b6367;
    Block(0.,Tip+.16,Depth*.5,1.44,.32,Depth,Edge);
    for(double K:{-1.,1.})Block(K*.618,Tip-.4,Depth*.5,.204,.8,Depth,Edge);
    Block(0.,Tip-.4,(Z-.66)*.5,1.032,.8,Z-.66,Edge);
    Block(0.,Tip-.4,Z+.495,1.032,.8,.19,Edge);
    for(int J=0;J<6;++J)Block((J-2.5)*.126,Tip-.36,Z+.394,.045,.55,.012,0xae813d);
    auto Plane=[&](double U,double V,double T){return At(V,Tip-.25+T,Depth+.005-U);};
    DeviceLettering(Plane,"P1",0.,0.,0.,.31,0.,solarpaint::White);
}
// Move a P1 plug under its socket before the last upward insertion.
static FVector MeterOffset(FQuat Q,solar::meterchoice::Id Model,double Travel,double Reach)
{
    if(!MeterP1Seat(Model).Z)return Q.RotateVector({-Reach*Travel,0.,9.*Travel});
    if(Travel<.1)return Q.RotateVector({0.,0.,-9.*Travel});
    if(Travel<.2)return Q.RotateVector({-2.*Reach*(Travel-.1),0.,-.9});
    return Q.RotateVector({-Reach*Travel,0.,-.9+9.9*(Travel-.2)/.8});
}
// Back is the wall/post contact point. -X is the viewing side, +Z is up.
// The DIN rail is seated inside the rear recess. Magnetic readers have
// their optical windows against the plate even before the system test.
void ServiceMeterPanel(FVector Back,FQuat Q,solar::meterchoice::Id Model,bool Live,double Travel=0.)
{
    using M=solar::meterchoice::Id;
    const auto F=Q.GetAxisX();
    Part(Back-F*1.15,{2.30,12.5,11.1},0xe3e6e9,Q);
    const auto Plate=Back-F*2.30;
    MeterSupport(Plate,Q,Model);
    const auto Foot=Plate+MeterOffset(Q,Model,Travel,29.);
    const auto Face=Q*FQuat(FVector::RightVector,-.5*UE_PI);
    if(Model==M::Solix2 || Model==M::Dtsu)MeterAssembly(Foot,Face,Model==M::Solix2,true,Live);
    else MeterFace(Foot,Face,Model,Live,1.,true);
}
