#include "SolarRuntime.h"
#include "SolarReserveDisplay.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Base64.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonWriter.h"

// The same local test bench runs from both editions. No service, upload,
// shell command or network listener. The portable JSON is the source of truth.
namespace solarbench
{
FString Snapshot(const solar::Game& Game,const solar::Life& Live)
{
    using namespace solar;
    const auto& B=Game.cfg;
    const auto& Q=Game.receipt;
    const auto Series=FString::Printf(TEXT("huawei%dmap0"),B.map0KW());
    const FString One=Series+TEXT("b"),Two=Series+TEXT("b2"),Three=Series+TEXT("b3");
    const TCHAR* Devices[]={TEXT("hms"),TEXT("hms4"),TEXT("solix"),TEXT("zen"),TEXT("solix4"),
        TEXT("hiX"),TEXT("hiAC"),TEXT("eco"),TEXT("hit10"),TEXT("hit12"),TEXT("hit15"),TEXT("hit20"),
        TEXT("hit10b"),TEXT("hit12b"),TEXT("hit15b"),TEXT("hit20b"),TEXT("eco5"),
        TEXT("hms2000"),TEXT("hmsduo"),TEXT("hmsmix"),TEXT("huawei15"),TEXT("huawei15b"),
        TEXT("sxt500"),TEXT("sf2400pro"),TEXT("sxt500pro"),TEXT("bdm600x"),*Series,*One,*Two,*Three,TEXT("sbmax"),TEXT("hms4001t")};
    static_assert(UE_ARRAY_COUNT(Devices)==solar::deviceCount);
    const TCHAR* Sites[]={TEXT("fence"),TEXT("balcony"),TEXT("wall"),TEXT("garden"),TEXT("flat"),TEXT("pitch")};
    static_assert(UE_ARRAY_COUNT(weather::ids)==weather::cityCount);
    if(B.city<0 || B.city>=weather::cityCount || B.site==Site::Park) return {};
    const TCHAR* Models[]={TEXT("joly"),TEXT("aiko"),TEXT("ulica"),TEXT("flex")};
    FString Payload;
    auto W=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Payload);
    W->WriteObjectStart();
    W->WriteValue(TEXT("version"),TEXT("solar-lab/1"));
    W->WriteValue(TEXT("origin"),TEXT("UE5"));
    W->WriteValue(TEXT("dev"),Devices[B.unit]);
    if(B.solarbankMaxACStore())
    {
        W->WriteValue(TEXT("acStorage"),TEXT("sbmaxac"));
        W->WriteValue(TEXT("acPacks"),B.packs);
    }
    W->WriteValue(TEXT("site"),Sites[int(B.site)]);
    W->WriteValue(TEXT("city"),FString(UTF8_TO_TCHAR(weather::ids[B.city])));
    W->WriteValue(TEXT("name"),FString::Printf(TEXT("UE5 · %d × %d Wp · %s"),B.count,B.watts(),*FDateTime::Now().ToString(TEXT("%d.%m. %H.%M"))));
    W->WriteValue(TEXT("azimuth"),(B.headingDeg+540)%360-180);
    W->WriteValue(TEXT("tilt"),B.tilt());
    W->WriteValue(TEXT("limit"),B.acLimitW());
    W->WriteValue(TEXT("rate"),Life::tariff);
    W->WriteValue(TEXT("reserve"),Game.settledPolicy==Policy::Direct?100:
        reserveui::limits(B.spec(),Live.reservePercent).percent(Game.settledPolicy==Policy::Reserve));
    // The receipt is immutable. A later PV delivery changes wiring, not that receipt.
    int Runs=FMath::Max(1,Q.schedule.runs);
    double Measured=Q.measured;
    for(const auto& Upgrade:Game.upgrade.history)
    {
        if(!Upgrade.addPanel()) continue;
        Runs=B.stringInverter()?B.strings():B.count;
        Measured=0.;
        for(int I=0;I<B.count;++I) Measured+=B.route(I).cm;
        break;
    }
    if(B.solarbankMax())
    {
        Runs=B.strings();
        Measured=B.wireLength();
    }
    if(B.groupedPV())
    {
        Runs=4;
        Measured=0.;
        for(int I=0;I<B.count;++I) Measured+=B.route(I).cm;
        for(int C=0;C<4;++C) if(B.branchCount(C)>1) Measured+=B.trunk(C).cm;
    }
    W->WriteValue(TEXT("strings"),Runs);
    W->WriteValue(TEXT("voltage"),B.groupedPV()?38.:38.*B.count/Runs);
    W->WriteValue(TEXT("metres"),Measured*.01/Runs);
    W->WriteValue(TEXT("spent"),(Q.total+Game.upgrade.spentCents)*.01);
    W->WriteValue(TEXT("meter"),!B.needsMeter()?FString():FString(UTF8_TO_TCHAR(B.meterName())));
    // Keep the existing energy coordinates below intact. The optional visual
    // copy is in metres, Y up, with z=0 on the front wall, like world.js.
    const auto MainHouse=B.house();
    const auto Visual=[&MainHouse](V P){return V{-P.y*.01,P.z*.01,(MainHouse.front-P.x)*.01};};
    const auto Position=[&](V P)
    {
        const auto S=Visual(P);
        W->WriteValue(TEXT("x"),S.x); W->WriteValue(TEXT("y"),S.y); W->WriteValue(TEXT("z"),S.z);
    };
    const auto Size=[&](double Width,double Height,double Depth)
    {
        W->WriteValue(TEXT("w"),Width*.01); W->WriteValue(TEXT("h"),Height*.01);
        W->WriteValue(TEXT("d"),Depth*.01);
    };
    W->WriteObjectStart(TEXT("spatial"));
    W->WriteValue(TEXT("site"),Sites[int(B.site)]);
    W->WriteValue(TEXT("azimuth"),(B.headingDeg+540)%360-180);
    W->WriteObjectStart(TEXT("house"));
    const bool Flat=MainHouse.slope==0.;
    const int Floors=B.roof()?(B.upperFloor()?2:1):B.balcony()?3:2;
    const TCHAR* Styles[]={TEXT("family"),TEXT("bungalow"),TEXT("duplex"),TEXT("townhouse"),TEXT("apartment")};
    W->WriteValue(TEXT("type"),Styles[B.style()]);
    W->WriteValue(TEXT("facade"),TEXT("putz"));
    W->WriteValue(TEXT("width"),MainHouse.halfWidth*.02);
    W->WriteValue(TEXT("depth"),(MainHouse.back-MainHouse.front)*.01);
    W->WriteValue(TEXT("height"),MainHouse.edgeZ*.01);
    W->WriteValue(TEXT("floors"),Floors);
    W->WriteValue(TEXT("roof"),Flat?TEXT("flat"):TEXT("pitch"));
    W->WriteValue(TEXT("pitch"),MainHouse.slope);
    W->WriteValue(TEXT("peak"),(Flat?MainHouse.edgeZ+23.4:MainHouse.roofZ(MainHouse.ridge()))*.01);
    W->WriteValue(TEXT("flatY"),MainHouse.edgeZ*.01);
    W->WriteValue(TEXT("roofWidth"),(MainHouse.halfWidth*2.+40.)*.01);
    W->WriteValue(TEXT("roofDepth"),(MainHouse.right-MainHouse.left+(Flat?5.:0.))*.01);
    W->WriteValue(TEXT("deckY"),B.balcony()?B.platform()*.01:0.);
    W->WriteValue(TEXT("deckWidth"),B.balcony()?4.2:0.);
    W->WriteValue(TEXT("deckDepth"),B.balcony()?1.8:0.);
    W->WriteValue(TEXT("railHeight"),1.261);
    W->WriteObjectEnd();
    W->WriteArrayStart(TEXT("panels"));
    for(int I=0;I<B.count;++I)
    {
        W->WriteObjectStart();
        Position(B.center(I));
        W->WriteValue(TEXT("w"),B.panelWidth(I)*.01); W->WriteValue(TEXT("h"),B.panelHeight(I)*.01);
        W->WriteValue(TEXT("site"),Sites[int(B.panelSite(I))]);
        W->WriteValue(TEXT("tilt"),B.panelTilt(I)); W->WriteValue(TEXT("yaw"),B.angle(I));
        W->WriteValue(TEXT("wp"),B.watts()); W->WriteValue(TEXT("model"),Models[B.panel]);
        W->WriteObjectEnd();
    }
    W->WriteArrayEnd();
    // The equipment frame carries both enclosures on a retrofit, and a
    // separate storage bank beside the HIT. Coordinates denote bottom centres.
    const auto FaceId=B.unitAnchor().face;
    const TCHAR* Faces[]={TEXT("ground"),TEXT("balcony"),TEXT("wall"),TEXT("roof"),TEXT("rearRoof"),
                          TEXT("floor0"),TEXT("floor1"),TEXT("ground")};
    const auto Unit=[&](const TCHAR* Key,V Base,double Width,double Height,double Depth,bool Level=false)
    {
        W->WriteObjectStart(Key); Position(Base); Size(Width,Height,Depth);
        W->WriteValue(TEXT("face"),Faces[int(Level?B.acStoreAnchor().face:FaceId)]);
        W->WriteValue(TEXT("tilt"),Level || B.solarbankMax()?0.:-B.inclination(FaceId));
        W->WriteObjectEnd();
    };
    const int Id=B.unit;
    if(B.huawei())
    {
        Unit(TEXT("device"),B.unitAt(-1.5,0.,10.),B.map0()?49.:54.6,46.,B.map0()?13.:22.8);
        if(B.luna()) Unit(TEXT("battery"),B.unitAt(-1.5,B.stationOffset(1),3.),59.,B.lunaHeight(),25.5);
    }
    else if(B.nep())
    {
        Unit(TEXT("device"),B.unitAt(-3.,0.,37.1),22.7,13.2,5.);
    }
    else if(B.solarbankMax())
    {
        const auto Base=B.unitAt(0.,0.,maxbank::base);
        for(const TCHAR* Key:{TEXT("device"),TEXT("battery")})
            Unit(Key,Base,maxbank::width,maxbank::height(false,B.packs),maxbank::depth(false));
    }
    else if(B.stringInverter())
    {
        Unit(TEXT("device"),B.unitAt(-1.,Id>=12?-17.5:0.,5.3),53.9,56.,23.2);
        if(Id>=12) Unit(TEXT("battery"),B.unitAt(-1.,28.2,3.),31.,50.1,27.5);
    }
    else if(Id<2 || Id==6 || Id==17 || B.dualHMS())
    {
        const double Height=Id==6?13.5:Id?18.:14.2;
        Unit(TEXT("device"),B.unitAt(-3.,0.,(Id==6?51.6:43.7)-Height*.5),Id?33.1:26.1,Height,Id?4.06:3.51);
        if(Id==6) Unit(TEXT("battery"),B.unitAt(-2.,0.,5.15),52.,36.7,19.9);
    }
    else
    {
        // A combined inverter and storage have one physical enclosure.
        const auto Pack=[&](V Base,double Width,double Height,double Depth)
        {
            Unit(TEXT("device"),Base,Width,Height,Depth);
            Unit(TEXT("battery"),Base,Width,Height,Depth);
        };
        if(Id==2) Pack(B.unitAt(-2.55,0.,19.65),46.,26.25,25.4);
        if(Id==3) Pack(B.unitAt(-1.,0.,19.65),39.27,27.6,23.63);
        if(Id==4) Pack(B.unitAt(-2.3,0.,15.65),46.,33.85,30.5);
        if(Id==5) Pack(B.unitAt(-2.,0.,15.65),52.,36.7,19.9);
        if(Id==16) Pack(B.unitAt(-1.5,0.,19.65),29.5,48.9,29.8);
        if(B.sunEnergyXT()) Pack(B.unitAt(0.,0.,Sun500::base+B.packs*Sun500::packHeight),Sun500::width,Sun500::height,Sun500::depth);
        if(Id==23) Pack(B.unitAt(-1.,0.,19.65+B.packs*28.3),32.6,29.4,25.1);
        if(Id==7) Pack(B.unitAt(-1.,0.,9.65),28.4,44.1,25.5);
    }
    if(B.solarbankMaxACStore())
        Unit(TEXT("battery"),B.acAt(0.,0.,acrack::top),
             maxbank::width,maxbank::height(true,B.packs),maxbank::depth(true),true);
    if(B.dualHMS())
    {
        const bool Small=B.stationUnit(1)==0;
        W->WriteObjectStart(TEXT("rig"));
        W->WriteValue(TEXT("microPair"),true);
        W->WriteValue(TEXT("primary"),Devices[B.stationUnit(0)]);
        W->WriteValue(TEXT("secondary"),Devices[B.stationUnit(1)]);
        Unit(TEXT("second"),B.unitAt(-3.,B.stationOffset(1),Small?36.6:34.7),Small?26.1:33.1,Small?14.2:18.,Small?3.51:4.06);
        W->WriteArrayStart(TEXT("hosts"));
        for(int I=0;I<B.count;++I) W->WriteValue(B.stationFor(I));
        W->WriteArrayEnd();
        W->WriteArrayStart(TEXT("localPorts"));
        for(int I=0;I<B.count;++I) W->WriteValue(1+B.inputFor(I));
        W->WriteArrayEnd();
        W->WriteObjectEnd();
    }
    else if(!B.hasACStore() && (B.packs || B.paired()))
    {
        W->WriteObjectStart(TEXT("rig"));
        W->WriteValue(TEXT("primary"),Devices[B.unit]);
        W->WriteValue(TEXT("count"),B.packs);
        const TCHAR* Packs[]={TEXT("bp1600"),TEXT("bp2700"),TEXT("bp5000"),TEXT("ab2000l"),TEXT("hb4020s"),TEXT("stream5000"),TEXT("sxtb500"),TEXT("ab3000l"),TEXT("bp7000"),TEXT("ab3000x"),TEXT("venusdext"),TEXT("msa2")};
        static_assert(UE_ARRAY_COUNT(Packs)==solar::storagePackCount);
        if(B.packs) W->WriteValue(TEXT("pack"),Packs[B.pack]);
        if(B.paired())
        {
            // The comparison engine charges the first tower separately. Only
            // linked units, their packs and the shared accessory go here.
            int LinkCost=0;
            for(int I=0;I<Q.size;++I)
            {
                const auto& Row=Q.rows[I];
                if(Row.kind==Supply::Dock) LinkCost+=Row.cents;
                if(Row.kind==Supply::Device && Row.amount>1)
                    LinkCost+=Row.cents-Row.cents/Row.amount;
            }
            for(const auto& Order:Game.upgrade.history)
                if(Order.pair() || (Order.expansion() && Order.station>0)) LinkCost+=Order.dueCents;
            W->WriteValue(TEXT("linkCostCents"),LinkCost);
            W->WriteValue(TEXT("hub"),B.dock==0?TEXT("dock"):B.dock==1?TEXT("gateway"):TEXT("cable"));
            for(int S=1;S<B.stationCount();++S)
            {
                const int Head=B.stationUnit(S);
                W->WriteValue(S==1?TEXT("secondary"):TEXT("tertiary"),Devices[Head]);
                W->WriteValue(S==1?TEXT("secondaryCount"):TEXT("tertiaryCount"),B.stationPacks(S));
                if(B.stationPacks(S))
                    W->WriteValue(S==1?TEXT("secondaryPack"):TEXT("tertiaryPack"),Packs[B.stationPack(S)]);
                const TCHAR* Part=S==1?TEXT("second"):TEXT("third");
                const V P=B.unitAt(0.,B.stationOffset(S),13.);
                if(Head==2) Unit(Part,P,46.,26.25,25.4);
                else if(Head==4) Unit(Part,P,46.,33.85,30.5);
                else if(Head==16) Unit(Part,P,29.5,48.9,29.8);
                else Unit(Part,P,25.5,45.8,28.4);
            }
            if(B.dock!=2) Unit(TEXT("box"),B.unitAt(0.,B.stationOffset(1)*.5,33.5),33.,31.,12.);
            W->WriteArrayStart(TEXT("hosts"));
            for(int I=0;I<B.count;++I)W->WriteValue(B.stationFor(I));
            W->WriteArrayEnd();
            if(B.groupedPV())
            {
                W->WriteValue(TEXT("grouped"),true);
                W->WriteArrayStart(TEXT("localPorts"));
                for(int I=0;I<B.count;++I) W->WriteValue(1+B.inputFor(I));
                W->WriteArrayEnd();
            }
        }
        W->WriteObjectEnd();
    }
    W->WriteArrayStart(TEXT("fences"));
    if(B.fence())
    {
        W->WriteObjectStart(); Position({345.,0.,0.}); Size(1336.,171.,6.); W->WriteObjectEnd();
    }
    W->WriteArrayEnd();
    W->WriteArrayStart(TEXT("objects"));
    const auto Object=[&](const TCHAR* Kind,V Base,double Width,double Height,double Depth,int Variant=0,double Tilt=0.)
    {
        W->WriteObjectStart(); Position(Base); Size(Width,Height,Depth);
        W->WriteValue(TEXT("kind"),Kind); W->WriteValue(TEXT("variant"),Variant);
        W->WriteValue(TEXT("tilt"),Tilt); W->WriteObjectEnd();
    };
    if(B.homeStyle==2 && !B.wall() && !B.balcony())
        Object(TEXT("house"),{MainHouse.ridge(),B.twinY(),0.},2.*MainHouse.halfWidth,MainHouse.roofZ(MainHouse.ridge()),MainHouse.back-MainHouse.front);
    if(!B.emptyLot && !B.large())
    {
        if(B.tile()) Object(TEXT("chimney"),B.surface({Face::Roof,494.,524.}),89.,167.3,78.);
        if(B.site==Site::Flat)
        {
            Object(TEXT("chimney"),B.surface({Face::Roof,926.,237.}),105.,131.5,94.);
            Object(TEXT("skylight"),B.surface({Face::Roof,860.,-284.}),157.,41.,216.);
        }
    }
    for(int I=0;I<B.items;++I)
    {
        const auto& D=B.decor[I];
        const auto At=B.surface(D.at);
        const double Slope=B.inclination(D.at.face);
        const TCHAR* Kind=D.item==Item::Skylight?TEXT("skylight"):D.item==Item::Chimney?TEXT("chimney"):
            D.item==Item::House?TEXT("house"):D.item==Item::Fir?TEXT("fir"):TEXT("tree");
        Object(Kind,At,2.*D.width(),D.height(),2.*D.depth(),D.variant,D.item==Item::Skylight?Slope:0.);
    }
    W->WriteArrayEnd();
    const V Mains=B.homeOutlet();
    W->WriteObjectStart(TEXT("outlet")); Position(Mains); W->WriteObjectEnd();
    W->WriteArrayStart(TEXT("wires"));
    // Millimetre triples keep up to 40 routed leads within the offline URL budget.
    const auto WirePoint=[&](V P)
    {
        const auto S=Visual(P);
        W->WriteArrayStart();
        for(double N:{S.x,S.y,S.z}) W->WriteValue(FMath::RoundToInt(N*1000.));
        W->WriteArrayEnd();
    };
    for(int I=0;I<B.count;++I)
    {
        const auto Route=B.route(I);
        if(!Route.valid || Route.size<2) continue;
        W->WriteObjectStart(); W->WriteValue(TEXT("kind"),TEXT("dc")); W->WriteValue(TEXT("index"),I);
        const int Input=B.lines[I].port%4;
        const bool Shared=B.branchCount(Input)>1;
        const bool Owner=Shared && I==B.branchLead(Input);
        const auto Trunk=Owner?B.trunk(Input):Wire{};
        if(B.groupedPV()) W->WriteValue(TEXT("mppt"),Input+1);
        if(Shared && !Owner) W->WriteValue(TEXT("junction"),true);
        if(Owner) W->WriteValue(TEXT("trunkMetres"),Trunk.cm*.01);
        W->WriteValue(TEXT("metres"),(Route.cm+Trunk.cm)*.01);
        const int Next=routing::successor(B,B.lines[I].port);
        if(Next>=0) W->WriteValue(TEXT("toPanel"),Next);
        else if(B.solarbankMax()) W->WriteValue(TEXT("mppt"),1+B.inputFor(I));
        W->WriteArrayStart(TEXT("mm"));
        for(int J=0;J<Route.size;++J) WirePoint(Route.points[J]);
        if(Owner) for(int J=1;J<Trunk.size;++J) WirePoint(Trunk.points[J]);
        W->WriteArrayEnd(); W->WriteObjectEnd();
    }
    // SolarOrder.h prices the AC handoff by three straight legs, not a saved route.
    const auto Lead=B.acOrigin();
    W->WriteObjectStart(); W->WriteValue(TEXT("kind"),TEXT("ac")); W->WriteValue(TEXT("estimated"),true);
    if(B.solarbankMax()) W->WriteValue(TEXT("metres"),B.acDistance(B.outletAnchor())*.01);
    W->WriteArrayStart(TEXT("mm"));
    WirePoint(Lead); WirePoint({Mains.x,Lead.y,Lead.z}); WirePoint({Mains.x,Mains.y,Lead.z}); WirePoint(Mains);
    W->WriteArrayEnd(); W->WriteObjectEnd();
    W->WriteArrayEnd();
    W->WriteObjectEnd();
    W->WriteArrayStart(TEXT("panels"));
    for(int I=0;I<B.count;++I)
    {
        W->WriteObjectStart();
        W->WriteValue(TEXT("wp"),B.watts());
        W->WriteValue(TEXT("angle"),B.angle(I));
        W->WriteValue(TEXT("site"),Sites[int(B.panelSite(I))]);
        W->WriteValue(TEXT("tilt"),B.panelTilt(I));
        W->WriteValue(TEXT("model"),Models[B.panel]);
        if(B.optimized(I)) W->WriteValue(TEXT("tigo"),true);
        if(B.groupedPV()) W->WriteValue(TEXT("mppt"),1+B.lines[I].port%4);
        const auto C=B.center(I);
        W->WriteObjectStart(TEXT("surface"));
        W->WriteValue(TEXT("x"),-C.y*.01);
        W->WriteValue(TEXT("y"),C.z*.01);
        W->WriteValue(TEXT("z"),-C.x*.01);
        W->WriteValue(TEXT("yaw"),B.angle(I));
        W->WriteValue(TEXT("w"),B.panelWidth(I)*.01);
        W->WriteValue(TEXT("h"),B.panelHeight(I)*.01);
        W->WriteObjectEnd();
        W->WriteObjectEnd();
    }
    W->WriteArrayEnd();
    // Only explicitly placed obstructions participate. Spheres/boxes are
    // approximate shadows; decorative city scenery is not a site survey.
    W->WriteArrayStart(TEXT("objects"));
    for(int I=0;I<B.items;++I)
    {
        const auto& D=B.decor[I];
        const auto P=B.surface(D.at);
        W->WriteObjectStart();
        W->WriteValue(TEXT("x"),-P.y*.01);
        W->WriteValue(TEXT("y"),P.z*.01);
        W->WriteValue(TEXT("z"),-P.x*.01);
        W->WriteValue(TEXT("h"),D.height()*.01);
        W->WriteValue(TEXT("w"),D.width()*.02);
        W->WriteValue(TEXT("d"),D.depth()*.02);
        W->WriteValue(TEXT("tree"),D.item==Item::Maple || D.item==Item::Fir);
        if(D.item==Item::Fir) W->WriteValue(TEXT("fir"),true);
        if(D.item==Item::House) W->WriteValue(TEXT("eaves"),D.eavesHeight()*.01);
        if(D.item==Item::Skylight) W->WriteValue(TEXT("slope"),std::tan(B.inclination(D.at.face)*rad));
        W->WriteObjectEnd();
    }
    W->WriteArrayEnd();
    Life Initial;
    if(!Live.active) Initial.begin(B,Game.settledPolicy,2027,1,1,9.);
    const Life& L=Live.active?Live:Initial;
    W->WriteValue(TEXT("demand"),L.backgroundKWh());
    const auto& Car=L.ev.cfg;
    const TCHAR* Ways[]={TEXT("fixed"),TEXT("solar"),TEXT("reserve"),TEXT("cheap")};
    W->WriteObjectStart(TEXT("ev"));
    W->WriteValue(TEXT("mode"),Ways[int(Car.mode)]);
    W->WriteValue(TEXT("enabled"),Car.enabled);
    W->WriteValue(TEXT("capacity"),Car.capacity);
    W->WriteValue(TEXT("initial"),Car.initial);
    W->WriteValue(TEXT("target"),Car.target);
    W->WriteValue(TEXT("km"),Car.km);
    W->WriteValue(TEXT("consumption"),Car.consumption);
    W->WriteValue(TEXT("eff"),Car.eff);
    W->WriteValue(TEXT("days"),Car.days);
    W->WriteValue(TEXT("leave"),Car.leave);
    W->WriteValue(TEXT("back"),Car.back);
    W->WriteValue(TEXT("phases"),Car.phases);
    W->WriteValue(TEXT("limit"),Car.limit);
    W->WriteValue(TEXT("cheapFrom"),Car.cheapFrom);
    W->WriteValue(TEXT("cheapTo"),Car.cheapTo);
    W->WriteValue(TEXT("cheapRate"),Car.cheapRate);
    W->WriteObjectEnd();
    W->WriteArrayStart(TEXT("home"));
    for(int I=0;I<L.installed;++I)
    {
        const auto& A=L.apps[I];
        W->WriteObjectStart();
        W->WriteValue(TEXT("type"),FString(UTF8_TO_TCHAR(roomIds[A.kind])));
        W->WriteValue(TEXT("w"),A.watts);
        W->WriteValue(TEXT("from"),(60*A.start+A.startMinute)%1440);
        W->WriteValue(TEXT("to"),(60*A.end+A.endMinute)%1440);
        W->WriteValue(TEXT("on"),A.mode!=-1);
        W->WriteValue(TEXT("manual"),A.mode!=0);
        W->WriteValue(TEXT("level"),int(A.floor==Face::OG));
        W->WriteValue(TEXT("x"),A.x); W->WriteValue(TEXT("z"),A.y);
        W->WriteValue(TEXT("turn"),A.turn);
        W->WriteObjectEnd();
    }
    W->WriteArrayEnd();
    W->WriteObjectEnd();
    W->Close();
    return Payload;
}
}
void ASolarPawn::ExportTourProject()
{
    if(!Tour.IsValid()) return;
    const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT(".."));
    const FString Name=TEXT("Mini-Power-Solaranlage-Simulator-2027-Web.html");
    const FString Web=Root/Name;
    auto& Files=IFileManager::Get();
    FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Anlagen"));
    if(!Files.MakeDirectory(*Folder,true)){Message(TEXT("Anlagenordner ist nicht beschreibbar."));return;}
    const FString Id=FDateTime::Now().ToString(TEXT("Anlage-%Y%m%d-%H%M%S-%s"));
    FString Hash=TEXT("labor");
    {
        const FString Data=solarbench::Snapshot(Session,Life);
        FString Json=Folder/(Id+TEXT(".json"));
        if(Data.IsEmpty() || !FFileHelper::SaveStringToFile(Data,*Json,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        {Message(TEXT("Anlage konnte nicht gespeichert werden."));return;}
        const FTCHARToUTF8 Bytes(*Data);
        Hash+=TEXT("=")+FBase64::Encode(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length());
        UE_LOG(LogTemp,Display,TEXT("SolarLab saved %s"),*Json);
    }
    if(!Files.FileExists(*Web)){Message(TEXT("Testdatei fehlt. Bitte vollständigen Spielordner verwenden."));return;}
    FString Relative=Web;
    if(!FPaths::MakePathRelativeTo(Relative,*(Folder/TEXT(""))) || Relative.Contains(TEXT("'")) || Relative.Contains(TEXT("<")))
    {Message(TEXT("Testdatei separat öffnen."));return;}
    FString Page=TEXT("<!doctype html><meta charset=utf-8><title>Mini Power</title><script>location.replace('")+Relative+TEXT("#")+Hash+TEXT("')</script>");
    const FString StartFile=Folder/(Id+TEXT(".html"));
    if(!FFileHelper::SaveStringToFile(Page,*StartFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    {Message(TEXT("Test konnte nicht gestartet werden."));return;}
    UE_LOG(LogTemp,Display,TEXT("SolarLab QA snapshot %s"),*StartFile);
}
