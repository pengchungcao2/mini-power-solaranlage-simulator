// The interactive viewer and thumbnails use the same physical parts,
// per-instance bounds and floor. Never move or relight an installed system.
extern bool SolarPaintPortrait(ASolarSet&,int,int,int);
extern void SolarPortraitFloor(ASolarSet&,const FVector&);

namespace solarlibrary::studio
{
struct Model { int Source,Id,Variant; };
static Model model(int Index)
{
    using S=solar::Selection;
    if(const int Pack=S::pack(Index);Pack>=0) return {1,Pack,0};
    if(const int Dock=S::dock(Index);Dock>=0) return {10,Dock,0};
    if(const int Lab=S::lab(Index);Lab>=0) return {7,Lab,0};
    if(const int Series=S::map(Index);Series>=0) return {0,solar::mapSeries::first,Series};
    const int Unit=S::unit(Index);
    return {Unit==18 || Unit==19?8:Unit==6?9:0,Unit,0};
}

static bool measure(ASolarSet& Object,FBox& Bounds,TArray<FVector>& Vertices)
{
    TInlineComponentArray<UInstancedStaticMeshComponent*> Pieces(&Object);
    for(auto* Part:Pieces)
    {
        if(!Part->GetStaticMesh() || !Part->IsVisible()) continue;
        const FBox MeshBox=Part->GetStaticMesh()->GetBoundingBox();
        for(int32 N=0;N<Part->GetInstanceCount();++N)
        {
            FTransform Pose;
            if(!Part->GetInstanceTransform(N,Pose,false)) return false;
            for(int Corner=0;Corner<8;++Corner)
            {
                const FVector Vertex=Pose.TransformPosition(FVector((Corner&1)?MeshBox.Max.X:MeshBox.Min.X,
                    (Corner&2)?MeshBox.Max.Y:MeshBox.Min.Y,(Corner&4)?MeshBox.Max.Z:MeshBox.Min.Z));
                Bounds+=Vertex;
                Vertices.Add(Vertex);
            }
        }
    }
    return Bounds.IsValid && !Vertices.IsEmpty();
}

struct Orbit
{
    double Azimuth=-22.,Elevation=21.,Lamp=-35.,Zoom=1.;
    bool Drag=false;
    float LastX=0.f,LastY=0.f;
};
struct Display
{
    TWeakObjectPtr<ASolarSet> Item,Stage;
    TWeakObjectPtr<URectLightComponent> Strip;
    int Index=-1,Page=0;
    bool Specs=true;
    Orbit Pose;
    FVector Center=FVector::ZeroVector;
    TArray<FVector> Offsets;
    double Size=36.;
    void aim()
    {
        const double Angle=FMath::DegreesToRadians(Pose.Lamp);
        const FVector Delta=FVector(-FMath::Cos(Angle),FMath::Sin(Angle),.055)*(1.76*Size);
        if(Strip.IsValid()) Strip->SetWorldLocationAndRotation(Center+Delta,(-Delta).Rotation());
    }
};
// Each local player owns a temporary stage. EndPlay also removes the entry
// if a level is closed with the magnifier open. All operations run on the game thread.
static TMap<const ASolarPawn*,Display> Displays;
bool active(const ASolarPawn& Player) { return Displays.Contains(&Player); }
bool info(const ASolarPawn& Player)
{
    const auto* D=Displays.Find(&Player);
    return D && D->Specs;
}
int page(const ASolarPawn& Player)
{
    const auto* D=Displays.Find(&Player);
    return D?D->Page:0;
}
int id(const ASolarPawn& Player)
{
    const Display* D=Displays.Find(&Player);
    return D?D->Index:-1;
}

void close(ASolarPawn& Player)
{
    if(auto* D=Displays.Find(&Player))
    {
        if(D->Stage.IsValid()) D->Stage->Destroy();
        if(D->Item.IsValid()) D->Item->Destroy();
        Displays.Remove(&Player);
    }
}

void open(ASolarPawn& Player,int ProductId)
{
    if(ProductId<0 || ProductId>=solar::Selection::count() || active(Player)) return;
    auto* World=Player.GetWorld();
    if(!World) return;
    const auto M=model(ProductId);
    if(M.Id<0) return;
    auto* Object=World->SpawnActor<ASolarSet>();
    if(!Object) return;
    Object->EquipmentFinish=true;
    auto& D=Displays.Add(&Player);
    D.Item=Object;
    D.Index=ProductId;
    FBox Bounds(ForceInit);
    if(!SolarPaintPortrait(*Object,M.Source,M.Id,M.Variant) || !measure(*Object,Bounds,D.Offsets))
    { close(Player); return; }
    auto* Stage=World->SpawnActor<ASolarSet>();
    if(!Stage) { close(Player); return; }
    D.Stage=Stage;
    const FVector Mid=Bounds.GetCenter();
    D.Size=FMath::Max(36.,Bounds.GetSize().GetMax());
    for(FVector& V:D.Offsets) V-=Mid;
    const FVector FloorPoint(0.,0.,1800.);
    D.Center=FloorPoint+FVector(0.,0.,Mid.Z-Bounds.Min.Z);
    Object->SetActorLocation(D.Center-Mid);
    SolarPortraitFloor(*Stage,FloorPoint);
    D.Strip=SolarPreviewRig(*Stage,FRotator::ZeroRotator,D.Center,D.Size,D.Pose.Lamp);
    UE_LOG(LogTemp,Display,TEXT("SolarStudio open %d parts=%d"),ProductId,D.Offsets.Num()/8);
}

void input(ASolarPawn& Player,APlayerController& PC,bool Cursor,float X,float Y,float Seconds)
{
    auto* D=Displays.Find(&Player);
    if(!D) return;
    auto Press=[&](FKey Key){ return PC.WasInputKeyJustPressed(Key); };
    const bool Click=Cursor && Press(EKeys::LeftMouseButton);
    if(!D->Stage.IsValid() || !D->Item.IsValid() || Press(EKeys::Escape) || Press(EKeys::V) ||
       Press(EKeys::BackSpace) || (Click && studioBack.hit(X,Y))) { close(Player); return; }
    auto& O=D->Pose;
    if(Press(EKeys::I) || (Click && specToggle.hit(X,Y)))
    {
        D->Specs=!D->Specs;
        O.Drag=false;
        return;
    }
    const int Wheel=int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown));
    const int RowTotal=D->Specs?solar::libraryspecs::rowCount(D->Index):0;
    const int Pages=specPages(RowTotal);
    const bool OnSheet=D->Specs && Cursor && specCard.hit(X,Y) && Y<specCard.y+specHeight(RowTotal);
    if(D->Specs)
    {
        const int Delta=int(Press(EKeys::PageDown) || (Pages>1 && Click && specNext.hit(X,Y)))-
                        int(Press(EKeys::PageUp) || (Pages>1 && Click && specPrevious.hit(X,Y)))-(OnSheet && Pages>1?Wheel:0);
        if(Delta!=0)
        {
            D->Page=FMath::Clamp(D->Page+Delta,0,Pages-1);
        }
        if(OnSheet && !O.Drag && (Pages>1 || !Wheel)) return;
    }
    if(Press(EKeys::R) || (Click && studioReset.hit(X,Y))) { O=Orbit{}; D->aim(); return; }
    const bool Down=Cursor && PC.IsInputKeyDown(EKeys::LeftMouseButton);
    if(!Down) O.Drag=false;
    if(Click && Y>92.f && Y<685.f)
    {
        O.Drag=true; O.LastX=X; O.LastY=Y;
    }
    if(O.Drag)
    {
        O.Azimuth+=(X-O.LastX)*.38;
        O.Elevation+=(Y-O.LastY)*.22;
        O.LastX=X; O.LastY=Y;
    }
    const double Dt=FMath::Clamp(double(Seconds),0.,.07);
    auto Axis=[&](FKey Key,const Rect& Button)
    {
        const bool Hit=!O.Drag && Button.hit(X,Y);
        if(Press(Key) || (Click && Hit)) return 8.;
        return PC.IsInputKeyDown(Key) || (Down && Hit)?Dt*87.:0.;
    };
    O.Azimuth=FMath::UnwindDegrees(O.Azimuth+Axis(EKeys::Right,turnRight)-Axis(EKeys::Left,turnLeft));
    O.Elevation=FMath::Clamp(O.Elevation,17.,74.);
    const double Sweep=Axis(EKeys::D,lightRight)-Axis(EKeys::A,lightLeft);
    if(Sweep!=0.) { O.Lamp=FMath::UnwindDegrees(O.Lamp+Sweep); D->aim(); }
    if(Wheel && (!OnSheet || Pages==1)) O.Zoom=FMath::Clamp(O.Zoom*(Wheel>0?1.13:1./1.13),.86,2.4);
}

