// Included by UpgradePanel. The operating household can differ from the
// original house design, so draw current appliances and furniture from Life.
namespace PlaceUI=solarupgrade::placement;
const auto& Draft=G.replacement.draft;
const auto Proposed=Draft.unitAnchor();
const auto Original=B.unitAnchor();
const PlaceUI::Map Map(Draft);
const auto Floor=Map.face;
const auto Bounds=Map.bounds;
const auto Price=G.replacementQuote();
const auto SwapLead=Draft.acLead(Draft.outletAnchor(),solar::retrofit::owns15(G));
const bool Ready=G.replacement.valid && Price.valid();
const bool Changed=Proposed.face!=Original.face || std::abs(Proposed.u-Original.u)>.001 ||
                   std::abs(Proposed.v-Original.v)>.001;
const auto Color=Ready?Mint:Coral;
const auto Walls=rgb(0x779397),Furniture=rgb(0x38545d),ModulesColor=rgb(0x36688b);
Label(46,189,TEXT("Montagefläche"),22,Snow,292);
Label(46,218,TEXT("Wechseln mit Tab"),16,Soft,292);
for(int K=0;K<int(solar::Face::Auto);++K)
{
    const auto F=solar::Face(K);
    const auto R=PlaceUI::surface(F);
    if(solar::retrofit::replacementSurface(Draft,F))
        key(R,PlaceUI::title(F),F==Floor);
    else
    {
        Box(R.x,R.y,R.w,R.h,Panel);
        Label(R.center(),R.mid()-8.f,PlaceUI::title(F),16,Soft,R.w-12.f,true);
    }
}
key(PlaceUI::reset,TEXT("Alter Standort   ·   R"),false);
Label(46,646,FString(TEXT("Bisher   ·   "))+PlaceUI::title(Original.face),18,Mint,292);

Box(364,173,648,527,Ink);
Label(384,189,PlaceUI::title(Floor),21,Snow,253);
const auto Size=Num(Bounds.side*.02,2)+TEXT(" × ")+Num((Bounds.hi-Bounds.lo)*Map.vertical/Map.scale*.01,2)+TEXT(" m");
Label(836,190,Size,18,Soft,304,true);
const float L=Map.x(-Bounds.side),R=Map.x(Bounds.side),Top=Map.y(Bounds.hi),Bottom=Map.y(Bounds.lo);
Box(L,Top,R-L,Bottom-Top,Panel);
for(double GridU=Bounds.lo+100.;GridU<Bounds.hi;GridU+=100.) Line(L,Map.y(GridU),R,Map.y(GridU),1.f,Sub);
for(double V=100.-Bounds.side;V<Bounds.side;V+=100.) Line(Map.x(V),Top,Map.x(V),Bottom,1.f,Sub);
auto shape=[&](double X,double Y,double DX,double DY,const FLinearColor& Tint)
{
    const float A=std::max(L,Map.x(Y-DY)),C=std::min(R,Map.x(Y+DY));
    const float D=std::max(Top,Map.y(X+DX)),E=std::min(Bottom,Map.y(X-DX));
    if(C>A && E>D) Box(A,D,C-A,E-D,Tint);
};
if(Draft.indoor(Floor))
{
    const auto& Design=Draft.design;
    const auto Front=Draft.house().front;
    const bool Main=Floor==solar::livingFloor(Draft);
    auto block=[&](const solar::Furniture& F,const FLinearColor& Tint,bool Mirror=false)
    {
        const double X=(F.left+F.right)*.5,Y=(F.lo+F.hi)*.5;
        shape(Front+(Mirror?solar::apartment::mirrorX-X:X),Mirror?-Y:Y,(F.right-F.left)*.5,(F.hi-F.lo)*.5,Tint);
    };
    if(solar::twoStoreys(Draft)) block(solar::apartment::stairs(Design),Walls);
    block(solar::living[9],Walls);
    if(Design.custom)
    {
        for(const auto& W:Design.walls) if(W.floor==Floor)
        {
            shape(Front+W.x,W.y,W.dx(),W.dy(),Walls);
            if(W.door>0.)
            {
                const double Pos=W.start()+W.door;
                const double Half=solar::Partition::opening*.5;
                shape(Front+(W.alongX?Pos:W.x),W.alongX?W.y:Pos,W.alongX?Half:W.dx(),W.alongX?W.dy():Half,Teal);
            }
        }
    }
    else
    {
        for(const auto& W:solar::apartment::dividers) block(W,Walls);
        for(int K=0;K<8;++K) if(Main || (K!=0 && K!=3 && K!=7)) block(solar::living[K],Furniture);
        block({362.,528.,540.,570.},Furniture);
        if(Main) block({642.,665.,-19.,43.},Furniture);
        for(const auto& F:solar::apartment::suites) block(F,Furniture,!Main);
    }
    for(int K=0;K<Pawn.Life.items();++K)
    {
        const auto& A=Pawn.Life.apps[K];
        if(A.floor==Floor) shape(Front+A.x,A.y,A.dx(),A.dy(),Furniture);
    }
    if(Design.acFloor==Floor)
        Round(Map.x(Design.acY)-4,Map.y(Front+Design.acX)-4,8,8,4,Snow);
}
else
{
    if(Floor==solar::Face::Facade)
    {
        solar::Opening Panes[8];
        const int Count=Draft.openings(Panes);
        for(int K=0;K<Count;++K)
        {
            const auto& W=Panes[K];
            shape((W.base()+W.top())*.5,W.y,(W.top()-W.base())*.5,W.halfWidth(),Furniture);
        }
    }
    for(int K=0;K<Draft.items;++K)
    {
        const auto& D=Draft.decor[K];
        if(D.at.face==Floor) shape(D.at.u,D.at.v,Draft.depthOf(D),D.width(),Furniture);
    }
    for(int K=0;K<Draft.count;++K)
    {
        const auto A=Draft.panelAnchor(K);
        if(A.face!=Floor || (Draft.panelVertical(K) && Floor!=solar::Face::Facade)) continue;
        const double Depth=Floor==solar::Face::Facade?Draft.panelHeight(K)*.5:Draft.extent(K,{1.,0.,0.});
        shape(A.u,A.v,Depth,Draft.extent(K,{0.,1.,0.}),ModulesColor);
    }
}
Line(L,Top,R,Top,2,Walls);Line(R,Top,R,Bottom,2,Walls);
Line(R,Bottom,L,Bottom,2,Walls);Line(L,Bottom,L,Top,2,Walls);
if(Changed && Original.face==Floor && Bounds.inside(Original))
{
    Round(Map.x(Original.v)-8,Map.y(Original.u)-8,16,16,8,Gold);
    Round(Map.x(Original.v)-4,Map.y(Original.u)-4,8,8,4,Ink);
}
const auto MountU=std::clamp(Proposed.u,Bounds.lo,Bounds.hi),MountV=std::clamp(Proposed.v,-Bounds.side,Bounds.side);
const float X=Map.x(MountV),Y=Map.y(MountU);
shape(MountU,MountV,Floor==solar::Face::Facade?40.:30.*Map.scale/Map.vertical,49.,Color);
Round(X-8,Y-8,16,16,8,Ink);
Round(X-4,Y-4,8,8,4,Color);
Label(688,645,TEXT("Klicken oder ziehen   ·   Pfeiltasten für 5-cm-Schritte"),17,Snow,608,true);
Label(688,671,Changed && Original.face==Floor?TEXT("Gold   ·   bisheriger Standort"):TEXT("Raster   ·   1 m"),16,Soft,608,true);

