        const auto& R=L.room;
        const auto Floor=Pawn.FloorUp?solar::Face::OG:solar::Face::EG;
        const auto& Card=solarhome::card;
        const auto& Add=solarhome::add;
        const auto& Inspect=solarhome::inspect;
        const auto Level=solarhome::floorButton(R.browsing);
        const auto& Move=solarhome::moveDevice;
        const auto& Other=solarhome::other;
        const auto& Prev=solarhome::previous;
        const auto& Next=solarhome::next;
        const auto& Rotate=solarhome::rotate;
        const auto Coral=rgb(0xff9f73);
        auto Key=[&](solarfront::Rect Place,const FString& Title,bool Main=false,bool Active=false)
        { Chip(Place.x,Place.y,Place.w,Place.h,Title,Main,Active); };
        const bool Both=solar::twoStoreys(B);
        const TCHAR* RoomViews[]={TEXT("3D-Ansicht"),TEXT("2D-Ansicht"),TEXT("Bauplan")};
        if(!R.editWatts)
            for(int TabId=0;TabId<3;++TabId)
                Key(solarfront::roomView(TabId),RoomViews[TabId],false,TabId==Pawn.RoomMap);
        const bool MainFloor=Floor==solar::livingFloor(B);
        auto RoomName=[&](double X,double Y)->const TCHAR*
        {
            if(B.design.custom) return Pawn.FloorUp?TEXT("Obergeschoss"):TEXT("Erdgeschoss");
            if(X<solar::apartment::spine) return Y<0.?TEXT("Esszimmer"):TEXT("Wohnzimmer");
            return (Y<0.)==MainFloor?TEXT("Schlafzimmer"):TEXT("Arbeitszimmer");
        };
        if(Both && !R.editWatts) Key(Level,Pawn.FloorUp?TEXT("F    OG   ·   zum Erdgeschoss"):TEXT("F    EG   ·   nach oben"));
        else
        {
            Box(Level.x,Level.y,Level.w,Level.h,Ink);
            Label(Level.center(),Level.y+12,B.style()==4?TEXT("Wohnung · 2. OG"):
                  Pawn.FloorUp?TEXT("Obergeschoss"):TEXT("Erdgeschoss"),18,Soft,239,true);
        }
        if(R.browsing)
        {
            if(R.furnitureTab)
            {
                for(int Group=0;Group<solar::furniturePages;++Group)
                    Key(solarhome::furnitureSection(Group),solar::houseui::furnitureSections[Group],false,Group==R.furniturePage);
            }
            else for(int Group=0;Group<solar::roomPages;++Group)
                Key(solarhome::category(Group),solarhome::categories[Group],false,Group==R.group);
        }
        else if(!R.placing() && !R.editWatts)
        {
            if(L.items()<solar::roomObjects) Key(Add,TEXT("+    Geräte und Möbel"),true);
            else
            {
                Box(Add.x,Add.y,Add.w,Add.h,Ink);
                Label(Add.center(),Add.y+12,TEXT("Alle Plätze belegt"),18,Soft,245,true);
            }
            if(!Pawn.RoomMap)
            {
                if(R.selected>=0) Key(Inspect,R.zoom?TEXT("V    Raumansicht"):TEXT("V    Nahansicht"),false,R.zoom);
                Key(solarhome::orbitLeft,TEXT("<"));
                Key(solarhome::orbitReset,TEXT("Ansicht zentrieren"));
                Key(solarhome::orbitRight,TEXT(">"));
            }
            Box(30,672,275,29,Ink);
            Label(167,677,TEXT("Tab   auswählen    ·    1–6   Modus"),16,Soft,249,true);
        }
        if(Pawn.RoomMap)
        {
            const auto Place=solarfront::roomDrawing;
            FloorView(B,&L,Floor,Pawn.RoomMap==2,Place.x,Place.y,Place.w,Place.h);
        }
        else if(auto* PC=GetOwningPlayerController();PC && !R.zoom && !R.editWatts && !R.browsing)
        {
            // The wireframe follows the mouse without rebuilding room meshes.
            // A heavier edge marks the front of the device.
            if(R.placing())
            {
                const auto& D=R.preview;
                const auto Origin=D.base(B);
                const auto Tint=L.fits(B)?Mint:Coral;
                const auto Forward=D.front()*(D.model().depth*.5);
                const auto Side=solar::V{-D.front().y,D.front().x,0.}*(D.model().width*.5);
                const solar::V Corners[]={Origin+Forward+Side,Origin+Forward-Side,Origin-Forward-Side,Origin-Forward+Side};
                auto EdgeLine=[&](solar::V A,solar::V Z,float Thickness)
                {
                    FVector2D P,Q;
                    if(!solarhome::project(PC,A,P) || !solarhome::project(PC,Z,Q)) return;
                    Line(float(P.X),float(P.Y),float(Q.X),float(Q.Y),Thickness+2,OnAccent);
                    Line(float(P.X),float(P.Y),float(Q.X),float(Q.Y),Thickness,Tint);
                };
                const solar::V Up{0.,0.,D.model().height};
                for(int I=0;I<4;++I)
                {
                    const auto A=Corners[I],Z=Corners[(I+1)%4];
                    EdgeLine(A,Z,I==0?4.f:2.f);
                    EdgeLine(A+Up,Z+Up,1.5f);
                    EdgeLine(A,A+Up,1.2f);
                }
            }
            else
            {
                const auto Targets=solarhome::markers(PC,B,L,Floor);
                // Floor labels follow the room under rotation. Selectable
                // devices take priority on a crowded floor.
                FVector2D PlacedLabels[4];
                int LabelCount=0;
                if(!B.design.custom) for(double U:{419.,871.}) for(double V:{-275.,275.})
                {
                    for(double Offset:{0.,-106.,99.})
                    {
                        FVector2D At;
                        if(!solarhome::project(PC,B.surface({Floor,B.house().front+U+Offset,V}),At) ||
                           At.X<378. || At.X>1036. || At.Y<174. || At.Y>645.) continue;
                        bool Clear=true;
                        for(const auto& P:Targets)
                            if(P.visible && std::abs(At.X-P.x)<86. && std::abs(At.Y-P.y)<36.) { Clear=false; break; }
                        for(int J=0;J<LabelCount;++J)
                            if(std::abs(At.X-PlacedLabels[J].X)<130. && std::abs(At.Y-PlacedLabels[J].Y)<32.) Clear=false;
                        if(!Clear) continue;
                        PlacedLabels[LabelCount++]=At;
                        Round(float(At.X)-62.f,float(At.Y)-13.f,124,26,8,Ink);
                        Label(float(At.X),float(At.Y)-9.f,RoomName(U,V),16,Snow,113,true);
                        break;
                    }
                }
                for(const auto& P:Targets) if(P.visible && std::hypot(P.x-P.fromX,P.y-P.fromY)>17.)
                    Line(float(P.fromX),float(P.fromY),float(P.x),float(P.y),1.6f,Snow);
                for(int I=0;I<L.items();++I)
                {
                    const auto& D=L.apps[I];
                    const auto& P=Targets[I];
                    if(!P.visible) continue;
                    const float X=float(P.x),Y=float(P.y);
                    const bool Active=R.selected==I;
                    const auto Light=L.powered(I)?Mint:L.on(I)?Coral:Sub;
                    Round(X-16,Y-16,32,32,16,Active?Gold:Ink);
                    Round(X-13,Y-13,26,26,13,Light);
                    Hover(X-13,Y-13,26,26,13);
                    Label(X,Y-9,D.furniture()?FString::Printf(TEXT("M%d"),I+1-L.installed):FString::FromInt(I+1),
                          D.furniture()?14.f:17.f,L.on(I)?OnAccent:Snow,23,true);
                }
            }
        }

        Box(Card.x,Card.y,Card.w,Card.h,Ink);
        if(R.browsing)
        {
            Key(solarhome::appliances,FString::Printf(TEXT("Geräte (%d)"),solar::poweredKinds),false,!R.furnitureTab);
            Key(solarhome::furniture,FString::Printf(TEXT("Möbel (%d)"),solar::furnitureKinds),false,R.furnitureTab);
            const int Rows=R.furnitureTab?solar::furnitureRows:solar::roomRows;
            const int Section=R.furnitureTab?FMath::Clamp(R.furniturePage,0,solar::furniturePages-1):R.group;
            if(!L.canAdd(R.furnitureTab))
                Label(Card.center(),280,TEXT("Alle Plätze belegt"),19,Soft,256,true);
            else for(int Row=0;Row<Rows;++Row)
            {
                const int K=solar::roomKindAt(Section,Row,R.furnitureTab);
                if(K<0) continue;
                const auto Slot=solarhome::choose(Row);
                const auto& Model=solar::catalogue[K];
                Box(Slot.x,Slot.y,Slot.w,Slot.h,Sub);
                Hover(Slot.x,Slot.y,Slot.w,Slot.h);
                Label(Slot.x+11,Slot.y+9,solarhome::names[K],17,Snow,R.furnitureTab?124.f:152.f);
                if(R.furnitureTab)
                    Label(Slot.x+199,Slot.y+9,FString::Printf(TEXT("%.0f × %.0f cm"),Model.width,Model.depth),16,Mint,114,true);
                else Label(Slot.x+211,Slot.y+9,FString::Printf(TEXT("%d W"),Model.watts),17,Mint,82,true);
            }
            Key(Other,TEXT("Zurück"));
            if(R.furnitureTab)
            {
                Key(solarhome::furniturePrev,TEXT("<"));
                Key(solarhome::furnitureNext,TEXT(">"));
                Label(Card.center(),520,FString::Printf(TEXT("%s   %d/%d"),solar::houseui::furnitureSections[Section],
                    Section+1,solar::furniturePages),17,Mint,164,true);
                Label(Card.center(),680,FString::Printf(TEXT("%d / %d Möbel aufgestellt"),
                    L.furnishings,solar::furnitureCapacity),15,Soft,260,true);
            }
            if(!R.furnitureTab) Label(Card.center(),680,FString::Printf(TEXT("Ø im Betrieb   ·   %d/%d aufgestellt"),
                L.installed,solar::roomCapacity),14,Soft,260,true);
        }
        else if(R.editWatts && R.selected>=0 && R.selected<L.installed)
        {
            const auto& A=L.apps[R.selected];
            const bool Valid=R.draftWatts>0 && R.draftWatts<=solar::maxDeviceWatts;
            Label(1130,193,solarhome::names[A.kind],23,Snow,262);
            Label(1130,229,TEXT("Mittlere Leistung im Betrieb"),17,Soft,262);
            Box(1130,258,262,56,R.replaceWatts?Teal:Panel);
            Label(Card.center(),267,FString::Printf(TEXT("%d W"),R.draftWatts),30,Valid?Snow:Coral,248,true);
            for(int K=0;K<12;++K)
            {
                const auto Caption=K==9?FString(TEXT("Löschen")):K==11?FString(TEXT("Vorgabe")):
                    FString::FromInt(solarhome::keyValue(K));
                Key(solarhome::keypad(K),Caption);
            }
            Label(Card.center(),548,FString::Printf(TEXT("1–%d W   ·   Vorgabe %d W"),solar::maxDeviceWatts,
                A.model().watts),16,Valid?Soft:Coral,260,true);
            if(Valid) Key(Move,TEXT("Übernehmen"),true);
            Key(Other,TEXT("Abbrechen"));
        }
        else if(R.placing())
        {
            const auto& D=R.preview;
            const bool Clear=L.fits(B);
            Label(1130,198,R.slot<L.items()?TEXT("VERSCHIEBEN"):TEXT("HINZUFÜGEN"),16,Mint,260);
            Label(1130,236,solarhome::names[D.kind],26,Snow,260);
            Label(1130,282,D.furniture()?FString::Printf(TEXT("%.0f × %.0f cm"),D.dy()*2.,D.dx()*2.):
                  FString::Printf(TEXT("%.0f × %.0f cm   ·   %d W"),D.dy()*2.,D.dx()*2.,D.watts),18,Soft,260);
            Label(1130,329,Clear?FString(RoomName(D.x,D.y))+TEXT(" · frei"):FString(TEXT("Hier ist kein Platz")),21,Clear?Mint:Coral,260);
            Key(Rotate,TEXT("R    Drehen"));
            Label(1130,454,TEXT("Freie Fläche anklicken oder"),17,Snow,260);
            Label(1130,479,TEXT("mit Pfeiltasten verschieben."),17,Snow,260);
            Label(1130,519,TEXT("Dicke Linie = Vorderseite"),16,Soft,260);
            if(Clear) Key(Move,TEXT("E    Hier aufstellen"),true);
            else
            {
                Box(Move.x,Move.y,Move.w,Move.h,Sub);
                Label(Move.center(),Move.y+13,TEXT("Anderen Platz wählen"),17,Soft,237,true);
            }
            Key(Other,TEXT("Abbrechen"));
        }
        else
        {
            for(const auto Place:{Prev,Next})
            {
                Box(Place.x,Place.y,Place.w,Place.h,Sub);
                Hover(Place.x,Place.y,Place.w,Place.h);
                Arrow(Place.center(),Place.mid(),6,Snow,Place.x==Prev.x);
            }
            const int I=R.selected;
            if(I<0)
            {
                Label(Card.center(),199,TEXT("Etage wechseln"),17,Soft,173,true);
                Label(Card.center(),300,TEXT("Noch keine Auswahl"),23,Snow,263,true);
                Label(Card.center(),354,TEXT("Einrichtung hinzufügen"),17,Soft,263,true);
                Label(Card.center(),381,TEXT("oder das Stockwerk wechseln."),17,Soft,263,true);
            }
            else if(I>=L.installed)
            {
                const auto& A=L.apps[I];
                Label(Card.center(),199,FString::Printf(TEXT("Möbel %d / %d   ·   %s"),I+1-L.installed,L.furnishings,Pawn.FloorUp?TEXT("OG"):TEXT("EG")),17,Soft,170,true);
                Label(1130,241,solarhome::names[A.kind],25,Snow,260);
                Label(1130,282,FString::Printf(TEXT("%.0f × %.0f × %.0f cm"),A.dy()*2.,A.dx()*2.,A.model().height),18,Soft,260);
                Key(Move,TEXT("U    Verschieben"));
                Key(Other,TEXT("Möbel entfernen"));
            }
            else
            {
                const auto& A=L.apps[I];
                const bool NoPower=L.on(I) && !L.powered(I);
                Label(Card.center(),199,FString::Printf(TEXT("Gerät %d / %d   ·   %s"),I+1,L.installed,Pawn.FloorUp?TEXT("OG"):TEXT("EG")),17,Soft,170,true);
                Label(1130,241,solarhome::names[A.kind],25,Snow,260);
                Label(1130,279,FString::Printf(TEXT("%s   ·   %d W"),NoPower?TEXT("Kein Strom"):L.powered(I)?TEXT("Läuft"):TEXT("Aus"),
                      L.powered(I)?A.watts:0),21,NoPower?Coral:L.powered(I)?Mint:Soft,260);
                Label(1130,313,Offline?FString(B.needsMeter()?TEXT("Smart Meter offline"):TEXT("Gateway offline")):
                      TEXT("Heute ")+solarhome::consumption(L.today.app[I])+TEXT("   ·   Σ ")+solarhome::consumption(L.total.app[I]),16,Soft,260);
                const TCHAR* Options[]={TEXT("Aus"),TEXT("Plan"),TEXT("Ein")};
                for(int J=0;J<3;++J) Key(solarhome::mode(J),Options[J],false,A.mode==J-1);
                for(int J=0;J<2;++J)
                {
                    const auto Lower=solarhome::timeStep(J,0), Higher=solarhome::timeStep(J,1);
                    Label(1130,Lower.y+10,J?TEXT("Bis"):TEXT("Von"),18,Soft,54);
                    Key(Lower,TEXT("−"));
                    Label(1291,Lower.y+8,solarhome::time(A,J),21,Snow,97,true);
                    Key(Higher,TEXT("+"));
                }
                Label(Card.center(),397,A.mode?TEXT("Manuell   ·   Zeitplan pausiert"):A.from()==A.until()?TEXT("Täglich rund um die Uhr"):
                      A.from()>A.until()?TEXT("Täglich über Mitternacht"):TEXT("±15 Min.   ·   Strg 1 Min.   ·   Shift 1 Std."),14,Soft,261,true);
                Key(solarhome::changeWatts,FString::Printf(TEXT("Ø %d W    ·    Ändern"),A.watts));
                Key(Move,TEXT("U    Verschieben"));
                Key(Other,I<L.applianceCount?TEXT("Alle Zeitpläne"):TEXT("Gerät entfernen"));
            }
        }