bool camera(const ASolarPawn& Player,FMinimalViewInfo& View)
{
    const auto* D=Displays.Find(&Player);
    if(!D) return false;
    const auto& O=D->Pose;
    const FRotator Rotation(-O.Elevation,O.Azimuth,0.);
    const FQuat Inverse=Rotation.Quaternion().Inverse();
    // Fit the moving silhouette, including leads, inside the HUD railings.
    // Zoom by narrowing the lens so it can never cross an enclosure.
    const double Gate=FMath::Tan(FMath::DegreesToRadians(16.));
    // The specification sheet occupies the right third of the 16:9 canvas.
    // Fit leads along with the body even for a wide, two-inverter set.
    const double Width=D->Specs?.586:.77;
    double Distance=40.;
    for(const FVector& V:D->Offsets)
    {
        const auto P=Inverse.RotateVector(V);
        Distance=FMath::Max(Distance,FMath::Max(FMath::Abs(P.Y)/Width,FMath::Abs(P.Z)*(16./9.)/.66)/Gate-P.X);
    }
    View.Rotation=Rotation;
    View.Location=D->Center-Rotation.Vector()*Distance;
    View.AspectRatio=16.f/9.f;
    View.bConstrainAspectRatio=true;
    View.OffCenterProjectionOffset=FVector2D(D->Specs?.337:0.,0.);
    View.FOV=float(2.*FMath::RadiansToDegrees(FMath::Atan(Gate/O.Zoom)));
    View.PostProcessBlendWeight=1.f;
    auto& Post=View.PostProcessSettings;
    SolarPreviewMeter(Post);
    return true;
}
}