Label(1040,188,name(O),22,Snow,352);
Label(1040,220,Ready?(Changed?TEXT("Neuer Standort möglich"):TEXT("Bisheriger Standort möglich")):
        TEXT("Platz oder Kabelweg blockiert"),18,Color,352);
Box(1040,252,352,1,Edge);
if(Ready)
{
    const double DC=Price.relocated?Price.cableCm:Draft.wireLength();
    const int ACCharge=Price.bought15()?solar::aclead::item10108:Price.acCents;
    right(260,TEXT("DC je Pol"),Num(DC*.01,2)+TEXT(" m"),Snow);
    right(285,TEXT("AC zum Anschluss"),ACRoute(SwapLead),Snow);
    right(310,TEXT("Gerät mit Zähler"),Euros(Price.priceCents-Price.freightCents-Price.cableCents),Snow);
    if(Price.creditCents) right(335,TEXT("Altgerät   ·   50 %"),Euros(-Price.creditCents),Mint);
    else Label(1040,335,TEXT("Ohne Anrechnung des Altgeräts"),18,Soft,352);
    right(360,FString::Printf(TEXT("Neue DC-Paare   ·   %d"),Price.newRuns),Euros(Price.cableCents-ACCharge),Snow);
    right(385,ACCharge?TEXT("AC 15 m zusätzlich"):TEXT("AC-Leitung"),ACCharge?Euros(ACCharge):ACSummary(SwapLead),Snow);
    right(410,Price.charges().vat?TEXT("Versand & MwSt."):TEXT("Versand"),Euros(Price.freightCents),Snow);
    Box(1040,438,352,1,Edge);
    right(448,TEXT("Zu zahlen"),Euros(Price.dueCents),Mint,true);
}
else if(SwapLead.shortenCm())
{
    Label(1040,294,FString(TEXT("AC zum Anschluss · "))+ACRoute(SwapLead),19,Snow,352);
    Label(1040,329,ACSummary(SwapLead),17,Soft,352);
    Label(1040,354,TEXT("Näher am Anschluss aufstellen."),17,Soft,352);
}
else
{
    Label(1040,294,TEXT("Wähle einen freien Platz."),19,Snow,352);
    Label(1040,329,TEXT("Kabel und Preis werden geprüft,"),17,Soft,352);
    Label(1040,354,TEXT("sobald das Gerät hier Platz hat."),17,Soft,352);
}
key(PlaceUI::up,TEXT("↑"),false);key(PlaceUI::down,TEXT("↓"),false);
key(PlaceUI::left,TEXT("←"),false);key(PlaceUI::right,TEXT("→"),false);
if(Pawn.UpgradeError && Ready)
    Label(1040,590,TEXT("Keine Änderung möglich."),17,Coral,352);
else if(Ready && Price.dueCents>G.balanceCents)
    Label(1040,590,FString(TEXT("Es fehlen   "))+Euros(Price.dueCents-G.balanceCents),17,Coral,352);
else Label(1040,590,TEXT("Noch kein Kauf."),17,Soft,352);
if(Ready) key(action,TEXT("Standort übernehmen   ·   Enter"));
else Label(action.center(),action.mid()-10,TEXT("Anderen Platz wählen"),19,Coral,340,true);
