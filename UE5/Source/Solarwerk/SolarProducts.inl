// Included at the final camera cut in SetCaptureFrame. Each pair uses one
// housing, position and lens. Only the existing calendar clock changes.
extern bool SolarPaintPortrait(ASolarSet&,int,int,int);
struct FPortraitItem { int Source,Id,Variant; const char *Key,*Name; };
static constexpr FPortraitItem Portraits[]={
#include "SolarProductList.inl"
};
const bool LibraryPortrait=FParse::Param(FCommandLine::Get(),TEXT("SolarLibraryPortraits"));
const bool ShadeCheck=!LibraryPortrait && FParse::Param(FCommandLine::Get(),TEXT("SolarPortraitCheck"));
const bool HousingCheck=!LibraryPortrait && FParse::Param(FCommandLine::Get(),TEXT("SolarHousingCheck"));
constexpr int32 Housings[]={4,6,39};
CaptureLimit=LibraryPortrait?solar::Selection::count():HousingCheck?2*int32(UE_ARRAY_COUNT(Housings)):ShadeCheck?4:2*int32(UE_ARRAY_COUNT(Portraits));
int32 ProductIndex=LibraryPortrait?CaptureIndex:HousingCheck?Housings[CaptureIndex/2]:ShadeCheck?(CaptureIndex<2?4:39):CaptureIndex/2;
// QA: render a brand's actual catalogue row at noon and in low sun.
FString PortraitBrand;
if(!LibraryPortrait && FParse::Value(FCommandLine::Get(),TEXT("-SolarPortraitBrand="),PortraitBrand))
{
    int32 Matches=0;
    for(int32 Index=0;Index<int32(UE_ARRAY_COUNT(Portraits));++Index)
        if(FString(UTF8_TO_TCHAR(Portraits[Index].Name)).StartsWith(PortraitBrand+TEXT(" ")))
        {
            if(CaptureIndex/2==Matches) ProductIndex=Index;
            ++Matches;
        }
    if(!Matches) { StopCapture(TEXT("Unknown portrait brand.")); return; }
    CaptureLimit=Matches*2;
}
const bool LateSun=!LibraryPortrait && (CaptureIndex%2)!=0;
const auto LibraryKey=LibraryPortrait?solar::Selection::key(ProductIndex):std::string{};
FPortraitItem Product{};
if(LibraryPortrait)
{
    const auto M=solarlibrary::studio::model(ProductIndex);
    if(M.Id<0) { StopCapture(TEXT("Invalid library item.")); return; }
    Product={M.Source,M.Id,M.Variant,LibraryKey.c_str(),LibraryKey.c_str()};
}
else Product=Portraits[ProductIndex];
CaptureLabel=LibraryPortrait?FString(UTF8_TO_TCHAR(Product.Key)):FString::Printf(TEXT("%02d-%s-%s"),ProductIndex+1,UTF8_TO_TCHAR(Product.Key),
    LateSun?TEXT("1930"):TEXT("1300"));
CaptureWithHud=false;
// TimeOfDay and camera metering both read the review state. Use the same
// live clock and an unobstructed view without the phone or sidebar offset.
if(!Session.finished()) Session.finish();
Session.celebration=0.;
AppView=2;
Life.begin(Session.cfg,Session.settledPolicy,2027,6,15,LateSun?19.5:13.);
Life.running=false;
Yard->TimeOfDay(Session,&Life,false,false,0.f,0.f,0.f);
const auto Light=Life.sun();
const auto Grade=solarlook::FDayGrade::At(float(Light.up),float(Light.west));
Yard->SurfaceWeather(0.f,0.f,0.f,0.f,Grade.Gold);
Surroundings->SurfaceWeather(0.f,0.f,0.f,0.f,Grade.Gold);
Surroundings->Interior(Yard->DuskLevel(),Grade.Blue);
Installed->SetActorLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
Installed->SetActorHiddenInGame(false);
if(!SolarPaintPortrait(*Installed.Get(),Product.Source,Product.Id,Product.Variant))
{ StopCapture(TEXT("Product catalogue item unavailable.")); return; }

