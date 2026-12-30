// Read the selected calculation and its contract. Going back restores the
// same result or month, without a new search or a change to the installation.
const auto& OfferA=PickA;
const bool BillsA=A.mathPage==1;
DrawFace(94,80,Local(TEXT("Rechenweg")),36,Snow,385,false,2);
DrawFace(485,94,Local(TEXT("Schätzung"))+TEXT("   ·   ")+UTF8_TO_TCHAR(solar::delivery::countryCode()),19,Soft,295,false,1);
ButtonA(adv::mathCosts,TEXT("Stromkosten"),false,BillsA);
ButtonA(adv::mathEnergy,TEXT("Energiebilanz"),false,!BillsA);
DrawFace(94,152,Local(Units[ModelA.unit]),22,Snow,549,false,1);
DrawFace(656,152,FString::Printf(TEXT("%d × "),ModelA.count)+Local(Modules[ModelA.panel]),21,Snow,465,false,1);
DrawFace(1230,152,ModelA.storage()>0.?CapacityA(ModelA.storage()):Local(TEXT("Ohne Speicher")),20,Mint,215,true,1);
auto StepA=[&](int Index,const FString& Caption,const FString& Formula,const FString& Value,bool Strong=false)
{
    const float Y=196.f+Index*37.5f;
    if(!(Index%2)) Round(94,Y-6,1252,35,9,Panel);
    DrawFace(108,Y,Caption,19,Snow,298,false,1);
    DrawFace(423,Y,Formula,19,Soft,672,false,0);
    DrawFace(1216,Y-1,Value,Strong?22:20,Strong?Mint:Snow,235,true,1);
};
auto EnergyA=[&](double KWh){return DecimalA(Num(KWh,2))+TEXT(" kWh");};
const auto OpenA=Local(TEXT("Kosten offen"));
const auto MissA=Local(TEXT("Nicht erreicht"));
auto TotalA=[&](int Price,int Shipping,int Tax)
{
    return Euros(Price-Shipping-Tax)+TEXT("  +  ")+Euros(Shipping)+TEXT("  +  ")+Euros(Tax);
};
auto TermA=[&](int Code)
{
    const std::string Decimal=solar::contract::format(Code,A.pending->terms[Code]);
    return DecimalA(UTF8_TO_TCHAR(Decimal.c_str()))+TEXT(" ")+(Code==1?FString(TEXT("€")):Local(TEXT("ct/kWh")));
};
if(BillsA)
{
    const auto& TermsA=A.pending->terms;
    const auto FeedA=Currency(OfferA.exportKWh*TermsA[2]/1000000.);
    StepA(0,Local(TEXT("Stromtarif")),Local(TEXT("Arbeitspreis"))+TEXT("  ")+TermA(0)+TEXT("     ·     ")+Local(TEXT("Grundpreis")),TermA(1));
    StepA(1,Local(TEXT("Ohne Anlage")),EnergyA(Rpt.loadKWh)+TEXT("  ×  ")+TermA(0)+TEXT("  +  ")+TermA(1),Currency(Rpt.baselineBill));
    StepA(2,Local(TEXT("Einspeisevergütung")),EnergyA(OfferA.exportKWh)+TEXT("  ×  ")+TermA(2),FeedA);
    StepA(3,Local(TEXT("Mit Anlage")),EnergyA(OfferA.gridKWh)+TEXT("  ×  ")+TermA(0)+TEXT("  +  ")+TermA(1)+TEXT("  −  ")+FeedA,Currency(OfferA.bill));
    StepA(4,Local(TEXT("Ersparnis pro Jahr")),Currency(Rpt.baselineBill)+TEXT("  −  ")+Currency(OfferA.bill),Savings(OfferA.saved),true);
    StepA(5,Local(TEXT("Anlage + Versand + MwSt.")),OfferA.missingCost?OpenA:TotalA(OfferA.costCents,OfferA.freightCents,OfferA.vatCents),
          OfferA.missingCost?OpenA:Euros(OfferA.costCents));
    StepA(6,Local(TEXT("Amortisation")),OfferA.missingCost?OpenA:OfferA.years>0.?Euros(OfferA.costCents)+TEXT("  ÷  ")+Currency(OfferA.saved):MissA,
          OfferA.missingCost?OpenA:OfferA.years>0.?YearsA(OfferA.years):MissA,true);
    StepA(7,Local(TEXT("Vorteil in 10 Jahren")),OfferA.missingCost?OpenA:Currency(OfferA.saved)+TEXT("  ×  ")+FString::FromInt(A.pending->horizon)+TEXT("  −  ")+Euros(OfferA.costCents),
          OfferA.missingCost?OpenA:Currency(OfferA.net));
    if(OfferA.compared)
    {
        const auto BaseA=Local(TEXT("Gleiche Module ohne Speicher"));
        StepA(8,BaseA,OfferA.plain.unit>=0?Local(Units[OfferA.plain.unit]):Local(TEXT("Nur prüfen")),Currency(OfferA.saved-OfferA.incremental));
        StepA(9,Local(TEXT("Mehr gespart pro Jahr")),Currency(OfferA.saved)+TEXT("  −  ")+Currency(OfferA.saved-OfferA.incremental),Currency(OfferA.incremental),true);
        StepA(10,Local(TEXT("Mehrpreis")),OfferA.missingPremium?OpenA:Euros(OfferA.costCents)+TEXT("  −  ")+Euros(OfferA.costCents-OfferA.extraCents),
              OfferA.missingPremium?OpenA:Euros(OfferA.extraCents));
        const auto NoTermA=OfferA.missingPremium?OpenA:OfferA.extraCents<=0?Local(TEXT("Kein Aufpreis")):MissA;
        StepA(11,Local(TEXT("Mehrpreis zurück")),OfferA.incrementalYears>0.?Euros(OfferA.extraCents)+TEXT("  ÷  ")+Currency(OfferA.incremental):FString(TEXT("–")),
              OfferA.incrementalYears>0.?YearsA(OfferA.incrementalYears):NoTermA,true);
    }
}
else
{
    const auto SourceA=A.useCsv?Local(TEXT("Verbrauch aus CSV"))+TEXT("   ·   ")+FString::FromInt(A.csv.intervalMinutes)+TEXT(" ")+Local(TEXT("Minuten")):
        Local(A.deviceTotal()?TEXT("Aus Geräten berechnen"):TEXT("Jahresverbrauch"));
    StepA(0,Local(TEXT("Strombedarf")),SourceA,EnergyA(Rpt.loadKWh));
    StepA(1,Local(TEXT("Erzeugung")),Local(TEXT("Sonne, Neigung, Schatten und AC-Limit"))+TEXT("   ·   ")+Num(ModelA.acLimitW(),0)+TEXT(" W"),EnergyA(OfferA.pvKWh));
    StepA(2,Local(TEXT("Strom vom Netz")),Local(TEXT("Leistung × Minuten ÷ 60.000")),EnergyA(OfferA.gridKWh));
    StepA(3,Local(TEXT("Vom Netz gespart")),EnergyA(Rpt.loadKWh)+TEXT("  −  ")+EnergyA(OfferA.gridKWh),EnergyA(OfferA.usedKWh),true);
    StepA(4,Local(TEXT("Standby")),Local(TEXT("Eigenbedarf von Speicher und Wechselrichter")),EnergyA(OfferA.standbyKWh));
    StepA(5,Local(TEXT("Einspeisung")),EnergyA(OfferA.pvKWh)+TEXT(" − ")+EnergyA(OfferA.usedKWh)+TEXT(" − ")+EnergyA(OfferA.standbyKWh)+
          TEXT(" − ")+EnergyA(OfferA.chargeKWh)+TEXT(" + ")+EnergyA(OfferA.dischargeKWh),EnergyA(OfferA.exportKWh));
    if(ModelA.storage()>0.)
    {
        StepA(6,Local(TEXT("Batterieladung / Entladen")),EnergyA(OfferA.chargeKWh)+TEXT("   /   ")+EnergyA(OfferA.dischargeKWh),
              Num(OfferA.cycles,1)+TEXT("  ")+Local(TEXT("Vollzyklen")));
        StepA(7,Local(TEXT("Ladestand am Jahresende")),Local(TEXT("Speicher startet an der Entladegrenze.")),EnergyA(OfferA.storedKWh));
        StepA(8,Local(TEXT("Verluste")),EnergyA(OfferA.chargeKWh)+TEXT("  −  ")+EnergyA(OfferA.dischargeKWh)+TEXT("  −  ")+EnergyA(OfferA.storedKWh),EnergyA(OfferA.lossKWh));
        if(OfferA.expanded.pack>=0)
        {
            const auto& ExtraA=OfferA.expanded;
            const int AddA=ExtraA.costCents-OfferA.costCents;
            const auto& PackA=solar::storagePacks[ExtraA.pack];
            StepA(9,Local(TEXT("Akku + weiterer Versand + MwSt.")),FString(UTF8_TO_TCHAR(PackA.name))+TEXT("    ")+
                  TotalA(AddA,ExtraA.freightCents-OfferA.freightCents,ExtraA.vatCents-OfferA.vatCents),Euros(AddA));
            StepA(10,Local(TEXT("Mehr gespart pro Jahr"))+TEXT("   ·   ")+CapacityA(ExtraA.wh),Currency(ExtraA.saved)+TEXT("  −  ")+Currency(OfferA.saved),Currency(ExtraA.saved-OfferA.saved),true);
            StepA(11,Local(TEXT("Amortisation gesamt")),ExtraA.years>0.?Euros(ExtraA.costCents)+TEXT("  ÷  ")+Currency(ExtraA.saved):MissA,ExtraA.years>0.?YearsA(ExtraA.years):MissA);
        }
    }
}
FString FootnoteA=Local(TEXT("Rundung nur für die Anzeige"));
if(ModelA.localWeather.active(ModelA.city))
{
    FootnoteA+=TEXT("    ·    ")+Local(TEXT("DWD · 1 km · Monatswerte"))+TEXT("    ·    ")+
        (ModelA.localWeather.year?FString::FromInt(ModelA.localWeather.year):Local(TEXT("Mittel 2021–2025")))+
        TEXT("    ·    ")+Local(TEXT("Tagesverlauf und Temperatur aus dem Regionsmodell."));
}
DrawFace(94,655,FootnoteA,17,Soft,1190,false,0);
DrawFace(281,704,Local(TEXT("Ohne Netzladung. Gleiche Nutzung und Preise für 10 Jahre.")),18,Soft,1060,false,0);
