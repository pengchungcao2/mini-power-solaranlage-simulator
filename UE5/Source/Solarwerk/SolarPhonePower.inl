const auto& Draft=UI.power;
const auto Sheet=solarphone::powerCard;
Round(Sheet.x,Sheet.y,Sheet.w,Sheet.h,16,PowerCard);
Label(Sheet.center(),Sheet.y+14,TEXT("Maximalwerte folgen der Geräteauswahl."),17,PowerMuted,377,true);
for(int I=0;I<2;++I)
{
    const auto Track=solarphone::powerTrack(I);
    const int Upper=solarphone::Power::maximum(B,I),Lower=solarphone::Power::minimum(Upper);
    const int Watts=Draft.value(I,Upper);
    const float Portion=Upper>Lower?float(Watts-Lower)/float(Upper-Lower):1.f;
    const float Pos=Track.x+Track.w*Portion;
    const bool Focused=Draft.focus==I;
    const auto Tone=Focused?PowerFill:PowerAccent;
    if(Focused) Round(Track.x-16,Track.y-36,Track.w+32,100,14,PowerBack);
    Typeface(Track.x,Track.y-27,I?TEXT("Entladeleistung"):TEXT("Ladeleistung"),20,PowerText,196,false,1);
    const FString Reading=FString::Printf(TEXT("%d W"),Watts);
    DrawFace(Track.x+276,Track.y-28,Reading,22,PowerAccent,141,true,1);
    Round(Track.x,Track.mid()-3,Track.w,6,3,PowerEdge);
    if(Pos>Track.x) Round(Track.x,Track.mid()-3,Pos-Track.x,6,FMath::Min(3.f,(Pos-Track.x)*.5f),Tone);
    Round(Pos-11,Track.mid()-11,22,22,11,Tone);
    Round(Pos-5,Track.mid()-5,10,10,5,PowerCard);
    Label(Track.x,Track.y+41,FString::Printf(TEXT("%d W"),Lower),16,PowerMuted,96);
    Label(Track.x+Track.w-47,Track.y+41,FString::Printf(TEXT("%d W"),Upper),16,PowerMuted,94,true);
    if(!Draft.limit[I]) Label(Track.center(),Track.y+41,TEXT("Automatisch"),16,PowerAccent,140,true);
}
auto PowerKey=[&](solarphone::Area R,const TCHAR* Copy,bool Primary)
{
    Round(R.x,R.y,R.w,R.h,13,Primary?PowerFill:PowerBack);
    Hover(R.x,R.y,R.w,R.h,13);
    Typeface(R.center(),R.mid()-10,Copy,20,Primary?PowerOnFill:PowerText,R.w-24,true,1);
};
if(B.powerDock())
{
    const auto Key=solarphone::powerDock;
    Round(Key.x,Key.y,Key.w,Key.h,12,Draft.dock?PowerSelected:PowerBack);
    Hover(Key.x,Key.y,Key.w,Key.h,12);
    if(Draft.focus==2) Round(Key.x,Key.y+8,4,Key.h-16,2,PowerFill);
    Typeface(Key.x+13,Key.mid()-9,TEXT("Mehr Leistung im Tarifvergleich"),17,PowerText,285,false,1);
    Typeface(Key.x+Key.w-39,Key.mid()-9,Draft.dock?TEXT("Ein"):TEXT("Aus"),17,PowerAccent,62,true,1);
    Label(Key.center(),Key.y+48,TEXT("Nur Simulation. Hausversorgung unverändert."),16,PowerMuted,381,true);
}
else if(B.hiBatteryX() && !B.hasAuxiliary())
{
    Label(Sheet.center(),solarphone::powerDock.y+14,TEXT("Stecker 800 W · Notstrom bis 2500 W"),17,PowerMuted,381,true);
    Label(Sheet.center(),solarphone::powerDock.y+42,TEXT("PV-Eingang 4000 W · AC-Eingang 2500 W"),16,PowerMuted,381,true);
}
else
{
    Label(Sheet.center(),solarphone::powerDock.y+14,TEXT("Ziehen oder mit den Pfeiltasten einstellen."),17,PowerMuted,381,true);
    Label(Sheet.center(),solarphone::powerDock.y+42,TEXT("Die Grenzen gelten für diese Sitzung."),16,PowerMuted,381,true);
}
PowerKey(solarphone::powerReset,TEXT("Standardwerte"),false);
PowerKey(solarphone::powerCancel,TEXT("Abbrechen"),false);
PowerKey(solarphone::powerApply,TEXT("Übernehmen"),true);
