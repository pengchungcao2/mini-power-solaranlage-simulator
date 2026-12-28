// Same floor, placement limits and cable quotation in both planning steps.
// The circled plug is a single connection, not an extra device or load.
namespace outletui=solar::houseui;
const auto& ACPlan=B.design;
const solar::FloorDrawing ACMap(ACPlan);
const auto ACSpot=ACPicker.marker(B);
const auto ACPoint=ACPicker.draft;
const auto ACLevel=ACPicker.floor;
const bool ACValid=ACPicker.valid(B);
const bool ACOutside=ACPoint.face==solar::Face::Auto;
const bool ACWall=ACPlan.wallOutlet(ACPoint.u,ACPoint.v);
const auto ACTint=ACValid?Gold:Warn;
#include "SolarACLeadLabel.inl"
const auto ACMain=B.acLead(ACPoint);
const auto ACRack=B.acStoreLead(ACPoint);
const bool ACSeparate=B.hasACStore();
const bool ACBlocked=!ACMain.allowed() || (ACSeparate && !ACRack.allowed());
const float ACL=ACMap.left,ACT=ACMap.top,ACR=ACMap.px(ACPlan.half()),ACD=ACMap.py(solar::apartment::front);
Round(182,93,952,619,16,Ink);
Round(201,112,324,580,11,Panel);
auto ACButton=[&](outletui::Button Area,const TCHAR* Caption,bool Chosen=false,bool Enabled=true)
{
    Round(Area.x,Area.y,Area.w,Area.h,8,!Enabled?Sub:Chosen?Mint:Edge);
    if(Enabled) Hover(Area.x,Area.y,Area.w,Area.h,8);
    Typeface(Area.center(),Area.mid()-10,Caption,18,!Enabled?Soft:Chosen?(Snow.R+Snow.G+Snow.B>1.5f?OnAccent:Chalk):Snow,Area.w-14,true,1);
};
Typeface(222,133,TEXT("AC-Anschluss"),27,Snow,275,false,1);
Label(222,170,ACValid?ACOutside?TEXT("Bisherige Außenposition"):ACWall?
    TEXT("Wandanschluss   ·   80 cm"):TEXT("Bodentank"):ACBlocked?TEXT("AC-Leitungsweg prüfen"):TEXT("Tür und Treppe freihalten"),17,ACTint,281);
for(int J=0;J<2;++J)
{
    const auto StoreyId=J?solar::Face::OG:solar::Face::EG;
    ACButton(outletui::outletFloor(J),J?TEXT("Obergeschoss"):TEXT("Erdgeschoss"),
        !ACOutside && ACLevel==StoreyId,B.has(StoreyId));
}
Label(222,270,TEXT("Ab linker Wand"),16,Soft,156);
Label(222,299,TEXT("Ab Vorderwand"),16,Soft,156);
Label(389,268,ACOutside?FString(TEXT("–")):Num((ACPoint.v+ACPlan.half())*.01,2)+TEXT(" m"),18,Snow,114);
Label(389,297,ACOutside?FString(TEXT("–")):Num((ACPoint.u-solar::apartment::front)*.01,2)+TEXT(" m"),18,Snow,114);
Box(222,332,281,1,Edge);
Label(222,349,ACSeparate?TEXT("Leitungsweg Gerät / Speicher"):
      ACPreview?TEXT("Vorläufiger Leitungsweg"):TEXT("Leitungsweg zum Gerät"),17,Soft,280);
Typeface(222,373,ACSeparate?ACRoute(ACMain)+TEXT(" / ")+ACRoute(ACRack):ACRoute(ACMain),24,ACValid?Mint:Warn,267,false,1);
const bool ACFixed=ACMain.state==solar::aclead::State::Fixed;
const int ACHalves=ACFixed?B.legacyACHalfMetres(ACPoint):0;
Label(222,407,ACFixed?Num(.5*ACHalves,1)+TEXT(" m × 1 €/m = ")+Num(.5*ACHalves,2)+TEXT(" €"):
      ACSeparate?FString(TEXT("Gerät · "))+ACSummary(ACMain):ACSummary(ACMain),18,Snow,281);
Label(222,438,ACSeparate?FString(TEXT("Speicher · "))+ACSummary(ACRack):
      ACFixed?FString(TEXT("Ab 1 m, je 0,5 m")):
      ACMain.state==solar::aclead::State::Unavailable?FString(TEXT("Anschluss möglich · kein Aufpreis")):
      ACMain.state==solar::aclead::State::Pending?FString(TEXT("Kabellänge nicht bestätigt.")):
      ACBlocked?FString(TEXT("Kürzeren Weg wählen.")):
      ACMain.state==solar::aclead::State::Purchase?FString(TEXT("Zusätzliche AC-Leitung")):FString(TEXT("AC-Leitung im Lieferumfang")),16,Soft,281);
