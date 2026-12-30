namespace solarlook
{
// The surroundings are scenery only. Command line first, then Game.ini
// ([Solarwerk] Umgebung=Lindenallee or Streuobstwiese). No save writes.
static void SelectSurroundings()
{
    FString Name;
    if(!FParse::Value(FCommandLine::Get(),TEXT("-SolarUmgebung="),Name))
        GConfig->GetString(TEXT("Solarwerk"),TEXT("Umgebung"),Name,GGameIni);
    Scene.Surroundings=Name.Equals(TEXT("Lindenallee"),ESearchCase::IgnoreCase)?1:
        Name.Equals(TEXT("Streuobstwiese"),ESearchCase::IgnoreCase)?2:0;
}
// Picture of the three Anlagentest views. Read once at start.
static void SelectLab()
{
    auto Number=[&](const TCHAR* Key,float& Value,float Low,float High)
    {
        float Parsed=0.f;
        if(GConfig->GetFloat(TEXT("Solarwerk"),Key,Parsed,GGameIni) && FMath::IsFinite(Parsed) && Parsed>=Low && Parsed<=High) Value=Parsed;
    };
    Number(TEXT("LabFill"),Scene.LabFill,0.f,2.f);
    Number(TEXT("LabContrast"),Scene.LabContrast,.5f,2.f);
    Number(TEXT("LabSaturation"),Scene.LabSaturation,0.f,2.f);
    Number(TEXT("LabExposure"),Scene.LabExposure,-4.f,4.f);
    Number(TEXT("LabSharpen"),Scene.LabSharpen,0.f,4.f);
    Number(TEXT("LabScale"),Scene.LabScale,1.f,3.f);
    int32 Flag=0;
    if(GConfig->GetInt(TEXT("Solarwerk"),TEXT("LabGamma"),Flag,GGameIni) && Flag>=0 && Flag<=2) Scene.LabGamma=Flag;
    if(GConfig->GetInt(TEXT("Solarwerk"),TEXT("LabFog"),Flag,GGameIni) && Flag>=0 && Flag<=1) Scene.LabFog=Flag;
    if(GConfig->GetInt(TEXT("Solarwerk"),TEXT("LabAuto"),Flag,GGameIni) && Flag>=0 && Flag<=1) Scene.LabAuto=Flag;
}
// Read once before spawning any light or building the HUD. No save/settings writes.
static void SelectStyle()
{
    FString Name;
    if(!FParse::Value(FCommandLine::Get(),TEXT("-SolarStyle="),Name) || Name.Equals(TEXT("Default"),ESearchCase::IgnoreCase)) return;
    const FString Section=TEXT("SolarStyle.")+Name;
    if(!GConfig->DoesSectionExist(*Section,GGameIni))
    {
        UE_LOG(LogTemp,Warning,TEXT("Unknown SolarStyle %s, keeping default"),*Name);
        return;
    }
    auto Number=[&](const TCHAR* Key,float& Value,float Low,float High)
    {
        FString Raw;
        float Parsed=0.f;
        if(GConfig->GetString(*Section,Key,Raw,GGameIni) && LexTryParseString(Parsed,*Raw) &&
           FMath::IsFinite(Parsed) && Parsed>=Low && Parsed<=High) Value=Parsed;
    };
#define TUNE(Key,Label,Unit,Min,Max,Step,Neutral,Default) Number(TEXT(#Key),Scene.Key,float(Min),float(Max));
#include "SolarLookFields.inl"
#undef TUNE
    Number(TEXT("HudCut"),Scene.HudCut,0.f,2.f);
    Number(TEXT("HudFontScale"),Scene.HudFontScale,.25f,1.5f);
    Number(TEXT("NoticeSeconds"),Scene.NoticeSeconds,.1f,30.f);
    Number(TEXT("BannerSeconds"),Scene.BannerSeconds,0.f,3.6f);
    for(int32 I=0;I<3;++I)
    {
        int32 Index=0;
        if(GConfig->GetInt(*Section,*FString::Printf(TEXT("HudFace%d"),I),Index,GGameIni) && Index>=0 && Index<3)
            Scene.HudFaces[I]=Index;
    }
    auto Tint=[&](const TCHAR* Key,FLinearColor& Color)
    {
        FString Hex;
        if(GConfig->GetString(*Section,Key,Hex,GGameIni) && Hex.Len()==6)
        {
            for(int32 I=0;I<6;++I) if(!FChar::IsHexDigit(Hex[I])) return;
            Color=solarui::rgb(FParse::HexNumber(*Hex),Color.A);
        }
    };
    Tint(TEXT("HudInk"),solarui::Ink);
    Tint(TEXT("HudPanel"),solarui::Panel);
    Tint(TEXT("HudSub"),solarui::Sub);
    Tint(TEXT("HudEdge"),solarui::Edge);
    Tint(TEXT("HudTeal"),solarui::Teal);
    Tint(TEXT("HudSnow"),solarui::Snow);
    Tint(TEXT("HudSoft"),solarui::Soft);
    Tint(TEXT("HudCoinGold"),solarui::CoinGold);
    Tint(TEXT("HudGold"),solarui::Gold);
    Tint(TEXT("HudMint"),solarui::Mint);
    Tint(TEXT("HudDim"),solarui::Dim);
}
}
