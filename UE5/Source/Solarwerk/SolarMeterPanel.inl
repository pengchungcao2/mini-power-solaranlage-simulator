// Inside TestBenchPanel. Opening this freezes the model clock. Do not mix
// DC/storage throughput, tariff estimates and the DTU's AC meter reading.
const auto& Meter=PlayerView.LabMeter;
using DState=FSolarDTU::EState;
const auto& Sample=Meter.Result;
const auto Mode=Sample?Sample->State:DState::Empty;
Round(136,55,1168,703,16,Ink);
Typeface(176,87,TEXT("OpenDTU"),38,Snow,460,false,1);
Label(176,149,TEXT("Private IPv4-Adresse eingeben oder JSON öffnen. Nur lesender Zugriff."),22,Soft,1088);
Round(176,212,554,56,8,Sub);
Typeface(199,226,Meter.Host.IsEmpty()?TEXT("192.168.x.x"):Meter.Host,25,Meter.Host.IsEmpty()?Soft:Snow,499,false,1);
Button(dtuGet,Mode==DState::Waiting?TEXT("..."):TEXT("Jetzt lesen"),false,true);
Button(dtuFile,Local(TEXT("Datei öffnen"))+TEXT("  ·  JSON"));
Label(176,288,TEXT("HTTP GET   /api/livedata/status"),17,Soft,1020);
if(Mode==DState::Valid)
{
    const FString Source=Sample->File?FString(TEXT("JSON")):Sample->At;
    Typeface(176,352,TEXT("OpenDTU   ·   ")+Source,22,Snow,564,false,1);
    Label(982,353,Local(TEXT("Wechselrichter"))+FString::Printf(TEXT("  × %d   ·   %d s"),Sample->Devices,Sample->Oldest),20,Soft,550,true);
    Typeface(176,393,Num(Sample->Watts,1)+TEXT(" W AC"),40,Mint,479,false,1);
    Typeface(745,399,Local(TEXT("Heute"))+TEXT("   ")+FString::Printf(TEXT("%.3f"),Sample->TodayWh*.001).Replace(TEXT("."),TEXT(","))+TEXT(" kWh"),31,Snow,522,false,1);
}
else
{
    const TCHAR* Status=Mode==DState::Network?TEXT("Keine Antwort. Adresse und lokalen Zugriff prüfen."):
        Mode==DState::InvalidAddress?TEXT("Private IPv4-Adresse erforderlich."):
        Mode==DState::Stale?TEXT("Gerät offline oder Messwert älter als 120 s."):
        Mode==DState::Format?TEXT("Keine gültigen OpenDTU-Messwerte."):
        Mode==DState::Waiting?TEXT("..."):TEXT("AC   ·   W   /   Wh");
    Label(720,388,Status,25,Mode==DState::Empty || Mode==DState::Waiting?Soft:Caution,1080,true);
}
Round(176,473,1088,151,9,Sub);
Typeface(196,491,Local(TEXT("Simulation"))+TEXT("   ·   ")+Stamp(Clock.year,Clock.month,Clock.day,Clock.hour),21,Snow,994,false,1);
for(int Lane=0;Lane<3;++Lane)
{
    const auto& Setup=Test.setup(Lane);
    const bool Direct=Setup.storage()<=0.;
    const auto& Flow=Test.live(Lane);
    const double Net=Flow.pv-Flow.charge+Flow.discharge;
    const float Left=196.f+Lane*353.f;
    Typeface(Left,540,FString::Printf(TEXT("%c    "),TCHAR('A'+Lane))+Num(Net,1)+TEXT(" W AC"),24,Direct?Mint:Snow,328,false,1);
    Label(Left,579,Direct?TEXT("Ohne Speicher"):TEXT("Mit Speicher"),17,Soft,328);
}
Label(176,666,TEXT("Momentaufnahme. Zeit und Wetter können abweichen."),20,Soft,854);
Label(176,699,TEXT("AC-Vergleich nur ohne Speicher."),19,Soft,854);
Button(dtuBack,TEXT("Zurück"));
