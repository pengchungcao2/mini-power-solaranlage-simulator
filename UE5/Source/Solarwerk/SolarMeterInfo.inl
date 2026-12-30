// Read-only detail beside the existing meter control. Never cycle through
// blocked candidates just to display why they were excluded.
{
    namespace mc=solar::meterchoice;
    const int MeterProfile=mc::profile(MeterUnit,MeterAC);
    const auto MeterMatch=mc::evidence(MeterUnit,MeterAC,MeterDock,MeterId);
    auto MeterLabel=[&](mc::Match Value,float Y)
    {
        Label(MeterLeft+409,Y,UTF8_TO_TCHAR(mc::status(Value)),17,
            Value==mc::Match::Incompatible?Snow:Value==mc::Match::Unverified?Soft:Mint,210);
    };
    Round(MeterLeft,300,638,254,19,Panel);
    Label(MeterLeft+19,312,UTF8_TO_TCHAR(mc::name(MeterProfile,MeterId)),22,Snow,380);
    MeterLabel(MeterMatch,315);
    Label(MeterLeft+19,341,MeterMatch==mc::Match::Unverified?FString(TEXT("Modell und Firmware prüfen.")):
          FString(UTF8_TO_TCHAR(mc::note(MeterProfile,MeterDock,MeterId))),17,Snow,600);
    Label(MeterLeft+19,364,UTF8_TO_TCHAR(mc::path(MeterProfile,MeterDock,MeterId)),17,Soft,600);
    Box(MeterLeft+19,389,600,1,Edge);
    for(int MeterRow=0;MeterRow<4;++MeterRow)
    {
        const auto OtherMeter=mc::related(MeterProfile,MeterRow);
        const float MeterY=396.f+22.f*MeterRow;
        Label(MeterLeft+19,MeterY,UTF8_TO_TCHAR(mc::name(MeterProfile,OtherMeter)),17,OtherMeter==MeterId?Mint:Snow,380);
        MeterLabel(mc::evidence(MeterUnit,MeterAC,MeterDock,OtherMeter),MeterY);
    }
    Box(MeterLeft+19,486,600,1,Edge);
    Label(MeterLeft+19,494,TEXT("Schreibzugriff, Priorität und Offline-Verhalten prüfen."),17,Soft,600);
    Label(MeterLeft+19,520,UTF8_TO_TCHAR(mc::source(MeterUnit,MeterAC,MeterDock,MeterId)),16,Soft,600);
}
