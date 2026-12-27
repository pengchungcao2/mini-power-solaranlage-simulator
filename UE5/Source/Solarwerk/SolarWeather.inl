// Presentation only. No path from this layer to the PV model, clock or dispatch.
void ASolarSet::SurfaceWeather(float Rain,float Snow,float Flakes,float Overcast)
{
    if(!Sun && DrySurface.IsEmpty()) return;
    const float Cloud=FMath::Min(1.f,.72f*Overcast+FMath::Max(Rain,Flakes));
    if(Sun && Cloud>0.f && WasReview)
    {
        // TimeOfDay sets a new absolute intensity every frame, even when paused.
        Sun->SetIntensity(Sun->Intensity*(1.f-.74f*Cloud));
        // Preserve the low sun colour while a passing shower dissipates.
        Sun->SetLightColor(FMath::Lerp(Sun->GetLightColor(),FLinearColor(.82f,.91f,1.f),Cloud));
        if(Ambient && Overcast>0.f) Ambient->SetIntensity(Ambient->Intensity*(1.f+.17f*Overcast));
    }
    // Diffuse, dry overcast. Keep the terrain dry, avoid particle draws and
    // only update the sky scattering on visible transitions.
    const int32 SkyStep=FMath::RoundToInt(8.f*Overcast);
    if(Sun && SkyStep!=CloudKey)
    {
        CloudKey=SkyStep;
        if(auto* Atmosphere=FindComponentByClass<USkyAtmosphereComponent>())
            Atmosphere->SetMieScatteringScale(.0032f+.0024f*float(SkyStep));
    }
    const int32 Target=FMath::RoundToInt(Rain*24.f)+32*FMath::RoundToInt(Snow*24.f)+1024*FMath::RoundToInt(Cloud*24.f);
    if(Target==SurfaceKey) return;
    SurfaceKey=Target;
    if(auto* Mist=Sun?FindComponentByClass<UExponentialHeightFogComponent>():nullptr)
    {
        Mist->SetFogDensity(.013f+Cloud*.137f);
        Mist->SetFogHeightFalloff(.28f-.17f*Cloud);
        Mist->SetStartDistance(3400.f-Cloud*2950.f);
        Mist->SetFogMaxOpacity(.63f+.24f*Cloud);
    }
    for(const auto& Ref:DrySurface)
    {
        const auto* Found=Batches.Find(Ref.Key);
        if(!Found || !Found->Get()) continue;
        auto* MID=Cast<UMaterialInstanceDynamic>((*Found)->GetMaterial(0));
        if(!MID) continue;
        const int32 Shape=Ref.Key>>24;
        const TCHAR* Kind=solarpaint::Finish(Ref.Key&0xffffff);
        // Vertex-painted land and masked foliage respond differently from plaster.
        // Leave darker trees and visible tyre tracks against the bright meadow.
        if(Shape==90 || Shape==3 || Shape>=61)
        {
            FLinearColor Shift=Shape==90?FLinearColor(3.55f,2.38f,5.05f):
                                       FLinearColor(1.47f,.97f,1.97f);
            FLinearColor Tone=Ref.Value*FMath::Lerp(FLinearColor::White,Shift,Snow)*(1.f-.19f*Rain);
            Tone.A=1.f;
            MID->SetVectorParameterValue(TEXT("Color"),Tone);
            if(Shape>=61 && Shape!=90) MID->SetScalarParameterValue(TEXT("Breeze"),1.f+Rain*.79f+Flakes*.22f);
            continue;
        }
        const bool Field=FCString::Strcmp(Kind,TEXT("M_Meadow"))==0;
        const bool Clay=FCString::Strcmp(Kind,TEXT("M_Clay"))==0;
        const bool Wood=FCString::Strcmp(Kind,TEXT("M_Timber"))==0;
        FLinearColor Color=Ref.Value;
        Color.A=1.f;
        Color=Color*(1.f-(Field?.21f:.49f)*Rain);
        const FLinearColor IceTint=Field?FLinearColor(1.61f,1.93f,3.8f):
                                   Clay?FLinearColor(1.44f,3.63f,6.12f):FLinearColor(.88f,.95f,1.08f);
        Color=FMath::Lerp(Color,IceTint,Snow*(Wood?.08f:Clay?(Ref.Value.R>.66f?1.f:.89f):.89f));
        Color.A=1.f;
        MID->SetVectorParameterValue(TEXT("Color"),Color);
        MID->SetScalarParameterValue(TEXT("Roughness"),FMath::Lerp(Ref.Value.A,Field?.64f:.26f,Rain));
    }
}

