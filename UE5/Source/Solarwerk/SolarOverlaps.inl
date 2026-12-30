// Included inside ASolarPawn::SetCaptureFrame, CaptureGroup == 4.
// Rows come directly from the geometry audit, in centimetres.
{
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectDir()/TEXT("overlap-close.csv"))) ||
       !Rows.IsValidIndex(CaptureIndex+1)) { StopCapture(TEXT("Missing overlap camera row")); return; }
    TArray<FString> Fields;
    Rows[CaptureIndex+1].ParseIntoArray(Fields,TEXT(","),false);
    auto IntAt=[&](int32 K){return FCString::Atoi(*Fields[K]);};
    auto NumberAt=[&](int32 K){return FCString::Atod(*Fields[K]);};
    if(Fields.Num()<15 || !productcheck::setup(Session,IntAt(0),IntAt(1),IntAt(2),IntAt(3),IntAt(4),
       IntAt(5),IntAt(6),IntAt(14))) { StopCapture(TEXT("Invalid overlap camera row")); return; }
    CaptureWithHud=false;
    CaptureLabel=FString::Printf(TEXT("ueberschneidung-%02d"),CaptureIndex+1);
    CaptureFocus=0.f;
    Front=Page::Location;
    Life={};
    Rebuild();
    Animate();
    if(IntAt(6)==2)
    {
        Yard->SeeThrough(true);
        Surroundings->SetActorHiddenInGame(true);
        Inside->Apartment(Session,Life,solar::Face::EG,false);
        Inside->SetActorHiddenInGame(false);
        LastInterior=1;
    }
    Eye=FVector(NumberAt(10),NumberAt(11),NumberAt(12));
    const FVector OverlapTarget(NumberAt(7),NumberAt(8),NumberAt(9));
    Look=(OverlapTarget-Eye).Rotation();
    CaptureFov=36.f;
}
