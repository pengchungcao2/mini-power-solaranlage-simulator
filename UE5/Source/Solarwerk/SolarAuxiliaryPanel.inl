using namespace solarui;
using namespace solarfront::auxiliaryUI;
static_assert(solarupgrade::catalog::kitLink.y>adjust(3,1).y+adjust(3,1).h &&
              solarupgrade::catalog::kitLink.y+solarupgrade::catalog::kitLink.h<=equipment.y+equipment.h);
const auto& Choice=Pawn.AuxiliaryChoice;
const auto& SessionNow=Pawn.Session;
const auto Draft=solar::auxiliary::plan(SessionNow,Choice,&L);
const auto& Order=Draft.order;
const bool Balcony=solar::auxiliary::balconyFree(B);
const bool First=B.balconyUnit<0;
const int Ac=B.hasACStore()?B.acStore:Choice.store;
Box(0,0,1440,810,Panel);
auto ButtonAt=[&](solarfront::Rect R,const FString& Title,bool Accent)
{ Chip(R.x,R.y,R.w,R.h,Title,Accent,false); };
ButtonAt(solarfront::auxiliaryUI::back,TEXT("Zurück"),false);
// The two store links start at x=1081. Keep the balance in its own column.
DrawFace(278,37,Local(TEXT("Balkonkraftwerk und AC-Speicher")),32,Snow,595,false,3);
Label(972,32,TEXT("Kontostand"),16,Soft,175,true);
Label(972,55,Euros(SessionNow.balanceCents),22,Mint,175,true);
for(const auto Card:{equipment,year}) Round(Card.x,Card.y,Card.w,Card.h,22,Ink);
auto Heading=[&](float X,float Y,const TCHAR* Caption,float W)
{ DrawFace(X,Y,SolarShout(Local(Caption)),15,Mint,W,false,1); };
Heading(68,141,TEXT("Hauptgerät"),294);
Label(68,170,Units[B.unit],23,Snow,399);
Label(541,170,Num(Choice.quantity?std::min(800.,B.acLimitW()):B.acLimitW(),0)+TEXT(" W"),22,Mint,120,true);
Box(68,211,542,1,Edge);
auto Picker=[&](int Row,const TCHAR* Title,const FString& Value,bool Enabled)
{
    const auto Left=adjust(Row,-1),Right=adjust(Row,1);
    Label(Left.x,Left.y-28,Title,17,Soft,530);
    if(Enabled)
    {
        ButtonAt(Left,TEXT("‹"),false);
        ButtonAt(Right,TEXT("›"),false);
    }
    Typeface(339,Left.y+10,Value,21,Enabled?Snow:Soft,423,true,1);
};
Picker(0,TEXT("Balkon"),Balcony?FString::FromInt(Choice.quantity)+TEXT("  ×  ")+Local(TEXT("Solarmodule")):
    Local(TEXT("Kein freier Balkon")),First && Balcony);
Picker(1,TEXT("Modultyp"),Choice.quantity?FString(Modules[Choice.panel]):FString(TEXT("–")),First && Choice.quantity);
Picker(2,TEXT("Wechselrichter am Balkon"),Choice.quantity?FString(Units[Choice.unit])+TEXT("   ·   800 W"):FString(TEXT("–")),Choice.quantity>0);
Picker(3,TEXT("AC-Speicher am Hausnetz"),Ac>=0?FString(UTF8_TO_TCHAR(solar::acStores[Ac].name)):Local(TEXT("Keine")),!B.hasACStore());
if(const int Kit=solar::addon::kitShortcut(SessionNow,Pawn.Library);Kit>0)
    ButtonAt(solarupgrade::catalog::kitLink,Local(TEXT("AC-Speicher"))+
        FString::Printf(TEXT("  ·  2400 AC + %d × AB3000X  →"),Kit),true);
