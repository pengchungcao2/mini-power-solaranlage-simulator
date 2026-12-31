#pragma once
#include "UpgradeInput.inl"
#include "SolarBranchText.inl"
#include "SolarPVStatus.h"

void ASolarHUD::UpgradePanel(const ASolarPawn& Pawn)
{
    using namespace solarui;
    using namespace solarupgrade;
    const auto& G=Pawn.Session;
    if(G.acUpgrade()) return;
    const auto& B=G.cfg;
    const auto& U=G.upgrade;
    const Stage S=U.phase;
    // Overview of the ways to change the system, before any offer is open.
    if(Pawn.UpgradeGuide && S==Stage::Idle)
    {
#include "SolarUpgradeWaysPanel.inl"
        return;
    }
    const bool Shopping=S==Stage::Idle;
    const int N=Shopping?G.upgradeCount():0;
    const int I=std::clamp(int(Pawn.UpgradeChoice),0,std::max(0,N-1));
    const auto O=Shopping?G.upgradeOffer(I):U.offer;
    const auto Coral=rgb(0xff9f73);
    auto key=[&](solarfront::Rect R,const FString& Title,bool Primary=true)
    {
        if(R.h>43) {Chip(R.x,R.y,R.w,R.h,Title,Primary);return;}
        // Keep the entire cell clickable, even when it contains just one digit.
        const float Height=R.w<=80?24.f:21.f;
        const float Corner=FMath::Min(R.h*.36f,14.f);
        Round(R.x,R.y,R.w,R.h,Corner,Primary?Gold:Sub);
        Hover(R.x,R.y,R.w,R.h,Corner);
        Typeface(R.center(),R.mid()-Height*.5f,Title,Height,Primary?OnAccent:Snow,R.w-14,true,1);
    };
    if(Pawn.UpgradePlan==solar::movePanelScreen)
    {
#include "SolarPanelMoveUI.inl"
        return;
    }
    auto wh=[](int Wh) {return FString::Printf(TEXT("%d Wh"),Wh);};
    auto wp=[](int Watts) {return FString::Printf(TEXT("%d Wp"),Watts);};
    auto modules=[](int Count) {return FString::FromInt(Count)+(Count==1?TEXT(" Solarmodul"):TEXT(" Solarmodule"));};
    auto name=[](const solar::UpgradeOffer& Q)
    {
        if(Q.addPanel()) return FString(Modules[Q.panel]);
        if(Q.addAC()) return catalog::acTitle(Q);
        return Q.expansion()?FString(UTF8_TO_TCHAR(Q.packName())):FString(Units[Q.unit]);
    };
    auto device=[](int Index) {return FString::Printf(TEXT("Gerät %d"),Index+1);};
    auto model=[](int Id)
    {
        switch(Id)
        {
        case 2: return TEXT("Solarbank 3");
        case 4: return TEXT("Solarbank 4");
        case 7: return TEXT("STREAM Ultra");
        case 16: return TEXT("STREAM 5000");
        default: return Units[Id];
        }
    };
    auto shortName=[&](const solar::UpgradeOffer& Q)
    {
        if(Q.pair()) return FString(model(Q.unit));
        if(Q.pack==5) return FString(TEXT("STREAM Akku 5000"));
        return name(Q);
    };
    const bool Pair=O.pair(),Pack=O.expansion(),Bundle=O.newDock(),PV=O.addPanel(),ACOnly=O.addAC();
    const bool Planning=Shopping && PV && Pawn.UpgradePlan==1;
    const bool Quoted=Shopping && PV && Pawn.UpgradePlan==2;
    const bool Changing=Shopping && Pawn.UpgradePlan==placement::screen && G.replacement.active;
    const bool Multiple=PV && O.quantity>1;
    const bool Branches=PV && (O.y2 || O.y3);
    const int Added=O.newPacks();
    const auto SensorPrice=solar::meterprice::exchange(O);
    const FString Batteries=FString::Printf(TEXT("%d × "),Added)+catalog::packTitle(O.newPack());
    const FString YPairs=Branches?FString(TEXT("Y-Paare (+/−)   "))+solarbranch::pairs(O.y2,O.y3):FString();
    const FString Target=O.extendAC()?FString(catalog::rackTitle(O.acStore)):device(O.station);
    const FString Bridge=Pair?FString(UTF8_TO_TCHAR(O.dockName())):FString();
    const FString Before=PV?wp(O.panels*O.watts):wh(O.beforeWh);
    const FString After=PV?wp((O.panels+O.quantity)*O.watts):wh(O.afterWh);
    const FString Gain=PV?FString(TEXT("+"))+wp(O.quantity*O.watts):FString();
    const FString Mount=PV?FString::Printf(TEXT("%d × "),O.kits)+Mounts[int(O.site)]:FString();
    auto fittings=[&]()
    {
        if(O.stones) return Mount+FString::Printf(TEXT("  ·  %d Ballaststeine"),O.stones);
        if(O.straps) return Mount+FString::Printf(TEXT("  ·  %d Bänder"),O.straps);
        if(O.roofHooks) return Mount+FString::Printf(TEXT("  ·  %d Dachhaken"),O.roofHooks);
        return Mount;
    };
    auto right=[&](float Y,const FString& Title,const FString& Value,const FLinearColor& Tint,bool Total=false)
    {
        Label(1040,Y,Title,Total?22.f:19.f,Total?Snow:Soft,186);
        Typeface(1310,Y,Value,Total?24.f:20.f,Tint,164,true,1);
    };
    auto amount=[&](int Amount){return FString(TEXT("+"))+wh(Amount);};
    auto weights=[&]()
    {
        FString Weight=Num(O.grams*.001,1);
        if(Bundle) Weight=Weight+TEXT(" + ")+Num(O.dockGrams*.001,1);
        return Weight+TEXT(" kg");
    };
    // Keep the radio in the upper right and the animated installation clear.
    // Header after research/art/direction (screen s7): one round bar, the
    // title in the display face, the balance as a figure on the right.
    Round(30,33,1036,96,30,rgb(0x1e3c5a,.10f));
    Round(30,30,1036,94,28,Ink);
    if(Shopping || S==Stage::Done)
        key(backTo,S==Stage::Done?TEXT("Weiter einkaufen  ·  B"):
            Quoted?(Pawn.UpgradeConfirm?TEXT("Angebot  ·  Esc"):TEXT("Plan ändern  ·  Esc")):
            Changing?TEXT("Verwerfen   ·   Esc"):Planning || Pawn.UpgradeConfirm?TEXT("Zum Shop    ·    Esc"):TEXT("Zur Anlage    ·    Esc"),false);
    else Label(48,65,TEXT("Dauerbetrieb"),21,Mint,214);
    DrawFace(294,43,Local(Changing?TEXT("Standort wählen"):Planning?TEXT("Standort planen"):Quoted?TEXT("Angebot prüfen"):Shopping?TEXT("Optimieren"):S==Stage::Done?TEXT("Ausbau abgeschlossen"):
          S==Stage::Mail?TEXT("Neue E-Mail"):S<=Stage::Unpack?TEXT("Lieferung"):TEXT("Montage")),27,Snow,Shopping?253.f:480.f,false,3);
    Round(294,85,5,16,2.5f,Gold);
    Round(304,85,5,16,2.5f,Gold);
    Label(322,82,TEXT("Pausiert   ·   Montagelicht"),19,Mint,225);
    {
        const float RightEdge=1044.f;
        const FString Head=SolarShout(Local(TEXT("Guthaben")));
        FaceTracking=95;
        const float HeadWide=FMath::Min(200.f,FaceWidth(Head,13.5f,1));
        DrawFace(RightEdge-HeadWide,47,Head,13.5f,Soft,HeadWide,false,1);
        FaceTracking=0;
        const FString Amount=Local(Euros(G.balanceCents));
        FString Digits,Tail;
        if(solarui::splitReading(Amount,Digits,Tail))
        {
            const float TailWide=FaceWidth(Tail,17,1);
            const float DigitsWide=FMath::Min(196.f,FaceWidth(Digits,29,3));
            DrawFace(RightEdge-TailWide-6-DigitsWide,68,Digits,29,Mint,DigitsWide,false,3);
            DrawFace(RightEdge-TailWide,79,Tail,17,Soft,TailWide,false,1);
        }
        else Label(932,74,Amount,26,Mint,226,true);
    }
    Box(30,173,324,527,Ink);
    Box(1022,173,388,527,Ink);
    const bool ShowRack=(ACOnly || O.extendAC()) && O.acStoreOffset!=0;
    const auto RackLead=[&]() -> solar::aclead::Result
    {
        if(!ShowRack) return {};
        auto Preview=B;
        Preview.acStore=O.acStore;
        Preview.acStoreOffset=O.acStoreOffset;
        if(O.addAC() && !O.streamACUpgrade()) { Preview.pack=-1; Preview.packs=0; }
        if(Added) { Preview.pack=O.newPack(); Preview.packs+=Added; }
        return Preview.acStoreLead(Preview.outletAnchor(),solar::retrofit::owns15(G,true));
    }();
#include "SolarACLeadLabel.inl"
    if(Changing)
    {
#include "SolarReplacementMap.inl"
        return;
    }
    if(Shopping)
    {
        const int Capacity=N>0?G.panelLimit():0;
        const bool Fits=Capacity>0;
        const int MaxTotal=B.count+Capacity;
        const TCHAR* Reason=Capacity==8?TEXT("Maximal 8 Module pro Bestellung"):
              !U.ready?TEXT("PV-Ausbau nicht verfügbar"):
              B.park()?TEXT("Kein Zubau im Solarpark"):
              B.panelCountOn(G.panelSite())+Capacity>=solar::Build::sitePanelLimit(G.panelSite())?
                  (Fits?TEXT("Danach ist diese Fläche belegt."):TEXT("Alle PV-Plätze belegt")):
              MaxTotal>=solar::retrofit::panelCapacity(B) && (B.paired() || B.groupedPV())?
                  (Fits?TEXT("Dann ist das PV-Limit im Spiel erreicht."):TEXT("PV-Limit im Spiel erreicht")):
              MaxTotal>=solar::retrofit::panelCapacity(B)?(Fits?TEXT("Danach sind alle PV-Eingänge belegt."):TEXT("Alle PV-Eingänge belegt")):
              B.stringInverter() && (MaxTotal+1)*B.watts()>B.pvLimitW()?(Fits?TEXT("Danach ist die Leistungsgrenze erreicht."):TEXT("Leistungsgrenze erreicht")):
              Fits?TEXT("Danach fehlt ein weiterer Montageplatz."):TEXT("Kein passender PV-Platz");
        const auto ModulesNow=FString::FromInt(B.count)+(B.count==1?TEXT(" Modul  ·  "):TEXT(" Module  ·  "))+wp(B.count*B.watts());
        Label(684,46,ModulesNow,20,Snow,240,true);
        Label(684,82,Fits?(Capacity==1?FString(TEXT("PV-Montageplatz frei")):
              FString::Printf(TEXT("Bis zu %d weitere Module"),Capacity)):FString(Reason),17,Fits?Mint:Gold,240,true);
        const int Stations=B.stationCount();
        if(!Pawn.UpgradePlan && !Pawn.UpgradeConfirm)
        {
            const TCHAR* Headings[]={U.swapCatalog && !ACOnly?TEXT("Speicher tauschen"):
                solar::streamACHeads(B.acStore)?TEXT("Hauptgerät und Gateway"):solar::replaceableHMS(B.unit)?TEXT("Wechselrichter tauschen"):
                B.unit==16?TEXT("Hauptgerät und Gateway"):B.unit==2 || B.unit==4?TEXT("Hauptgerät und Dock"):
                TEXT("Hauptgerät und Verbund"),U.swapCatalog && ACOnly?TEXT("Speicher tauschen"):B.hasACStore()?TEXT("Zusatzakkus"):solar::replaceableHMS(B.unit) || B.dualHMS()?
                TEXT("AC-Speicher ergänzen"):TEXT("Zusatzakkus"),TEXT("PV-Module   ·   1 bis 8"),TEXT("Tigo   ·   Modul wählen")};
            bool Available[4]={false,false,false,true};
            for(int J=0;J<N;++J) Available[catalog::group(G.upgradeOffer(J))]=true;
            for(int K=0;K<4;++K)
            {
                const auto R=catalog::tab(K);
                if(Available[K]) key(R,Headings[K],N>0 && catalog::group(O)==K);
                else
                {
                    Box(R.x,R.y,R.w,R.h,Ink);
                    Label(R.center(),R.mid()-10.f,Headings[K],20,Soft,R.w-24,true);
                }
            }
        }
        auto option=[&](solarfront::Rect R,bool Enabled,const FString& Title,bool Selected=false)
        {
            if(Enabled) key(R,Title,Selected);
            else
            {
                Box(R.x,R.y,R.w,R.h,Panel);
                Label(R.center(),R.mid()-8,Title,16,Soft,R.w-12,true);
            }
        };
        auto quantity=[&]()
        {
            option(fewerPanels,O.quantity>1,TEXT("−"));
            option(morePanels,O.quantity<Capacity,TEXT("+"));
            Label(1216,256,modules(O.quantity)+TEXT("  ·  ")+Gain,22,Snow,228,true);
        };
        if(Planning)
        {
            const auto Site=G.panelSite();
            const int Slot=std::clamp(int(Pawn.UpgradePanelSlot),0,O.quantity-1);
            Label(46,189,TEXT("Montagefläche  ·  F"),23,Snow,292);
            Label(46,219,FString(TEXT("Bisher   ·   "))+Sites[int(B.site)],16,Soft,292);
            for(int Index=0;Index<int(solar::Site::Park);++Index)
            {
                const auto Place=solar::Site(Index);
                option(planSite(Place),G.panelSiteAvailable(Place),Sites[Index],Place==Site);
            }
            Box(46,391,292,1,Edge);
            Label(46,402,TEXT("Neue Module  ·  Tab"),20,Snow,292);
            for(int Index=0;Index<O.quantity;++Index)
                option(planSlot(Index),true,FString::FromInt(Index+1),Index==Slot);
            Label(46,542,TEXT("Gelb   ·   Aktuelles Modul"),17,Mint,292);
            Label(46,568,TEXT("Grün   ·   Weitere neue Module"),17,Mint,292);
            Label(46,598,TEXT("Modul wählen und auf die"),17,Soft,292);
            Label(46,622,TEXT("gewünschte Position klicken."),17,Soft,292);
            auto Preview=B;
            FString PanelInfo=name(O);
            if(solar::retrofit::panelPreview(Preview,O))
            {
                const int Index=O.panels+Slot;
                const auto Inputs=solar::pvplan::plan(Preview);
                if(!Preview.park()) PanelInfo=solarpvtext::Detail(Inputs,solarpvtext::Focus(Inputs,Index));
                const auto Anchor=Preview.panelAnchor(Index);
                Label(46,658,FString(Preview.panelVertical(Index)?TEXT("Z "):TEXT("X "))+Num(Anchor.u*.01,2)+
                    TEXT(" m   Y ")+Num(Anchor.v*.01,2)+TEXT(" m   ")+FString::FromInt(Preview.angle(Index))+TEXT("°"),16,Snow,292);
            }
            Label(1040,189,TEXT("Module platzieren"),24,Snow,352);
            Label(1040,219,PanelInfo,19,Mint,352);
            quantity();
            Label(1040,301,FString::Printf(TEXT("Modul %d   ·   Pfeile bewegen um 5 cm"),Slot+1),17,Snow,352);
            option(shiftUp,Site!=solar::Site::Balcony,TEXT("↑"));
            option(shiftDown,Site!=solar::Site::Balcony,TEXT("↓"));
            key(shiftLeft,TEXT("<"),false);
            key(shiftRight,TEXT(">"),false);
            const bool CanTurn=Site==solar::Site::Garden || Site==solar::Site::Flat;
            option(turnLeft,CanTurn,TEXT("−15° drehen"));
            option(turnRight,CanTurn,TEXT("+15° drehen"));
            key(alignPanels,TEXT("Alle ausrichten  ·  R"),false);
            Label(1040,547,Pawn.UpgradeError?FString(TEXT("Nicht möglich. Letzte Position bleibt.")):
                FString(Sites[int(Site)])+(Capacity==1?FString(TEXT("  ·  1 Modul möglich")):
                FString::Printf(TEXT("  ·  bis zu %d Module"),Capacity)),17,Pawn.UpgradeError?Coral:Mint,352);
            if(O.quantity==Capacity) Label(1040,576,Reason,16,Soft,352);
            key(action,TEXT("Angebot berechnen  ·  Enter"));
            return;
        }
        if(Quoted)
        {
            Label(46,189,TEXT("Montageplan"),24,Snow,292);
            Label(46,227,Sites[int(O.site)],19,Mint,292);
            Label(46,256,Mount,17,Snow,292);
            if(O.stones) Label(46,287,FString::Printf(TEXT("%d Ballaststeine"),O.stones),17,Soft,292);
            if(O.straps) Label(46,287,FString::Printf(TEXT("%d Haltebänder"),O.straps),17,Soft,292);
            if(O.site==solar::Site::Tile)
            {
                Label(46,287,FString::Printf(TEXT("%d Dachhaken   ·   %d Schienen"),O.roofHooks,O.rails),17,Soft,292);
                Label(46,314,FString::Printf(TEXT("%d Schienenverbinder"),O.railJoins),17,Soft,292);
                Label(46,341,FString::Printf(TEXT("%d Mittel- und %d Endklemmen"),O.midClamps,O.endClamps),17,Soft,292);
            }
            Box(46,377,292,1,Edge);
            Label(46,Branches?381.f:393.f,Branches?YPairs:FString(TEXT("DC-Kabel")),Branches?17.f:20.f,Snow,292);
            if(Branches)
            {
                FString Rates;
                if(O.y2) Rates=FString::Printf(TEXT("%d × "),O.y2)+Euros(solar::yPairCents(2));
                if(O.y2 && O.y3) Rates+=TEXT("   +   ");
                if(O.y3) Rates+=FString::Printf(TEXT("%d × "),O.y3)+Euros(solar::yPairCents(3));
                Label(46,401,Rates,16,Mint,292);
            }
            Label(46,420,FString(TEXT("Plus und Minus je   "))+Num(O.cableCm*.01,2)+TEXT(" m"),17,Mint,292);
            Label(46,444,FString(TEXT("Gesamtlänge   "))+Num(O.cableCm*.02,2)+TEXT(" m"),16,Soft,292);
            Box(46,466,292,1,Edge);
            Label(46,483,TEXT("Wechselrichter"),20,Snow,292);
            Label(46,517,Units[B.unit],17,Soft,292);
            Label(46,551,Branches?solarbranch::notice(O.y3>0):TEXT("Im Spiel ausreichend"),17,Branches?(O.y3?Coral:Gold):Mint,292);
            Label(46,586,FString::Printf(TEXT("Freie Modulplätze   ·   %d"),O.spareInputs),17,Snow,292);
            Label(46,617,FString(TEXT("PV-Reserve im Spiel   ·   "))+wp(O.spareWp),17,Snow,292);
            Label(46,648,FString(TEXT("AC-Limit   ·   "))+FString::FromInt(int(B.acLimitW()))+TEXT(" W"),16,Soft,292);
        }
        else
        {
        const bool Cable=B.paired() && B.dock==2;
        const int Focus=Pawn.UpgradeSpot;
        const bool ReviewOnly=Focus>=0 && Focus<Stations && (!Pack || O.station!=Focus);
        const bool Third=Stations==2 && !Cable && !B.dualHMS() && !B.maxDocked();
        const bool NeedsPV=Third && B.count<3;
        const bool NeedsSpace=Third && !NeedsPV && !B.stationFits(B.stationOffset(2));
        Label(46,189,TEXT("Deine Anlage"),23,Snow,163);
        Label(278,191,wh(int(B.storage())),20,Mint,120,true);
        if(Stations==1)
        {
            Label(46,225,Units[B.unit],18,Soft,292);
            if(!B.hasACStore() && B.packs>0 && B.pack>=0 && B.pack<solar::storagePackCount)
                Label(46,O.replacesStorage()?244.f:253.f,FString::Printf(TEXT("%d × "),B.packs)+UTF8_TO_TCHAR(solar::storagePacks[B.pack].name),17,Mint,292);
        }
        else for(int K=0;K<Stations;++K)
        {
            const float Y=220.f+23*K;
            const int Packs=B.stationPacks(K);
            const auto Tint=(Focus>=0?Focus==K:Pack && O.station==K)?Mint:Soft;
            Label(46,Y,device(K)+TEXT("  ·  ")+model(B.stationUnit(K)),19,Tint,Cable || B.dualHMS()?292.f:174.f);
            if(!Cable && !B.dualHMS())
            {
                const int Type=B.stationPack(K);
                const FString Extra=Packs && (Type==1 || Type==2)?
                    FString::Printf(TEXT("%d × "),Packs)+(Type==1?TEXT("BP2700"):TEXT("BP5000")):
                    Packs==1?FString(TEXT("1 Zusatzakku")):FString::Printf(TEXT("%d Zusatzakkus"),Packs);
                Label(280,Y,Extra,19,Tint,116,true);
            }
        }
        if(O.replacesStorage() && B.hasACStore())
            Label(46,266,FString(Pawn.UpgradeConfirm?TEXT(""):TEXT("Z   ·   "))+
                UTF8_TO_TCHAR(solar::meterchoice::name(O.meterProfile(),O.proposedMeter())),17,Mint,292);
        else if(B.hasACStore() && B.packs)
            Label(46,266,FString(catalog::rackTitle(B.acStore))+FString::Printf(TEXT("   ·   %d × "),B.packs+int(B.acStore==1))+
                catalog::packTitle(B.pack),17,Mint,292);
        else if(B.hasACStore()) Label(46,266,UTF8_TO_TCHAR(solar::acStores[B.acStore].name),17,Mint,292);
        else if(O.commissionsMeter()) Label(46,266,FString(Pawn.UpgradeConfirm?TEXT(""):TEXT("Z   ·   "))+
            UTF8_TO_TCHAR(solar::meterchoice::name(O.meterProfile(),O.proposedMeter())),17,Mint,292);
        const bool NoDock=(B.unit==2 || B.unit==4) && B.meterId==solar::meterchoice::Id::TrackerIR;
        const TCHAR* DockHint=B.unit==2?TEXT("EcoTracker IR: kein Power Dock"):TEXT("EcoTracker IR am Dock ungeprüft");
        Box(46,290,292,1,Edge);
        if(!N)
        {
            Label(46,306,NoDock?DockHint:TEXT("Keine passende Erweiterung"),19,Soft,292);
            Label(1040,193,TEXT("Anlage prüfen"),25,Snow,352);
            Label(1040,257,!U.ready?TEXT("Für den Ausbau fehlt eine gültige Rechnung."):
                  Cable?TEXT("Das Parallelkabel verbindet zwei Geräte."):
                  B.maxDocked()?TEXT("Simulation · Dock-Firmware prüfen"):
                  NeedsPV?TEXT("Gerät 3 benötigt ein drittes PV-Modul."):
                  NeedsSpace?TEXT("Für Gerät 3 fehlt der Platz."):
                  B.packs>0?TEXT("Alle Batterieplätze sind belegt."):
                  TEXT("Für diese Anlage ist kein Ausbau verfügbar."),18,Mint,352);
            if(B.paired()) Label(1040,302,UTF8_TO_TCHAR(solar::interconnects[B.dock].name),19,Soft,352);
            key(action,TEXT("Zurück zur Anlage"));
            return;
        }
        const auto RackCaption=FString(TEXT("AC "))+ACRoute(RackLead)+TEXT(" · ")+ACSummary(RackLead);
        Label(46,302,ShowRack?RackCaption:NoDock?DockHint:ACOnly?TEXT("AC-Speicher"):Cable?TEXT("2 Geräte am Parallelkabel"):
              B.maxDocked()?TEXT("2 Geräte am Power Dock"):
              NeedsPV?TEXT("Gerät 3 ab 3 PV-Modulen"):NeedsSpace?TEXT("Kein Platz für Gerät 3"):
              N==1 && Fits && B.packs>0?TEXT("Alle Batterieplätze sind belegt."):
              Stations==3?TEXT("3 von 3 Hauptgeräten"):
              TEXT("Passend zur Anlage"),17,Snow,222);
        Label(305,302,TEXT("↑  /  ↓"),16,Soft,66,true);
        for(int J=0,Row=0;J<N;++J)
        {
            const auto Q=G.upgradeOffer(J);
            if(Q.addAC()!=ACOnly) continue;
            const auto R=product(Row++);
            const bool Active=!ReviewOnly && J==I;
            Box(R.x,R.y,R.w,R.h,Active?Teal:Sub);
            if(!Pawn.UpgradeConfirm) Hover(R.x,R.y,R.w,R.h);
            const FString Title=Q.extendAC()?FString(catalog::rackTitle(Q.acStore))+TEXT("  ·  ")+catalog::packTitle(Q.pack):Q.addPanel()?modules(Q.quantity)+TEXT("  ·  gleicher Typ"):
                Q.pair() || Q.expansion()?device(Q.station)+TEXT("  ·  ")+shortName(Q):name(Q);
            Label(R.x+10,R.y+1,Title,18,Active?Mint:Snow,R.w-20);
            const FString Kind=Q.pair()?TEXT("Verbund  "):Q.expansion()?TEXT("Akku  "):TEXT("");
            Label(R.x+10,R.y+20,Q.addPanel()?FString(TEXT("+"))+wp(Q.quantity*Q.watts):Q.replacesStorage()?wh(Q.afterWh):Kind+amount(Q.afterWh-Q.beforeWh),17,Soft,152);
            Typeface(R.x+222,R.y+19,Q.addPanel()?FString(TEXT("Planen")):
                solar::meterprice::exchange(Q).open?Local(TEXT("Kosten offen")):Euros(Q.dueCents),
                     18,Q.addPanel() || canOrder(G,Q)?Snow:Coral,118,true,1);
        }
        if(ReviewOnly)
        {
            Label(1040,189,device(Focus)+TEXT("  ·  ")+model(B.stationUnit(Focus)),24,Snow,352);
            right(260,TEXT("Kapazität"),wh(B.stationWh(Focus)),Mint);
            right(297,TEXT("Zusatzakkus"),FString::FromInt(B.stationPacks(Focus)),Snow);
            Label(1040,368,TEXT("Hier passt kein weiterer Zusatzakku."),18,Mint,352);
            key(action,TEXT("Gesamtansicht  ·  Enter"),false);
            return;
        }
        if(PV)
        {
            Label(1040,189,TEXT("Solarmodule ergänzen"),25,Snow,352);
            Label(1040,219,name(O),20,Mint,352);
            quantity();
            Label(1040,296,Before+TEXT("   auf   ")+After,24,Snow,352);
            Box(1040,335,352,1,Edge);
            Label(1040,360,TEXT("1   Fläche und Position wählen"),19,Snow,352);
            Label(1040,402,TEXT("2   Halterung und Kabel berechnen"),19,Soft,352);
            Label(1040,444,TEXT("3   Wechselrichter und Preis prüfen"),19,Soft,352);
            Label(1040,542,FString(TEXT("Vorschlag   ·   "))+Sites[int(O.site)],17,Mint,352);
            if(O.quantity==Capacity) Label(1040,572,Reason,17,Mint,352);
            key(action,TEXT("Standort planen  ·  Enter"));
            return;
        }
        }
        if(!O.valid()) return;
        if(!PV && !Pawn.UpgradeConfirm)
        {
            const catalog::Packs Offers(G,O);
            if(Offers.limit>0)
            {
                Round(369,176,638,117,12,Ink);
                Label(385,192,Pack?Target+TEXT("   ·   Zusatzakkus"):Offers.choice?TEXT("Zusatzakkus   ·   Typ mit F"):
                    TEXT("Zusatzakkus zum Hauptgerät"),20,Snow,325);
                if(Offers.choice)
                {
                    for(int Id:{1,2}) key(catalog::model(Id),catalog::packTitle(Id),Offers.id==Id);
                }
                else Label(854,195,catalog::packTitle(Offers.id),19,Mint,272,true);
                Label(385,248,Added?FString::Printf(TEXT("+ %d Wh"),Added*solar::storagePacks[Offers.id].wh):
                    FString(TEXT("Ohne Zusatzakku")),22,Added?Mint:Soft,206);
                if(Offers.least>0) Label(catalog::amount(0).center(),250,TEXT("Stück"),19,Soft,58,true);
                for(int Count=Offers.least;Count<=Offers.limit;++Count)
                    key(catalog::amount(Count,Offers.limit),FString::FromInt(Count),Count==Added);
            }
        }
        const bool Buy=canOrder(G,O),Funds=O.dueCents<=G.balanceCents;
        Label(1040,189,Pawn.UpgradeConfirm?TEXT("Kauf bestätigen"):O.replacesStorage()?TEXT("Speicher tauschen"):ACOnly?TEXT("AC-Speicher ergänzen"):Pair?(Bundle?TEXT("Zweites Hauptgerät"):TEXT("Drittes Hauptgerät")):
              Pack?TEXT("Zusatzbatterie"):PV?TEXT("Solarmodule ergänzen"):TEXT("Wechselrichter tauschen"),25,Snow,352);
        Label(1040,PV?219.f:233.f,name(O),20,Mint,352);
        if(PV) Label(1216,256,modules(O.quantity)+TEXT("  ·  ")+Gain,22,Snow,228,true);
        else
        {
            const FString Detail=O.replacesStorage()?FString(TEXT("Ohne Anrechnung des Altgeräts")):
                ACOnly?FString(B.dualHMS()?TEXT("Beide Wechselrichter bleiben."):TEXT("Dein Wechselrichter bleibt.")):
                Pair?Target+(Bundle?TEXT("  +  "):TEXT("  am  "))+Bridge:
                Pack && Added>1?Target+TEXT("   ·   ")+Batteries:
                Pack?Target+FString::Printf(TEXT("  ·  Zusatzakku %d von %d"),B.stationPacks(O.station)+1,O.maxPacks):
                FString(TEXT("In Zahlung   "))+Units[O.from];
            const FString MeterExtra=SensorPrice.open?FString(TEXT("Smart Meter   ·   "))+Local(TEXT("Preis offen")):
                SensorPrice.separate()?FString(TEXT("Smart Meter   + "))+Euros(SensorPrice.separate()):Local(TEXT("inkl. Zähler"));
            const bool OutOfStock=SensorPrice.separate() && !solar::meterprice::retail(O.proposedMeter()).available;
            Label(1040,261,SensorPrice.open?Local(TEXT("Zählerpreis offen · Kosten unvollständig")):
                OutOfStock && !ACOnly?MeterExtra+TEXT("   ·   ")+Local(TEXT("Ausverkauft")):
                O.commissionsMeter() && Added?Detail+TEXT("   ·   ")+MeterExtra:Detail,
                17,SensorPrice.open || OutOfStock?Coral:Soft,352);
        }
        Label(1040,296,Before+TEXT("   auf   ")+After,24,Snow,352);
        Box(1040,335,352,1,Edge);
        const auto CableTitle=O.bought15()?(O.newRuns?TEXT("DC + AC 15 m"):TEXT("AC 15 m zusätzlich")):TEXT("Kabel zusätzlich");
        if(PV)
        {
            right(340,modules(O.quantity),Euros(O.panelCents),Snow);
            right(363,O.kits==1?TEXT("Montageset"):TEXT("Montagesets"),Euros(O.mountingCents),Snow);
            Label(1040,Branches?530.f:384.f,fittings(),16,Mint,352);
            right(Branches?384.f:405.f,TEXT("Kabel und Stecker"),Euros(O.cableCents-O.yCents),Snow);
            if(Branches) right(405,TEXT("Y-Paare (+ und −)"),Euros(O.yCents),Mint);
        }
        else if(ACOnly)
        {
            const auto& Store=solar::acStores[O.acStore];
            const bool SoldOut=SensorPrice.separate() && !solar::meterprice::retail(O.proposedMeter()).available;
            right(344,DisplayLanguage?TEXT("Batterieladung / Entladen"):TEXT("Laden / Entladen"),
                FString::Printf(TEXT("%d / %d W"),int(Store.acIn),int(Store.acOut)),Snow);
            if(O.streamACUpgrade())
            {
                right(371,name(O),Euros(O.priceCents-O.freightCents-O.packCents()),Snow);
                if(Added) right(398,Batteries,Euros(O.packCents()),Mint);
                else right(398,TEXT("Smart Meter"),Local(TEXT("vorhanden")),Mint);
            }
            else if(Added)
            {
                right(371,FString(catalog::rackTitle(O.acStore))+(O.bought15()?TEXT(" + 15 m"):TEXT("")),Euros(Store.cents+O.cableCents),Snow);
                right(398,Batteries,Euros(O.packCents()),Mint);
            }
            else
            {
                right(371,TEXT("Wirkungsgrad im Spiel"),Num(Store.roundTrip*100.,1)+TEXT(" %"),Mint);
                const FString Cost=SensorPrice.separate()?Euros(SensorPrice.separate()):Local(TEXT("inklusive"));
                right(398,TEXT("Smart Meter"),SensorPrice.open?Local(TEXT("Preis offen")):
                    SoldOut?Cost+TEXT(" · ")+Local(TEXT("Ausverkauft")):Cost,SensorPrice.open || SoldOut?Coral:Mint);
            }
        }
        else
        {
            const int BasePrice=O.priceCents-O.freightCents-O.dockCents-O.cableCents-(Pack?0:O.packCents())-(Added?0:SensorPrice.separate());
            right(O.includesMeter()?340.f:350.f,Pair?Target:Pack?Batteries:
                FString(O.includesMeter() && Added && !SensorPrice.open?TEXT("Mit Smart Meter"):TEXT("Gerätepreis")),Euros(BasePrice),Snow);
            if(Pair)
            {
                right(377,Bridge,Bundle?Euros(O.dockCents):FString(TEXT("vorhanden")),Bundle?Snow:Mint);
                if(Added) right(402,Batteries,Euros(O.packCents()),Mint);
                else if(O.from==4 && O.unit==solar::solarbankMaxUnit)
                    Label(1040,403,TEXT("Simulation · Dock-Firmware prüfen"),17,Mint,352);
            }
            else if(Pack)
            {
                right(382,TEXT("Mehr Kapazität"),amount(O.afterWh-O.beforeWh),Mint);
                if(O.cableCents) right(406,CableTitle,Euros(O.cableCents),Snow);
            }
            else if(O.creditCents) right(362,TEXT("Altgerät   ·   50 %"),Euros(-O.creditCents),Mint);
            if(O.includesMeter())
            {
                if(Added) right(384,Batteries,Euros(O.packCents()),Mint);
                else right(384,TEXT("Smart Meter"),SensorPrice.open?Local(TEXT("Preis offen")):
                    SensorPrice.separate()?Euros(SensorPrice.separate()):Local(TEXT("inklusive")),SensorPrice.open?Coral:Mint);
                right(406,CableTitle,Euros(O.cableCents),Snow);
            }
        }
        right(432,SensorPrice.open?TEXT("Zwischensumme"):TEXT("Zu zahlen"),Euros(O.dueCents),Mint,true);
        right(462,Funds?TEXT("Restguthaben"):TEXT("Es fehlen"),Euros(std::abs(G.balanceCents-O.dueCents)),Funds?Snow:Coral);
        Box(1040,492,352,1,Edge);
        const auto Charges=O.charges();
        const auto Shipping=Local(O.pallet()?TEXT("Spedition"):TEXT("Paketdienst"));
        if(Charges.vat)
            right(506,Shipping+TEXT(" ")+Euros(Charges.shipping)+TEXT(" · ")+Local(TEXT("MwSt.")),Euros(Charges.vat),Soft);
        else right(506,Shipping+TEXT(" · ")+Num((O.grams+O.dockGrams)*.001,1)+TEXT(" kg"),Euros(Charges.shipping),Soft);
        const bool Usable=ACOnly || O.extendAC()?G.acStoreFits(I,&Pawn.Life):!O.includesMeter() || G.replacementFits(I,&Pawn.Life);
        if(O.includesMeter())
        {
            const auto Place=O.relocated?O.targetFace:B.unitAnchor().face;
            auto Trial=B;
            Trial.unit=O.unit;
            Trial.pack=O.extraPack;
            Trial.packs=O.extraPacks;
            if(O.relocated) solar::retrofit::moveMount(Trial,{O.targetFace,O.targetU,O.targetV});
            const auto TrialLead=Trial.acLead(Trial.outletAnchor(),solar::retrofit::owns15(G));
            Label(1040,533,TrialLead.shortenCm() || TrialLead.state==solar::aclead::State::Unavailable?ACSummary(TrialLead):
                  !Usable?FString(B.sharedStore>=0?TEXT("Alter Standort nicht geeignet"):TEXT("Neuen Standort wählen")):
                  Pawn.UpgradeError?FString(TEXT("Keine Abbuchung. Standort prüfen.")):
                  FString(O.relocated?TEXT("Neuer Standort   ·   "):TEXT("Wie bisher   ·   "))+placement::title(Place),
                  17,Usable && !Pawn.UpgradeError?Mint:Coral,352);
        }
        if(Pawn.UpgradeConfirm)
        {
            key(pay,FString(TEXT("Bezahlen  ·  "))+Euros(O.dueCents)+TEXT("  ·  Enter"));
            key(action,TEXT("Abbrechen    ·    Esc"),false);
        }
        else
        {
            if(O.includesMeter())
            {
                if(B.sharedStore<0) key(placement::open,O.relocated?TEXT("Standort ändern   ·   P"):TEXT("Standort wählen   ·   P"),!Usable);
            }
            else if(Pawn.UpgradeError) Label(1040,552,TEXT("Anlage prüfen. Keine Abbuchung."),17,Coral,352);
            else if(ACOnly || O.extendAC()) Label(1040,552,RackLead.shortenCm()?ACSummary(RackLead):
                Usable?FString(TEXT("Die PV-Kabel bleiben angeschlossen.")):
                TEXT("Kein Platz neben dem Wechselrichter."),17,Usable?Mint:Coral,352);
            else if(PV) Label(1040,552,TEXT("Plan ändern  ·  Esc"),17,Soft,352);
            else Label(1040,552,Pair?TEXT("Gemeinsames Limit im Spiel   ·   800 W"):
                       TEXT("Das Hauptgerät bleibt montiert."),17,Soft,352);
            if(!Usable) Label(action.center(),action.mid()-10,RackLead.shortenCm()?TEXT("AC-Leitung zu kurz"):ACOnly || O.extendAC()?TEXT("Aufstellfläche fehlt"):TEXT("Alter Standort nicht geeignet"),18,Coral,340,true);
            else if(Buy) key(action,TEXT("Bestellung prüfen    ·    Enter"));
            else
            {
                Box(action.x,action.y,action.w,action.h,Sub);
                Label(action.center(),action.y+16,TEXT("Guthaben reicht nicht"),19,Coral,322,true);
            }
        }
        if(O.commissionsMeter() && !Pawn.UpgradeConfirm && meterPick.hit(HotX,HotY))
        {
            const float MeterLeft=369.f;
            const int MeterUnit=O.unit,MeterAC=O.acStore,MeterDock=-1;
            const auto MeterId=O.proposedMeter();
#include "SolarMeterInfo.inl"
        }
        return;
    }

    const bool Trade=O.includesMeter();
    const int Task=Pawn.UpgradeTask;
    const bool Walk=Trade && S==Stage::Isolate && !Task;
    const bool Moving=!Pawn.UpgradeError && (S==Stage::Delivery || Pawn.UpgradeT>0.);
    const int Links=O.connections();
    const TCHAR* Steps[]={TEXT(""),TEXT("Posteingang"),TEXT("Lieferung"),TEXT("Auspacken"),
        Walk?TEXT("Zum Montageort"):TEXT("Anlage sichern"),
        Trade && Task<=O.panels && S==Stage::Remove?TEXT("Alte Kabel lösen"):TEXT("Altgerät abnehmen"),
        ACOnly?(S==Stage::Place && Task?TEXT("Smart Meter einbauen"):TEXT("AC-Speicher aufstellen")):Pair?TEXT("Hauptgerät aufstellen"):
        Pack?(Added>1?TEXT("Batterien ergänzen"):TEXT("Batterie ergänzen")):PV?TEXT("Halterung und Module"):TEXT("Speicher aufstellen"),
        O.extendAC()?TEXT("AC-Stecker einstecken"):ACOnly?TEXT("AC-Kabel vorbereiten"):Pair?TEXT("Geräte koppeln"):
        Pack?(Added>1?TEXT("Batterien verbinden"):TEXT("Batterie verbinden")):PV?TEXT("Modul anschließen"):TEXT("Leitungen anschließen"),
        Trade || ACOnly?TEXT("Netzanschluss"):TEXT("Funktionstest"),TEXT("In Betrieb")};
    Label(46,191,FString::Printf(TEXT("Auftrag %d"),U.orders),25,Snow,175);
    if(PV) Label(281,194,Multiple?FString::Printf(TEXT("%d Module"),O.quantity):FString(TEXT("1 Modul")),20,Mint,114,true);
    else if(Pair || Pack) Label(281,194,Target,20,Mint,114,true);
    Label(46,236,Pack && Added>1?Batteries:name(O),18,Mint,292);
    Label(46,264,Bundle?Bridge:Before+TEXT("   auf   ")+After,17,Soft,292);
    Label(46,292,FString(TEXT("Bezahlt    "))+Euros(O.dueCents),17,Soft,292);
    Box(46,326,292,1,Edge);
    int Row=0;
    for(int J=int(Stage::Mail);J<=int(Stage::Done);++J)
    {
        if((Pack || Pair || PV || ACOnly) && J==int(Stage::Remove)) continue;
        const float Y=341.f+38*Row++;
        const bool Here=int(S)==J;
        const auto Tint=Here?Gold:int(S)>J?Mint:Soft;
        if(Here) Box(46,Y,292,33,Sub);
        Round(55,Y+12,9,9,4.5f,Tint);
        Label(76,Y+7,Steps[J],18,Tint,250);
    }

    if(S==Stage::Mail)
    {
        Round(1040,190,352,412,30,Sub);
        Round(1050,200,332,392,22,Panel);
        Round(1183,209,66,6,3,Ink);
        Label(1070,236,TEXT("Posteingang"),23,Snow,188);
        Round(1282,234,79,29,14,Gold);
        Label(1321,240,TEXT("1 neu"),16,OnAccent,68,true);
        Box(1070,282,292,1,Edge);
        Round(1070,306,9,9,4.5f,Mint);
        Label(1090,300,TEXT("Mini Power"),19,Mint,259);
        Label(1070,344,TEXT("Deine Bestellung ist unterwegs"),20,Snow,292);
        Label(1070,384,Pack && Added>1?Batteries:name(O),17,Soft,292);
        if(PV)
        {
            Label(1070,413,Mount,17,Soft,292);
            Label(1070,436,Branches?YPairs:FString(TEXT("Mit Kabeln und Steckern")),16,Soft,292);
        }
        else if(O.streamACUpgrade()) Label(1070,413,TEXT("Die PV-Kabel bleiben angeschlossen."),17,Soft,292);
        else if(ACOnly) Label(1070,413,TEXT("AC-Speicher mit Smart Meter"),17,Soft,292);
        else if(Bundle) Label(1070,413,Bridge,17,Soft,292);
        else if(O.extendAC()) Label(1070,413,UTF8_TO_TCHAR(solar::acStores[O.acStore].name),17,Soft,292);
        else if(Pack) Label(1070,413,FString(TEXT("Für "))+Target+TEXT("  ·  ")+model(O.unit),17,Soft,292);
        else if(Pair) Label(1070,413,Target+TEXT("  ·  Anschluss vorhanden"),17,Soft,292);
        else if(O.includesMeter())
        {
            Label(1070,413,O.relocated?FString(TEXT("Smart Meter   ·   "))+placement::title(O.targetFace):FString(TEXT("Mit Smart Meter")),17,Soft,292);
        }
        if(!Pack && Added) Label(1070,436,Batteries,16,Mint,292);
        Label(1070,463,O.pallet()?TEXT("Spedition mit Palette"):TEXT("Lieferung per Paketdienst"),18,Snow,292);
        Label(1070,505,FString(TEXT("Zahlung erhalten    "))+Euros(O.dueCents),17,Soft,292);
        Round(1165,569,102,5,2.5f,Soft);
        if(!Pawn.UpgradeError) key(action,TEXT("E-Mail öffnen    ·    Enter"));
    }
    else
    {
        Label(1040,193,Steps[int(S)],25,Snow,352);
        Label(1040,237,Pair?Bridge:
              Pack?Target+TEXT("  ·  ")+shortName(O):name(O),19,Mint,352);
        Box(1040,282,352,1,Edge);
        FString Title,Detail,Button;
        switch(S)
        {
        case Stage::Delivery:
            Title=O.pallet()?TEXT("Die Spedition kommt."):TEXT("Der Paketdienst kommt.");
            Detail=O.pallet()?TEXT("Die Palette wird abgeladen."):Bundle?TEXT("Beide Pakete werden zugestellt."):TEXT("Das Paket wird zugestellt.");
            break;
        case Stage::Unpack:
            Title=O.pallet()?TEXT("Die Palette ist da."):Bundle?TEXT("Beide Pakete sind da."):TEXT("Das Paket ist da.");
            Detail=Trade || ACOnly?FString(TEXT("Speicher und Smart Meter prüfen.")):PV?modules(O.quantity)+TEXT(" und Zubehör prüfen."):
                FString(Bundle?TEXT("Beide Komponenten auspacken."):TEXT("Verpackung öffnen und Inhalt prüfen."));
            Button=TEXT("Selbst auspacken");
            break;
        case Stage::Isolate:
            Title=TEXT("Umbau vorbereiten");
            Detail=TEXT("Die Anlage pausiert bis zum Test.");
            Button=TEXT("Anlage freischalten");
            break;
        case Stage::Remove:
            Title=Units[O.from];
            Detail=TEXT("Kabel und Module bleiben am Platz.");
            Button=TEXT("Wechselrichter abnehmen");
            break;
        case Stage::Place:
            if(ACOnly)
            {
                Title=Task?TEXT("Zählerschrank"):TEXT("Separater AC-Speicher");
                Detail=Task?FString(UTF8_TO_TCHAR(solar::meterchoice::name(O.meterProfile(),O.proposedMeter()))):
                    FString(TEXT("Der Wechselrichter bleibt montiert."));
                Button=Task?TEXT("Zähler einbauen lassen"):TEXT("Speicher aufstellen");
                break;
            }
            if(PV)
            {
                Title=modules(O.quantity)+TEXT(" montieren");
                Detail=fittings();
                Button=TEXT("Montage bestätigen");
                break;
            }
            Title=Pair?Target+TEXT(" aufstellen"):Pack?FString(TEXT("Unter "))+Target:
                FString(O.relocated?TEXT("Am neuen Standort"):TEXT("Am bisherigen Standort"));
            Detail=Added?Batteries:name(O);
            Button=Pair?TEXT("Hauptgerät aufstellen"):Pack?(Added>1?TEXT("Batterien einsetzen"):TEXT("Zusatzbatterie einsetzen")):TEXT("Speicher aufstellen");
            break;
        case Stage::Reconnect:
            if(ACOnly || O.extendAC())
            {
                Title=TEXT("Eigener AC-Anschluss");
                Detail=TEXT("Die PV-Kabel bleiben angeschlossen.");
                Button=TEXT("AC-Kabel am Speicher anschließen");
                break;
            }
            if(PV)
            {
                if(Branches)
                {
                    auto Preview=B;
                    const bool Valid=solar::retrofit::panelPreview(Preview,O);
                    const int Channel=Valid?solar::routing::channel(Preview,O.panelLinePort(U.links)):-1;
                    const int Ways=Preview.branchCount(Channel);
                    if(Ways>1)
                    {
                        Title=FString::Printf(TEXT("PV %d   ·   Y-Stecker %d auf 1"),Channel+1,Ways);
                        Detail=FString::Printf(TEXT("Modul %d   ·   Y-Paar (+/−) am Feld"),O.panels+U.links+1);
                        Button=Ways>2?TEXT("Anschluss simulieren"):TEXT("Mit Y-Paar verbinden");
                        break;
                    }
                }
                Title=device(O.panelStation(U.links))+(B.stringInverter()?TEXT("  ·  String "):TEXT("  ·  Eingang "))+FString::FromInt(O.panelPort(U.links)+1);
                Detail=FString::Printf(TEXT("Neue Leitung für Modul %d"),O.panels+U.links+1);
                Button=TEXT("Modul anschließen");
                break;
            }
            Title=Pair?device(Bundle?U.links:O.station)+TEXT(" koppeln"):
                Pack?FString(TEXT("Batterieverbindung")):FString::Printf(TEXT("Modul %d von %d"),U.links+1,Links);
            Detail=Pair?FString(Units[Bundle && !U.links?O.from:O.unit]):Pack?FString(Added>1?TEXT("Zusatzakkus mit "):TEXT("Zusatzakku mit "))+Target+TEXT(" verbinden"):
                FString::Printf(TEXT("Vorhandene Leitung   ·   Eingang %d"),G.cfg.lines[U.links].port+1);
            Button=Pair?TEXT("Gerät koppeln"):Pack?(Added>1?TEXT("Batterien verbinden"):TEXT("Batterie verbinden")):TEXT("Leitung anschließen");
            break;
        case Stage::Test:
            Title=TEXT("Alle Verbindungen hergestellt");
            Detail=O.includesMeter()?TEXT("Fachkraft richtet den Smart Meter ein."):
                PV?TEXT("PV-Leistung und Anschlüsse prüfen."):TEXT("Kapazität und Anschlüsse prüfen.");
            Button=TEXT("Funktionstest starten");
            break;
        case Stage::Done:
            Title=TEXT("Test bestanden");
            Detail=ACOnly?FString(TEXT("AC-Speicher und Smart Meter aktiv.")):PV?FString::Printf(TEXT("%d Solarmodule in Betrieb"),B.count):
                FString(B.paired()?TEXT("Zurück, dann L für den Vergleich."):TEXT("Der Speicher ist betriebsbereit."));
            Button=TEXT("Zurück zur Anlage");
            break;
        default: break;
        }
        if(Trade){
            const auto Place=O.relocated && S>=Stage::Place?O.targetFace:B.unitAnchor().face;
            const TCHAR* Point=placement::title(Place);
            if(S==Stage::Delivery) Detail=TEXT("Der Fahrer liefert nur das Paket.");
            if(S==Stage::Unpack){
                Title=TEXT("Die Lieferung ist da.");
                Detail=TEXT("Öffne die Kiste und prüfe den Inhalt.");
                Button=TEXT("Selbst auspacken");
            }
            if(Walk){
                Title=FString(TEXT("Dein Ziel   ·   "))+Point;
                Detail=TEXT("W halten oder den Weg starten.");
                Button=TEXT("Zum Gerät gehen");
            }
            if(S==Stage::Remove && !Task){
                Title=TEXT("Alte Netzleitung");
                Detail=TEXT("Die Anlage ist abgeschaltet.");
                Button=TEXT("AC-Kabel abziehen");
            }else if(S==Stage::Remove && Task<=O.panels){
                Title=FString::Printf(TEXT("PV-Kabel   %d / %d"),Task,O.panels);
                Detail=FString::Printf(TEXT("Modul %d   ·   Eingang %d"),Task,B.lines[Task-1].port+1);
                Button=TEXT("Steckerpaar lösen");
            }else if(S==Stage::Remove){
                Detail=TEXT("Alle alten Leitungen sind ab.");
                Button=TEXT("Altgerät abnehmen");
            }
            if(S==Stage::Place && !Task){
                Title=FString(TEXT("Montage   ·   "))+Point;
                Button=TEXT("Speicher montieren");
            }else if(S==Stage::Place && Task==1){
                Title=TEXT("Smart Meter");
                Detail=UTF8_TO_TCHAR(solar::meterchoice::name(O.meterProfile(),O.proposedMeter()));
                Button=TEXT("Zähler einsetzen");
            }else if(S==Stage::Place){
                Title=O.relocated?TEXT("Kabelweg anpassen"):TEXT("Neue Kabel");
                Detail=O.relocated?FString(TEXT("Zum Speicher   ·   "))+Point:FString(TEXT("Vom Modulfeld zum Speicher."));
                Button=TEXT("Leitungen verlegen");
            }
            if(S==Stage::Reconnect)
                Detail=FString::Printf(TEXT("PV-Kabel   ·   Eingang %d"),B.lines[U.links].port+1);
            if(S>=Stage::Isolate && S<Stage::Done)
                Label(1040,550,Walk?TEXT("W loslassen zum Anhalten"):TEXT("E oder Enter für diesen Schritt"),17,Mint,352);
        }
        if(Pair && S==Stage::Reconnect && !Moving && !Pawn.UpgradeError)
            Label(1040,550,TEXT("Stecker anklicken oder E drücken."),17,Mint,352);
        if(S==Stage::Delivery && O.valid() && solartruck::UpgradeLanding(B,O).pickup)
        {
            Title=TEXT("Zufahrt blockiert");
            Detail=TEXT("Übergabe am Abholplatz");
        }
        Label(1040,314,Title,22,Snow,352);
        Label(1040,356,Detail,18,Soft,352);
        if(Added && S!=Stage::Place && S!=Stage::Done)
            Label(1040,382,Batteries,17,Mint,352);
        if(PV && (S==Stage::Unpack || S==Stage::Place))
        {
            if(S==Stage::Unpack)
                Label(1040,381,Mount,16,Mint,352);
            else if(O.rails || O.midClamps || O.endClamps)
                Label(1040,381,FString::Printf(TEXT("%d Schienen  ·  %d Mittel- und %d Endklemmen"),
                    O.rails,O.midClamps,O.endClamps),16,Mint,352);
            if(O.rails || O.midClamps || O.endClamps || O.railJoins)
            {
                const FString Parts=S==Stage::Unpack?
                    FString::Printf(TEXT("%d Schienen  ·  %d Verbinder  ·  %d Dachhaken"),O.rails,O.railJoins,O.roofHooks):
                    FString::Printf(TEXT("Schienenverbinder  ·  %d"),O.railJoins);
                Label(1040,530,Parts,16,Soft,352);
            }
        }
        if(Branches && S==Stage::Unpack) Label(1040,558,YPairs,16,Mint,352);
        if(Branches && S>=Stage::Reconnect)
        {
            Label(1040,530,solarbranch::notice(O.y3>0),17,O.y3?Coral:Gold,352);
            if(S==Stage::Done) Label(1040,560,solarbranch::inputs(B),16,Snow,352);
        }
        if(S==Stage::Reconnect)
            right(410,TEXT("Verbunden"),FString::Printf(TEXT("%d / %d"),U.links,Links),Mint);
        else if(S==Stage::Delivery || S==Stage::Unpack)
            right(410,Bundle?TEXT("Gewicht je Teil · ca."):TEXT("Gewicht · ca."),weights(),Snow);
        else right(410,TEXT("Vorher"),Before,Soft);
        right(450,S==Stage::Done?TEXT("Installiert"):TEXT("Nach dem Ausbau"),After,Mint);
        if(S==Stage::Done && PV) right(490,TEXT("Mehr Nennleistung"),Gain,Snow);
        else if(S==Stage::Done) right(490,TEXT("Ladestand"),wh(int(Pawn.Life.stored)),Snow);
        else Label(1040,494,TEXT("Spielablauf · keine Montageanleitung"),16,Soft,352);
        if(Moving)
        {
            if(S==Stage::Delivery) key(skipTransport,Local(TEXT("Lieferung überspringen"))+TEXT("   ·   ")+Local(TEXT("Leertaste")));
            const float Fraction=float(std::clamp(Pawn.UpgradeT,0.,1.));
            // A click leaves the pointer on the action below. Keep the
            // readout above that target throughout delivery and assembly.
            Label(1040,590,Walk?TEXT("Zum Gerät"):TEXT("Fortschritt"),20,Snow,235);
            Label(1344,586,Num(100.*Fraction,0)+TEXT(" %"),26,Mint,96,true);
            Box(1040,616,352,9,Sub);
            if(Fraction>.001f) Box(1040,616,352*Fraction,9,Mint);
        }
        else if(!Pawn.UpgradeError) key(action,Button+TEXT("    ·    Enter"));
    }
    if(Pawn.UpgradeError) key(action,TEXT("Schritt prüfen und wiederholen"),false);
}
