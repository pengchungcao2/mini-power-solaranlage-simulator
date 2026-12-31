// Presentation only. No path from this layer to the PV model, clock or dispatch.
void ASolarSet::SurfaceWeather(float Rain,float Snow,float Flakes,float Overcast,float Sunset)
{
    if(!Sun && DrySurface.IsEmpty()) return;
    const float Cloud=solar::render::Sky(Rain,Flakes,Overcast).cloud;
    // Diffuse, dry overcast. Keep the terrain dry, avoid particle draws and
    // only update the sky scattering on visible transitions.
    const int32 SkyStep=FMath::RoundToInt(8.f*Cloud);
    if(Sun && SkyStep!=CloudKey)
    {
        CloudKey=SkyStep;
        if(auto* Atmosphere=FindComponentByClass<USkyAtmosphereComponent>())
        {
            const float Veil=SkyStep*.125f;
            Atmosphere->SetMieScatteringScale(.0039f+.024f*Veil);
            Atmosphere->SetAerialPespectiveViewDistanceScale(1.65f+1.5f*Veil);
        }
    }
    const int32 Target=FMath::RoundToInt(Rain*24.f)+32*FMath::RoundToInt(Snow*24.f)+1024*FMath::RoundToInt(Cloud*24.f) +
        32768*FMath::RoundToInt(4095.f*Sunset);
    if(Target==SurfaceKey) return;
    SurfaceKey=Target;
    if(Dome)
        if(auto* Sky=Cast<UMaterialInstanceDynamic>(Dome->GetMaterial(0)))
            // Diffuse sky fill is still present under overcast. The disc, however,
            // must disappear behind a fully overcast sky even at high exposure.
            Sky->SetScalarParameterValue(TEXT("WeatherCover"),FMath::Max(Cloud,Overcast));
    // TimeOfDay already composed weather and the sunrise layer during review.
    if(auto* Mist=Sun && !WasReview?FindComponentByClass<UExponentialHeightFogComponent>():nullptr)
    {
        Mist->SetFogDensity((.019f+Cloud*.106f)*solarlook::Scene.FogGain);
        Mist->SetFogHeightFalloff(.28f-.17f*Cloud);
        Mist->SetStartDistance((2050.f-Cloud*1600.f)*solarlook::Scene.FogReach);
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
        // Tree crowns: 61 and above, and the newer trees on 31 to 39 and 59.
        const bool Leafy=Shape>=61 || (Shape>=31 && Shape<=39) || Shape==59;
        if(Shape==90 || Shape==3 || Leafy)
        {
            if(Shape==90)
            {
                // Asphalt and grass share one mesh. The field shader can
                // separate their responses without another terrain pass.
                MID->SetScalarParameterValue(TEXT("Wetness"),Rain);
                MID->SetScalarParameterValue(TEXT("SnowCover"),Snow);
                continue;
            }
            const FLinearColor Shift(1.47f,.97f,1.97f);
            FLinearColor Tone=Ref.Value*FMath::Lerp(FLinearColor::White,Shift,Snow)*(1.f-.19f*Rain);
            Tone.A=1.f;
            MID->SetVectorParameterValue(TEXT("Color"),Tone);
            if(Leafy) MID->SetScalarParameterValue(TEXT("Breeze"),1.f+Rain*.79f+Flakes*.22f);
            continue;
        }
        const auto Cladding=solar::cladding::surface(Ref.Key&0xffffff);
        if(Cladding.wall)
        {
            // Rain wets a porous wall less uniformly than a horizontal slab.
            // Water runs off, and horizontal snow coverage is not a wall mask.
            FLinearColor WetWall=Ref.Value*(1.f-Rain*Cladding.rainLoss);
            WetWall.A=1.f;
            MID->SetVectorParameterValue(TEXT("Color"),WetWall);
            MID->SetScalarParameterValue(TEXT("Roughness"),Cladding.roughness(Ref.Value.A,Rain));
            continue;
        }
        const bool Field=FCString::Strcmp(Kind,TEXT("M_Meadow"))==0;
        const bool Clay=FCString::Strcmp(Kind,TEXT("M_Clay"))==0;
        const bool Wood=FCString::Strcmp(Kind,TEXT("M_Timber"))==0;
        FLinearColor Color=Ref.Value;
        // The clay scan is red. Its daylight compensation for slate
        // overcorrects the blue channel in indirect sunset light only.
        if(Clay && (Ref.Key&0xffffff)==solarpaint::Slate && Sunset>0.f && solarlook::Picture!=1)
            Color*=FMath::Lerp(FLinearColor::White,FLinearColor(1.36f,.72f,.27f),Sunset);
        Color.A=1.f;
        Color=Color*(1.f-(Cladding.dry>0.f?Cladding.rainLoss:Field?.21f:.49f)*Rain);
        const FLinearColor IceTint=Field?FLinearColor(1.61f,1.93f,3.8f):
                                   Clay?FLinearColor(1.44f,3.63f,6.12f):FLinearColor(.88f,.95f,1.08f);
        Color=FMath::Lerp(Color,IceTint,Snow*(Wood?.08f:Clay?(Ref.Value.R>.66f?1.f:.96f):.89f));
        Color.A=1.f;
        MID->SetVectorParameterValue(TEXT("Color"),Color);
        MID->SetScalarParameterValue(TEXT("Roughness"),Cladding.dry>0.f?
            Cladding.roughness(Ref.Value.A,Rain):FMath::Lerp(Ref.Value.A,Field?.64f:.26f,Rain));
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
    static const solar::render::Precipitation<FRandomStream> Pattern;
    const int Count=Winter?Pattern.snow:Pattern.rain;
    const FVector Origin=P(B.center(0));
    const double CentreX=Origin.X*.49+Camera.X*.51;
    const auto Gust=std::sin(Time*.62);
    const FQuat Wind=FQuat::FindBetweenNormals(FVector::UpVector,FVector(-.115,-.186,1.).GetSafeNormal());
    // A repeatable volume in world space. Keep the instance indices stable
    // through occlusion; teleporting the particles at the top resets motion.
    auto Stream=Pattern.glints;
    for(int I=0;I<Count;++I)
    {
        const auto& Drop=Pattern.drops[I];
        const double Speed=Winter && !Ice?74.+61.*Drop.speed:585.+218.*Drop.speed;
        const double Drift=std::fmod(Time*Speed+Drop.drift*Top,Top);
        const double Z=Top-Drift;
        const double Offset=Drop.offset*6.28;
        const double Swing=Winter && !Ice?39.*std::sin(Time*.84+Offset)+Gust*24.:3.*Gust;
        const double X=CentreX+(Drop.x-.5)*Side+(Drift-Top*.5)*.115+Swing;
        const double Y=(Drop.y-.5)*Side+(Drift-Top*.5)*.186+Swing*.83;
        const FVector Point(X,Y,Z);
        double Limit=2.;
        if(X>=H.left && X<=H.right && (std::abs(Y)<H.halfWidth+20. ||
            (B.homeStyle==2 && std::abs(Y-B.twinY())<H.halfWidth+20.))) Limit=H.roofZ(X)+3.;
        if(B.balcony() && X>=0. && X<=H.front && std::abs(Y)<625.) Limit=332.+B.extra();
        const double Near=FMath::Clamp((FVector::DistSquared(Camera,Point)-15400.)/100000.,0.,1.);
        const double Fade=Near*FMath::Clamp((Z-Limit)/24.,0.,1.)*Strength;
        const double Rad=(Winter?.75+1.24*Drop.radius:.24+.21*Drop.radius)*Fade;
        const double Length=Winter?Rad*1.3:Speed*.012*Fade;
        const int Tone=Winter?0xf1f6ff:I%4?0xd3e0ee:0xa8c1d9;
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
                const FVector Offset((.44-.88*Stream.FRand()-.04*T)*B.panelHeight(K),(.48-.96*Stream.FRand())*B.panelWidth(K),B.flex()?.26:1.55);
                Draw.Part(C+Q.RotateVector(Offset),FVector(2.5*S,S,.38*S),0x6a8498,Q,2);
            }
        }
    // Set the particle shadow policy before registration, not after proxy creation.
    Draw.Flush(/*Animate=*/true,/*CastShadows=*/false);
}
