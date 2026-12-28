// Full-screen, paused draft in ASolarHUD::TestBenchPanel. Controls use the
// same logical rectangles as the live input handler and pointer tour.
const auto& Draft=PlayerView.LabLoads;
static_assert((solar::poweredKinds+solar::roomCapacity+Schedule::pageSize-1)/Schedule::pageSize<=12);
Round(0,0,1440,73,0,Surface);
Typeface(25,20,TEXT("Geräte und E-Auto"),31,Snow,336,false,1);
Label(376,26,TEXT("Täglich für A, B und C. Dein Spielstand bleibt unverändert."),20,Mint,772);
Button(loadPrev,TEXT("<"));
Button(loadNext,TEXT(">"));
Label(1292,25,FString::Printf(TEXT("%d / %d"),Draft.page+1,Draft.pages()),22,Snow,118,true);
Label(30,81,TEXT("Gerät"),18,Soft,210);
Label(305,81,TEXT("Leistung"),18,Soft,101,true);
Label(525,81,TEXT("Betrieb"),18,Soft,311,true);
constexpr const TCHAR* Fields[]={TEXT("Start"),TEXT("Ende"),TEXT("Dauer")};
for(int Field=0;Field<3;++Field)
    Label(loadStep(0,Field,-1).x+111,81,Fields[Field],18,Soft,215,true);
for(int Row=0;Row<=Schedule::pageSize;++Row)
{
    const int I=Draft.index(Row);
    if(I<0) break;
    const auto& Item=Draft.rows[I];
    const bool Blocked=Draft.blocked(I);
    const bool Enabled=Item.enabled() && !Blocked;
    const float Y=loadY(Row);
    Round(22,Y-3,1396,50,6,Item.ev?rgb(0x174358):Row%2?Surface:rgb(0x0d2435));
    if(Enabled) Round(23,Y+2,4,40,2,Mint);
    if(!Item.ev) Label(48,Y+12,FString::FromInt(I+1),17,Soft,34,true);
    Label(Item.ev?36:72,Y+11,Item.ev?TEXT("E-Auto"):solarhome::names[Item.kind],20,
        Enabled?Snow:Soft,Item.ev?210:179);
    Label(305,Y+12,FString::Printf(TEXT("%d W"),Item.watts),18,Soft,105,true);
    if(Blocked)
    {
        Label(525,Y+11,TEXT("E-Auto aktiv"),20,Mint,311,true);
        continue;
    }
    constexpr const TCHAR* Modes[]={TEXT("Aus"),TEXT("Zeitplan"),TEXT("24 h")};
    for(int M=-1;M<=1;++M)
    {
        const auto R=loadMode(Row,M);
        if(Item.mode==M)
        {
            Round(R.x,R.y,R.w,R.h,7,Enabled?Mint:Selected);
            Typeface(R.center(),Y+12,Modes[M+1],19,Enabled?OnAccent:Snow,R.w-12,true,1);
        }
        else Button(R,Modes[M+1]);
    }
    for(int Field=0;Field<3;++Field)
    {
        const auto Lo=loadStep(Row,Field,-1);
        Button(Lo,TEXT("−"));
        Button(loadStep(Row,Field,1),TEXT("+"));
        const int Minutes=Schedule::minutes(Item,Field);
        FString Value=FString::Printf(TEXT("%02d:%02d"),Minutes/60,Minutes%60);
        if(Field==1 && Minutes<Item.start) Value+=TEXT(" +1");
        Typeface(Lo.x+111,Y+10,Value,22,Enabled?Snow:Soft,123,true,1);
    }
}
Label(30,655,TEXT("±15 Min. · Strg ±1 Min. · Shift ±1 Std. · Gleiche Zeiten gelten ganztägig."),19,Snow,1380);
Label(30,686,TEXT("Das E-Auto lädt nur zu Hause nach seiner Ladestrategie und ersetzt die Wallbox."),18,Soft,1380);
Box(25,723,1390,1,Border);
for(int I=0;I<Draft.pages();++I)
    Button(loadPage(I),FString::FromInt(I+1),false,I==Draft.page);
Button(loadReset,TEXT("Zeitplan zurücksetzen"));
Button(loadCancel,TEXT("Abbrechen"));
Button(loadApply,TEXT("Übernehmen"),false,true);