Heading(684,141,TEXT("Jahresvergleich"),430);
const solarreturns::Estimate* ResultNow=nullptr;
if(Draft.ready())
{
    solarreturns::Selection Request(solarreturns::Kind::Auxiliary);
    Request.Offer=Order;
    Request.Exact=true;
    ResultNow=solarreturns::Read(Pawn,Request);
}
const bool Valid=ResultNow && ResultNow->Change.valid;
if(Valid)
{
    ButtonAt(solartestui::traceAux,TEXT("Rechenweg"),true);
    const auto& D=ResultNow->Change;
    const auto Cash=[](double Amount){return solarreturns::Money(Amount);};
    const auto Kwh=[](double Amount){return Num(Amount,2)+TEXT(" kWh");};
    auto Metric=[&](int I,const TCHAR* Key,const FString& Prior,const FString& Future)
    {
        const float Top=235.f+I*46.f;
        Label(684,Top,Key,18,Soft,272);
        Label(1058,Top,Prior,19,Snow,174,true);
        Typeface(1267,Top,Future,19,Mint,188,true,1);
    };
    Label(1058,184,TEXT("Vorher"),17,Soft,170,true);
    Label(1267,184,TEXT("Nachher"),17,Mint,170,true);
    Box(684,213,680,1,Edge);
    Metric(0,TEXT("PV-Erzeugung"),Kwh(D.prior.pv),Kwh(D.planned.pv));
    Metric(1,TEXT("Selbst verbraucht"),Kwh(D.prior.used),Kwh(D.planned.used));
    Metric(2,TEXT("Netzbezug"),Kwh(D.prior.gridIn),Kwh(D.planned.gridIn));
    Metric(3,TEXT("Stromrechnung"),Cash(D.billBefore),Cash(D.billAfter));
    Metric(4,TEXT("Gesparte Stromkosten"),Cash(D.before),Cash(D.after));
    Metric(5,TEXT("Speicherkapazität"),Kwh(.001*Order.beforeWh),Kwh(.001*Order.afterWh));
    Box(684,515,680,1,Edge);
    Label(684,544,TEXT("Mehrersparnis pro Jahr"),18,Soft,331);
    DrawFace(684,579,Local(solarreturns::Money(D.annual,true)),32,Mint,330,false,3);
    Label(1046,544,TEXT("Amortisation"),18,Soft,299);
    DrawFace(1046,579,D.years<0.?Local(TEXT("Nicht erreicht")):Local(solarreturns::Duration(D.years)),28,Snow,309,false,3);
}
else
{
    using Problem=solar::auxiliary::Error;
    const auto Caption=Draft.error==Problem::Unchanged?TEXT("Auswahl entspricht dem Bestand"):
        Draft.error==Problem::Inputs?TEXT("Modultyp oder Stringspannung passen nicht"):
        Draft.error==Problem::Rack?TEXT("Kein Platz neben dem Wechselrichter."):
        Draft.error==Problem::Cable?TEXT("AC-Leitung prüfen"):
        Draft.error==Problem::Layout?TEXT("Kein Platz für Gerät und Halterung."):
        Draft.ready() && !ResultNow?TEXT("Berechnung …"):TEXT("Nicht verfügbar");
    Label(1024,351,Caption,22,Soft,668,true);
}
Label(46,702,Choice.quantity?TEXT("AC-Speicher nutzen den Überschuss beider Anlagen."):TEXT("AC-Speicher am Hausnetz"),18,Snow,959);
if(Draft.ready())
{
    Label(46,740,Local(TEXT("Kosten"))+TEXT("  ")+Euros(Order.dueCents)+TEXT("  (")+
        Local(TEXT("Versand"))+TEXT(" ")+Euros(Order.charges().shipping)+TEXT("   ·   ")+
        Local(TEXT("MwSt."))+TEXT(" ")+Euros(Order.charges().vat)+TEXT(")   ·   ")+
        Local(TEXT("Verbleibend"))+TEXT("  ")+Euros(SessionNow.balanceCents-Order.dueCents),21,Mint,950);
    if(Order.dueCents>SessionNow.balanceCents)
        Label(1050,720,TEXT("Guthaben reicht nicht aus"),22,Soft,330);
    else if(Valid)
        ButtonAt(solarfront::auxiliaryUI::apply,TEXT("Bezahlen"),true);
}