// Measure before the turn on the forecourt. Per-instance mesh bounds include
// visible bosses, plugs and moulded leads, but no yard, box, rack or pedestal.
FBox ProductBox(ForceInit);
TArray<FVector> PortraitPoints;
const bool Measured=solarlibrary::studio::measure(*Installed.Get(),ProductBox,PortraitPoints);
const int32 PieceCount=PortraitPoints.Num()/8;
if(!Measured) { StopCapture(TEXT("Empty product.")); return; }
const FVector ProductSize=ProductBox.GetSize()*10.;
if(!LibraryPortrait && !LateSun)
{
    FString Csv=CaptureIndex?TEXT(""):TEXT("nr,key,modell,breite_mm,tiefe_mm,hoehe_mm,instanzen,mittag,abend\n");
    Csv+=FString::Printf(TEXT("%d,%s,\"%s\",%.2f,%.2f,%.2f,%d,%s.png,%02d-%s-1930.png\n"),
        ProductIndex+1,UTF8_TO_TCHAR(Product.Key),UTF8_TO_TCHAR(Product.Name),ProductSize.Y,ProductSize.X,
        ProductSize.Z,PieceCount,*CaptureLabel,ProductIndex+1,UTF8_TO_TCHAR(Product.Key));
    if(!FFileHelper::SaveStringToFile(Csv,*FPaths::Combine(CaptureFolder,TEXT("masse.csv")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),CaptureIndex?FILEWRITE_Append:0))
    { StopCapture(TEXT("Cannot write masse.csv.")); return; }
}
// Width or height (whichever limits framing) spans half the corresponding
// viewport axis. Fit the actual projected parts, not the empty box corners.
const bool LargeItem=Product.Source==3 || Product.Source==6;
// Rear pass for inspecting ports, clips and the backs of panels. Turn
// the product in place so the camera stays on the clear side of the road.
const bool BackSide=!LibraryPortrait && FParse::Param(FCommandLine::Get(),TEXT("SolarProductRear"));
const double TurnOffset=BackSide?180.:0.;
const FRotator ProductTurn(0.,(LargeItem?30.:42.)+TurnOffset,0.);
const FRotator LocalLook(LibraryPortrait?-19.:-10.,(LibraryPortrait?-22.:-30.)-TurnOffset,0.);
const auto BoxMid=ProductBox.GetCenter();
const double ForecourtX=LargeItem?-390.:-458.;
const FVector BasePoint=LibraryPortrait?FVector(0.,0.,1800.):
    FVector(ForecourtX,LargeItem?0.:182.5,solartruck::CrossingHeight(Session.cfg,ForecourtX));
if(LibraryPortrait)
{
    // At this pitch even the highest ray meets the pale stage. Keep all
    // village geometry below the catalogue stage.
    extern void SolarPortraitFloor(ASolarSet&,const FVector&);
    if(!Tool) { StopCapture(TEXT("No library stage.")); return; }
    Tool->SetActorLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    Tool->SetActorHiddenInGame(false);
    SolarPortraitFloor(*Tool.Get(),BasePoint);
}
const FVector Pivot=BasePoint-ProductTurn.RotateVector(FVector(BoxMid.X,BoxMid.Y,ProductBox.Min.Z));
Installed->SetActorLocationAndRotation(Pivot,ProductTurn);
const FVector AimPoint=Pivot+ProductTurn.RotateVector(BoxMid);
if(LibraryPortrait) SolarStudio(Yard.Get(),*Tool.Get(),ProductTurn,AimPoint,ProductBox.GetSize().GetMax());
const auto* PortraitClient=GetWorld()->GetGameViewport();
const auto Resolution=PortraitClient && PortraitClient->Viewport?PortraitClient->Viewport->GetSizeXY():FIntPoint(0,0);
const double Aspect=Resolution.X>0 && Resolution.Y>0?double(Resolution.X)/Resolution.Y:16./9.;
// Large panels face the centre of the delivery lane. Keep their cameras on
// this side of the road, clear of the opposite hedge and the lamp columns.
CaptureFov=LargeItem?66.f:36.f;
const double HalfTangent=std::tan(.5*CaptureFov*solar::rad);
double StandOff=0.;
for(const FVector& V:PortraitPoints)
{
    const FVector P=LocalLook.UnrotateVector(V-BoxMid);
    if(LibraryPortrait)
    {
        // Fit 80% horizontally or 75% vertically, respecting the distance
        // of each connector from the lens, even on a deep cabinet.
        const double WidthGate=HalfTangent*FMath::Max(1.,Aspect*.75);
        StandOff=std::max(StandOff,std::max(std::abs(P.Y)/.80,std::abs(P.Z)*Aspect/.75)/WidthGate-P.X);
    }
    else StandOff=std::max(StandOff,std::max(std::abs(P.Y),std::abs(P.Z)*Aspect)*2./HalfTangent-P.X);
}
// This viewport maintains its vertical field relative to the 4:3 gate.
// Without compensation the 16:9 portraits occupy about 35% of the frame.
if(!LibraryPortrait) StandOff*=FMath::Min(1.,(4./3.)/Aspect);
Look=FRotator(LocalLook.Pitch,ProductTurn.Yaw+LocalLook.Yaw,0.);
Eye=AimPoint-Look.Vector()*StandOff;
UE_LOG(LogTemp,Display,TEXT("SolarProduct %s WDH_mm=%.2f/%.2f/%.2f parts=%d depth_cm=%.2f"),
    *CaptureLabel,ProductSize.Y,ProductSize.X,ProductSize.Z,PieceCount,StandOff);