void ASolarSet::FallingWater(const solar::Build& B,double Time,FVector Camera,float Rain,float Snow,bool Ice)
{
    using namespace solarpaint;
    FSolarPainter Draw(*this);
    const auto H=B.house();
    const bool Winter=Snow>Rain || Ice;
    const double Strength=FMath::Max(Rain,Snow);
    const double Side=FMath::Max(B.large()?3560.:2270.,1.35*FVector::Dist(Camera,P(B.center(0)))),Top=FMath::Max(Camera.Z+295.,H.roofZ(H.ridge())+394.);
    const int Count=Winter?1970:2680;
    const FVector Origin=P(B.center(0));
    const double CentreX=Origin.X*.49+Camera.X*.51;
    const auto Gust=std::sin(Time*.62);
    const FQuat Wind=FQuat::FindBetweenNormals(FVector::UpVector,FVector(-.115,-.186,1.).GetSafeNormal());
    // A repeatable volume in world space. Keep the instance indices stable
    // through occlusion; teleporting the particles at the top resets motion.
    FRandomStream Stream(34761);
    for(int I=0;I<Count;++I)
    {
        const double Speed=Winter && !Ice?74.+61.*Stream.FRand():585.+218.*Stream.FRand();
        const double Drift=std::fmod(Time*Speed+Stream.FRand()*Top,Top);
        const double Z=Top-Drift;
        const double Offset=Stream.FRand()*6.28;
        const double Swing=Winter && !Ice?39.*std::sin(Time*.84+Offset)+Gust*24.:3.*Gust;
        const double X=CentreX+(Stream.FRand()-.5)*Side+(Drift-Top*.5)*.115+Swing;
        const double Y=(Stream.FRand()-.5)*Side+(Drift-Top*.5)*.186+Swing*.83;
        const FVector Point(X,Y,Z);
        double Limit=2.;
        if(X>=H.left && X<=H.right && (std::abs(Y)<H.halfWidth+20. ||
            (B.homeStyle==2 && std::abs(Y-B.twinY())<H.halfWidth+20.))) Limit=H.roofZ(X)+3.;
        if(B.balcony() && X>=0. && X<=H.front && std::abs(Y)<625.) Limit=332.+B.extra();
        const double Near=FMath::Clamp((FVector::DistSquared(Camera,Point)-15400.)/100000.,0.,1.);
        const double Fade=Near*FMath::Clamp((Z-Limit)/24.,0.,1.)*Strength;
        const double Rad=(Winter?1.65+2.18*Stream.FRand():.49+.36*Stream.FRand())*Fade;
        const double Length=Winter?Rad*1.12:Speed*.0165*Fade;
        const int Tone=Winter?0xf1f6ff:I%4?0x93aab9:0x657d8d;
        Draw.Part(Point,FVector(Rad,Rad,Length),Tone,Wind,Winter?2:0);
    }
    // Individual water glints sit just above the panel glass, in panel coordinates.
    if(!Winter)
        for(int K=0;K<B.count;++K)
        {
            const FQuat Q=FSolarPainter::PoseOf(B,K);
            const FVector C=P(B.center(K));
            for(int I=0;I<(B.large()?7:35);++I)
            {
                const double T=std::fmod(Time*.7+Stream.FRand(),1.);
                const double S=.83*Rain*std::sin(T*solar::rad*180.);
                const FVector Offset((.44-.88*Stream.FRand()-.04*T)*B.height(),(.48-.96*Stream.FRand())*B.width(),B.flex()?.26:1.55);
                Draw.Part(C+Q.RotateVector(Offset),FVector(2.5*S,S,.38*S),0x6a8498,Q,2);
            }
        }
    // Set the particle shadow policy before registration, not after proxy creation.
    Draw.Flush(/*Animate=*/true,/*CastShadows=*/false);
}
