// An opaque globe occludes stars even on its unlit side. Its two hemispheres
// share the terminator. Only the transform changes during accelerated time.
namespace solarmoon
{
static UStaticMesh* Globe(ASolarSet& Owner, UMaterialInterface* Surface)
{
    auto* Mesh=NewObject<UStaticMesh>(&Owner,NAME_None,RF_Transient);
    FMeshDescription Desc;
    FStaticMeshAttributes Attr(Desc);
    Attr.Register();
    auto P=Attr.GetVertexPositions();
    auto N=Attr.GetVertexInstanceNormals();
    auto T=Attr.GetVertexInstanceTangents();
    auto B=Attr.GetVertexInstanceBinormalSigns();
    auto UV=Attr.GetVertexInstanceUVs();
    UV.SetNumChannels(1);
    auto C=Attr.GetVertexInstanceColors();
    auto Names=Attr.GetPolygonGroupMaterialSlotNames();
    TArray<FStaticMaterial> Slots;
    constexpr int Steps=14,Sides=48;
    for(int H=0;H<2;++H)
    {
        const auto Group=Desc.CreatePolygonGroup();
        const FName Slot(H?TEXT("Earthshine"):TEXT("Sunlit"));
        Names[Group]=Slot;
        Slots.Emplace(Surface,Slot);
        Slots.Last().UVChannelData.LocalUVDensities[0]=1.f;
        Slots.Last().UVChannelData.bInitialized=true;
        FVertexInstanceID V[Steps+1][Sides+1];
        for(int J=0;J<=Steps;++J)
        {
            const double Phi=(H?-1.:1.)*UE_DOUBLE_HALF_PI*J/Steps;
            for(int I=0;I<=Sides;++I)
            {
                const double Theta=2.*UE_DOUBLE_PI*I/Sides;
                const FVector3f Normal(float(std::sin(Phi)),float(std::cos(Phi)*std::cos(Theta)),float(std::cos(Phi)*std::sin(Theta)));
                const auto Vertex=Desc.CreateVertex();
                P[Vertex]=Normal*100.f;
                const auto Id=Desc.CreateVertexInstance(Vertex);
                V[J][I]=Id;
                N[Id]=Normal;
                T[Id]=FVector3f(0.f,float(-std::sin(Theta)),float(std::cos(Theta)));
                B[Id]=1.f;
                C[Id]=FVector4f(1,1,1,1);
                UV.Set(Id,0,FVector2f(float(I)/Sides,float(J)/Steps));
                if(I && J)
                {
                    auto Face=[&](FVertexInstanceID A,FVertexInstanceID M,FVertexInstanceID D)
                    {
                        const FVertexInstanceID Triangle[]={A,H?D:M,H?M:D};
                        Desc.CreateTriangle(Group,MakeArrayView(Triangle));
                    };
                    Face(V[J-1][I-1],V[J][I],V[J-1][I]);
                    if(J<Steps) Face(V[J-1][I-1],V[J][I-1],V[J][I]);
                }
            }
        }
    }
    Mesh->SetStaticMaterials(Slots);
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bCommitMeshDescription=false;
    Params.bBuildSimpleCollision=false;
    Params.bMarkPackageDirty=false;
    TArray<const FMeshDescription*> Descriptions;
    Descriptions.Add(&Desc);
    return Mesh->BuildFromMeshDescriptions(Descriptions,Params)?Mesh:nullptr;
}

void Place(ASolarSet& Yard,const FVector& Eye,const FVector& Ray,
           const solar::lunar::Position& Body,float Visible)
{
    static const FName Tag(TEXT("SolarLunarDisc"));
    auto* Disc=Yard.FindComponentByTag<UStaticMeshComponent>(Tag);
    if(Visible<=0.f || Body.lit<.002)
    {
        if(Disc && Disc->IsVisible()) Disc->SetVisibility(false);
        return;
    }
    if(!Disc)
    {
        auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Solarwerk/Surfaces/M_Pane.M_Pane"));
        if(!Surface) return;
        auto* Shape=Globe(Yard,Surface);
        if(!Shape) return;
        Disc=NewObject<UStaticMeshComponent>(&Yard,NAME_None,RF_Transient);
        Disc->ComponentTags.Add(Tag);
        Disc->SetupAttachment(Yard.GetRootComponent());
        Disc->SetMobility(EComponentMobility::Movable);
        Disc->SetStaticMesh(Shape);
        Disc->SetCanEverAffectNavigation(false);
        Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Disc->SetGenerateOverlapEvents(false);
        Disc->SetCastShadow(false);
        Disc->bVisibleInReflectionCaptures=false;
        for(int I=0;I<2;++I)
        {
            auto* Side=Disc->CreateDynamicMaterialInstance(I,Surface);
            Side->SetVectorParameterValue(TEXT("Color"),FLinearColor::Black);
            Side->SetVectorParameterValue(TEXT("Interior"),I?FLinearColor(.29f,.38f,.51f):FLinearColor(1.f,.956f,.847f));
            Side->SetScalarParameterValue(TEXT("SkyReturn"),0.f);
            Side->SetScalarParameterValue(TEXT("Roughness"),1.f);
            Side->SetScalarParameterValue(TEXT("Night"),I?.27f:740.f);
        }
        Disc->RegisterComponent();
    }
    if(!Disc->IsVisible()) Disc->SetVisibility(true);
    auto* Face=Cast<UMaterialInstanceDynamic>(Disc->GetMaterial(0));
    if(Face) Face->SetScalarParameterValue(TEXT("Night"),740.f*Visible);
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Ray).GetSafeNormal();
    const FVector Up=FVector::CrossProduct(Ray,Right);
    const auto Limb=Up*std::cos(Body.brightAngle)+Right*std::sin(Body.brightAngle);
    const double Cosine=2.*Body.lit-1.;
    const auto Axis=Limb*std::sqrt(std::max(0.,1.-Cosine*Cosine))-Ray*Cosine;
    // Keep a half-degree disk on the sky, independent of the camera orbit.
    constexpr double Radius=150000.;
    Disc->SetWorldLocationAndRotation(Eye+Ray*Radius,Axis.Rotation());
    Disc->SetWorldScale3D(FVector(Radius*.00459/100.));
}
}