Label(222,463,ACBlocked?TEXT("Gerät oder Anschluss versetzen."):
      ACPreview?TEXT("Standort kann den Preis ändern."):TEXT("Endpreis in der Materialliste."),16,Soft,281);
ACButton(outletui::outletReset,TEXT("Außenposition verwenden"),false,!ACOutside);
ACButton(outletui::outletCancel,TEXT("Abbrechen"));
ACButton(outletui::outletApply,TEXT("Übernehmen"),true,ACValid);
Label(222,643,TEXT("Pfeile   10 cm   ·   Umschalt   1 cm"),16,Soft,281);
Label(556,126,FString(ACLevel==solar::Face::EG?TEXT("EG     "):TEXT("OG     "))+Num(ACPlan.roomWidth*.01,2)+
    TEXT(" × ")+Num(ACPlan.roomDepth*.01,2)+TEXT(" m"),19,Snow,269);
Label(832,128,TEXT("Klicken oder ziehen"),17,Mint,229);
Round(ACL-4,ACT-4,ACR-ACL+8,ACD-ACT+8,4,Soft);
Box(ACL,ACT,ACR-ACL,ACD-ACT,rgb(0xf4f7fa));
for(int J=1;J*100<ACPlan.roomWidth;++J)
{
    const float U=ACMap.px(-ACPlan.half()+100.*J);
    Line(U,ACT,U,ACD,1,rgb(0xcfdae3));
}
for(int J=1;J*100<ACPlan.roomDepth;++J)
{
    const float V=ACMap.py(solar::apartment::front+100.*J);
    Line(ACL,V,ACR,V,1,rgb(0xcfdae3));
}
auto ACRect=[&](solar::Furniture Rect,const auto& Tone)
{
    const float U=ACMap.px(Rect.lo),V=ACMap.py(Rect.right);
    Box(U,V,ACMap.px(Rect.hi)-U,ACMap.py(Rect.left)-V,Tone);
};
ACRect(solar::living[9],Ink);
if(solar::twoStoreys(B))
{
    const auto Stairs=solar::apartment::stairs(ACPlan);
    ACRect(Stairs,Ink);
    for(int J=1;J<11;++J)
    {
        const float V=ACMap.py(Stairs.left+(Stairs.right-Stairs.left)*J/11.);
        Line(ACMap.px(Stairs.lo),V,ACMap.px(Stairs.hi),V,1.4f,Soft);
    }
}
const auto ACFurnish=rgb(0xb7c6d1);
if(ACPlan.custom)
{
    for(const auto& Item:ACPlan.apps) if(Item.floor==ACLevel)
        ACRect(solar::apartment::box(Item.x,Item.y,Item.dx(),Item.dy()),ACFurnish);
    for(const auto& Wall:ACPlan.walls) if(Wall.floor==ACLevel)
    {
        auto Segment=[&](double A,double Z)
        {
            if(Wall.alongX) ACRect({A,Z,Wall.y-Wall.dy(),Wall.y+Wall.dy()},Soft);
            else ACRect({Wall.x-Wall.dx(),Wall.x+Wall.dx(),A,Z},Soft);
        };
        if(!Wall.door) Segment(Wall.start(),Wall.end());
        else
        {
            Segment(Wall.start(),Wall.start()+Wall.door-45.);
            Segment(Wall.start()+Wall.door+45.,Wall.end());
        }
    }
}
else
{
    for(int J=0;J<9;++J) ACRect(solar::living[J],ACFurnish);
    for(const auto& Cut:solar::apartment::dividers) ACRect(Cut,Soft);
}
// Draw the same X, Y, Z legs used for purchasing. The plan projects the
// hidden vertical leg into the socket. Keep an exterior source on the edge.
const auto ACLead=B.acOrigin();
const float ACStartX=std::clamp(ACMap.px(ACLead.y),ACL,ACR);
const float ACStartY=std::clamp(ACMap.py(ACLead.x-B.house().front),ACT,ACD);
const float ACX=ACMap.px(ACSpot.v),ACY=ACMap.py(ACSpot.u);
if(std::abs(ACStartY-ACY)>.01f) Line(ACStartX,ACStartY,ACStartX,ACY,2.4f,Mint);
if(std::abs(ACStartX-ACX)>.01f) Line(ACStartX,ACY,ACX,ACY,2.4f,Mint);
Round(ACStartX-6,ACStartY-6,12,12,3,Mint);
Round(ACX-15,ACY-15,30,30,15,Ink);
Round(ACX-12,ACY-12,24,24,12,ACTint);
for(int Side:{-1,1}) Round(ACX+Side*4-2,ACY-2,4,5,2,Ink);
Label(553,667,TEXT("Wandrand rastet ein   ·   Im Raum entsteht ein Bodentank"),16,Soft,550);
return;
