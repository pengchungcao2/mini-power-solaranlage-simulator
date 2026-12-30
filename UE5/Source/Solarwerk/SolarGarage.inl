// Included inside FSolarPainter. All measurements are cm. The parking frame
// is shared with the camera. Local -X is the nose, -Y the charging side.
struct FGarageBay
{
    FVector Origin;
    FQuat Rotation;
    bool Wall, Curb;
    FVector World(FVector P) const { return Origin+Rotation.RotateVector(P); }
};

static FGarageBay GarageBay(const solar::Build& B)
{
    // Do not relocate any user objects or attach the charger to a window.
    const bool HouseWall=B.roof();
    const double Front=B.house().front;
    auto Free=[&](double X,double Y)
    {
        if(B.gardenCut() && X-252.<B.gardenEdge()) return false;
        auto Overlap=[&](solar::V C,double HX,double HY)
        {
            return C.x+HX>X-252. && C.x-HX<X+258. && C.y+HY>Y-180. && C.y-HY<Y+131.;
        };
        for(int I=0;I<B.items;++I)
        {
            const auto& D=B.decor[I];
            if(D.at.face==solar::Face::Ground && Overlap(B.surface(D.at),D.groundDepth()+14.,D.groundWidth()+14.)) return false;
        }
        const auto Unit=B.unitPos();
        if(Unit.z<175. && Overlap(Unit,52.,63.)) return false;
        if(B.hasPlanters())
            for(double Bed:solar::planter::rows)
                if(Overlap({solar::planter::x,Bed,0.},solar::planter::halfX,solar::planter::halfY+.5)) return false;
        // A rooftop installation can now have a second array on the drive.
        for(int I=0;I<B.count;++I)
        {
            if(B.panelRoof(I)) continue;
            const auto P=B.center(I);
            if(P.z<185. && Overlap(P,B.extent(I,{1.,0.,0.}),B.extent(I,{0.,1.,0.}))) return false;
        }
        return true;
    };
    if(HouseWall)
    {
        // The narrow strips of masonry between the ground-floor windows.
        for(double Y:{10.,-255.,288.})
            if(Free(Front-300.,Y))
                return {FVector(Front-300.,Y,.1),FQuat::Identity,true,false};
    }
    else if(!B.park())
    {
        for(double Y:{-160.,290.,-295.,22.})
            if(Free(-281.,Y))
                return {FVector(-281.,Y,1.7),FQuat::Identity,false,false};
    }
    // A shared bay parallel to the street, with the pedestal on the kerb.
    return {FVector(-1033.,-368.,.5),FRotator(0.,90.,0.).Quaternion(),false,true};
}

static FVector GarageFocus(const solar::Build& B)
{
    // At 52 degrees the car and cable must fit between the two HUD panels
    // (354..1022 on a 1440-wide canvas), including the more distant wall.
    return GarageBay(B).World(FVector(22.,12.,70.));
}

static FVector GarageEye(const solar::Build& B)
{
    return GarageBay(B).World(FVector(-950.,-720.,480.));
}

enum EGarageFinish { EVPaint, EVGlass, EVTrim, EVBright, EVLens, EVRed, EVTire, EVFinishCount };
// Body colour of the car, shared by the mesh, its caps and the stand-in.
static constexpr int EVCoat=0x7e8c91;

// Each patch shares its vertices and smooth normals up to the panel edge.
// Use a common section for all the boundaries, including the glazing.
template<class Submit>
static void GaragePanels(Submit&& Patch)
{
    auto Sq=[](double A){ return A*A; };
    auto Mix=[](double A,double B,double T){ return A+(B-A)*T; };
    auto Belt=[&](double X)
    {
        return 95.+.029*X-.00124*Sq(std::max(0.,-X-118.))-.00078*Sq(std::max(0.,X-141.));
    };
    auto Half=[&](double X,double Z)
    {
        const double D=std::max(0.,std::abs(X)-172.)/43.;
        const double Flare=std::max(0.,1.-Sq((std::abs(X)-137.)/54.));
        return 88.+Flare*2.7-23.*D*D*D-.0028*Sq(std::max(0.,48.-Z))
              -.011*Sq(std::max(0.,Z-Belt(X)+19.))-.75*std::exp(-Sq((Z-Belt(X)+25.)/4.));
    };
    auto Skin=[&](double X,double T,double Z)
    {
        const double K=std::clamp((std::abs(X)-178.)/37.,0.,1.);
        const double Inset=4.5*T*T+4.*Sq(std::max(0.,(31.-Z)/15.))+
            2.8*Sq(std::max(0.,(Z-Belt(X)+9.)/9.));
        return FVector(X-(X<0.?-1.:1.)*K*K*Inset,T*Half(X,Z),Z);
    };
    auto Deck=[&](double X,double T)
    {
        return Skin(X,T,Belt(X))+FVector(0.,0.,(1.-T*T)*(3.1+1.6*std::exp(-Sq((std::abs(T)-.7)/.10))));
    };
    auto Crown=[&](double X,double T)
    {
        const double Bow=1.-Sq((X-23.)/86.);
        return FVector(X,T*(63.+3.6*Bow),145.+5.7*Bow+(1.-T*T)*4.6);
    };
    auto Cabin=[&](double U,double V,double T)
    {
        const FVector A=Deck(Mix(-133.,185.,U),T);
        const FVector C=Crown(Mix(-52.,105.,U),T);
        const double Curve=4.*V*(1.-V);
        return A+(C-A)*V+FVector((U-.5)*12.*Curve,T*4.6*Curve,5.7*Curve);
    };
    const FVector Up(0.,0.,1.);
    for(double S:{-1.,1.})
    {
        const FVector Side(0.,S,0.),End(S,0.,0.);
        auto Strip=[&](int Mat,double A,double C,double D,double E,int N,int M)
        {
            Patch(Mat,N,M,Side,[&](double U,double V){ return Cabin(Mix(A,C,U),Mix(D,E,V),S); });
        };
        // Belt trim, pillar reveals, side glazing and roof cant rail.
        Strip(EVBright,0.,1.,0.,.031,34,1);
        Strip(EVTrim,0.,1.,.031,.066,34,1);
        Strip(EVPaint,0.,.052,.066,.938,3,14);
        Strip(EVGlass,.052,.455,.066,.938,16,14);
        Strip(EVTrim,.455,.499,.066,.938,2,14);
        Strip(EVGlass,.499,.817,.066,.938,12,14);
        Strip(EVTrim,.817,.832,.066,.938,2,14);
        Strip(EVGlass,.832,.914,.066,.938,4,14);
        Strip(EVPaint,.914,1.,.066,.938,4,14);
        Strip(EVPaint,0.,1.,.938,1.,34,2);
        // All four wheel openings are cut out, with a returned lip and
        // a curved, recessed liner behind the tyre.
        auto Sides=[&](double A,double C,int Count)
        {
            Patch(EVPaint,Count,22,Side,[&](double U,double V)
            {
                const double X=Mix(A,C,U);
                return Skin(X,S,Mix(17.,Belt(X),V));
            });
        };
        Sides(-215.,-175.,16);
        Sides(-99.,99.,32);
        Sides(175.,215.,16);
        for(double Axle:{-137.,137.})
        {
            auto Arch=[&](double U,double Radius)
            {
                const double Angle=UE_PI*U;
                return FVector(Axle+Radius*std::cos(Angle),0.,34.+Radius*std::sin(Angle));
            };
            Patch(EVPaint,32,14,Side,[&](double U,double V)
            {
                const auto A=Arch(U,38.);
                return Skin(A.X,S,Mix(A.Z,Belt(A.X),V));
            });
            Patch(EVTrim,32,2,Side,[&](double U,double V)
            {
                const auto A=Arch(U,35.+3.2*V);
                return Skin(A.X,S,A.Z)+Side*(1.4-V);
            });
            Patch(EVTrim,32,2,-Up,[&](double U,double V)
            {
                const auto A=Arch(U,35.);
                return Skin(A.X,S,A.Z)+Side*(1.4-30.*V);
            });
            for(double Dir:{-1.,1.})
                Patch(EVTrim,2,3,Side,[&](double U,double V)
                {
                    return Skin(Axle+Dir*(35.+3.2*U),S,17.+17.*V)+Side*(1.4-U);
                });
        }
        for(double U:{.172,.475,.787})
        {
            Patch(EVTrim,1,18,Side,[&](double A,double V)
            {
                const double X=Mix(-133.,185.,U)+.58*(A-.5)-4.*(1.-V);
                return Skin(X,S,Mix(19.,Belt(X),V))+Side*.19;
            });
        }
        for(double X:{4.,97.})
        {
            Patch(EVTrim,10,3,Side,[&](double U,double V)
            {
                const double H=X+17.*(U-.5);
                return Skin(H,S,Belt(H)-10.+(V-.5)*(2.2+1.1*std::sin(UE_PI*U)))+Side*.38;
            });
        }
        Patch(EVPaint,24,24,Up,[&](double U,double V)
        {
            return Deck(S<0.?Mix(-215.,-133.,U):Mix(185.,215.,U),2.*V-1.);
        });
        auto Screen=[&](int Mat,double A,double C,int N)
        {
            Patch(Mat,24,N,End+Up,[&](double U,double V){ return Cabin(S<0.?0.:1.,Mix(A,C,V),2.*U-1.); });
        };
        Screen(EVTrim,0.,.044,2);
        Screen(EVGlass,.044,.951,18);
        Screen(EVTrim,.951,1.,2);
        auto Face=[&](double T,double V,double Lift)
        {
            auto P=Skin(215.*S,T,Mix(17.,Belt(215.*S),V));
            P.Z+=(Deck(215.*S,T).Z-Belt(215.*S))*V;
            return P+End*Lift;
        };
        Patch(EVPaint,36,22,End,[&](double U,double V){ return Face(2.*U-1.,V,0.); });
        auto Fascia=[&](int Mat,double Extent,double H,double D,double Offset)
        {
            Patch(Mat,28,5,End,[&](double U,double V)
            {
                return Face((2.*U-1.)*Extent*(1.-.065*V),H+V*D,Offset);
            });
        };
        Fascia(EVTrim,.995,.0,.074,.65);
        Fascia(EVTrim,.77,.085,.273,.7);
        Fascia(EVBright,.72,.093,.019,1.1);
        for(int I=0;I<3;++I) Fascia(EVTire,.69,.15+.069*I,.015,1.1);
        Fascia(EVTrim,.998,.672,.183,.84);
        Fascia(S<0.?EVBright:EVRed,.985,.804,.025,1.23);
        // A single continuous light signature wraps round each corner.
        for(double Sign:{-1.,1.})
        {
            for(int Layer=0;Layer<3;++Layer)
            {
                const int Finish=!Layer?EVTrim:S>0.?EVRed:Layer==1?EVBright:EVLens;
                Patch(Finish,12,3,End,[&](double U,double V)
                {
                    const double Base=!Layer?.672:Layer==1?.697:.792;
                    return Face(Sign*(.46+.54*U),Base+V*(!Layer?.183:.048),1.1+Layer*.52);
                });
                Patch(Finish,14,3,End+FVector(0.,Sign,0.),[&](double U,double V)
                {
                    const double X=S*(215.-U*34.);
                    const double Base=!Layer?.672:Layer==1?.697:.792;
                    const double Z=Mix(17.,Belt(X),Mix(Base+V*(!Layer?.183:.048),.89,U*.975));
                    return Skin(X,Sign,Z)+(End*(1.-U)+FVector(0.,Sign*(.12+U),0.))*(1.1+Layer*.52);
                });
            }
        }
    }
    Patch(EVPaint,28,24,Up,[&](double U,double V){ return Crown(Mix(-52.,105.,U),2.*V-1.); });
    Patch(EVGlass,24,24,Up,[&](double U,double V)
    {
        return Crown(Mix(-44.,89.,U),1.76*V-.88)+Up*.27;
    });
}

// Runtime-only mesh; no editor asset, collision cook or disk cache. Each
// ASolarSet keeps one reference in WorkModels across daily state changes.
UStaticMesh* GarageBody()
{
    auto* Parent=solarpaint::Material(TEXT("M_Surface"));
    if(!Parent) Parent=Set.Surface.Get();
    if(!Parent) return nullptr;
    auto* Mesh=NewObject<UStaticMesh>(&Set,NAME_None,RF_Transient);
    if(!Mesh) return nullptr;
    FMeshDescription Desc;
    FStaticMeshAttributes Attr(Desc);
    Attr.Register();
    Desc.ReserveNewVertices(16000);
    Desc.ReserveNewVertexInstances(16000);
    Desc.ReserveNewEdges(42000);
    Desc.ReserveNewTriangles(26000);
    Desc.ReserveNewPolygons(26000);
    auto Positions=Attr.GetVertexPositions();
    auto Normals=Attr.GetVertexInstanceNormals();
    auto Tangents=Attr.GetVertexInstanceTangents();
    auto Signs=Attr.GetVertexInstanceBinormalSigns();
    auto UVs=Attr.GetVertexInstanceUVs();
    UVs.SetNumChannels(1);
    auto Colors=Attr.GetVertexInstanceColors();
    auto Names=Attr.GetPolygonGroupMaterialSlotNames();
    FPolygonGroupID Groups[EVFinishCount];
    TArray<FStaticMaterial> Slots;
    struct FFinish { int32 Ink; float Rough, Metal; };
    const FFinish Palette[EVFinishCount]={
        // Matt, low-saturation coat: a grey with a little blue, a third of
        // the earlier metal share and twice its roughness, so the car is a
        // quiet volume beside the house and no glossy toy. Trim in satin
        // instead of chrome, glass without the blue cast, calmer lenses.
        {EVCoat,.46f,.22f},{0x1b262d,.12f,.35f},{0x15191c,.42f,.10f},
        {0x8e979c,.38f,.55f},{0xdfe6e8,.22f,.08f},{0x9c2a30,.26f,.15f},{0x23272a,.72f,0.f}
    };
    for(int I=0;I<EVFinishCount;++I)
    {
        const auto& F=Palette[I];
        const int32 C=F.Ink;
        auto* MID=UMaterialInstanceDynamic::Create(Parent,Mesh);
        if(!MID) return nullptr;
        MID->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor(uint8(C>>16),uint8(C>>8),uint8(C),255)));
        MID->SetScalarParameterValue(TEXT("Roughness"),F.Rough);
        MID->SetScalarParameterValue(TEXT("Metallic"),F.Metal);
        const FName Slot(*FString::Printf(TEXT("Garage_%d"),I));
        Slots.Emplace(MID,Slot);
        Groups[I]=Desc.CreatePolygonGroup();
        Names[Groups[I]]=Slot;
    }
    double DensityArea[EVFinishCount]={},Weighted[EVFinishCount]={};
    TArray<FVector> Pts;
    TArray<FVertexInstanceID> IDs;
    auto AddPatch=[&](int Mat,int NX,int NY,FVector Out,const auto& Sample)
    {
        const int Stride=NX+1;
        Pts.Reset(Stride*(NY+1));
        IDs.Reset(Stride*(NY+1));
        for(int J=0;J<=NY;++J)
            for(int I=0;I<=NX;++I)
                Pts.Add(Sample(double(I)/NX,double(J)/NY));
        // UE uses clockwise winding. Choose the sign once at the centre,
        // keeping normals smooth as an arch turns through 180 degrees.
        const int K=NX/2+(NY/2)*Stride;
        const double Flip=FVector::DotProduct(FVector::CrossProduct(Pts[K+Stride]-Pts[K],Pts[K+1]-Pts[K]),Out)<0.?-1.:1.;
        for(int J=0;J<=NY;++J)
            for(int I=0;I<=NX;++I)
            {
                const int Index=I+J*Stride;
                const auto DU=Pts[Index+(I<NX)]-Pts[Index-(I>0)];
                const auto DV=Pts[Index+(J<NY?Stride:0)]-Pts[Index-(J>0?Stride:0)];
                const auto Vtx=Desc.CreateVertex();
                Positions[Vtx]=FVector3f(Pts[Index]);
                const auto Id=Desc.CreateVertexInstance(Vtx);
                IDs.Add(Id);
                Normals[Id]=FVector3f(FVector::CrossProduct(DV,DU).GetSafeNormal()*Flip);
                Tangents[Id]=FVector3f(DU.GetSafeNormal());
                Signs[Id]=float(-Flip);
                UVs.Set(Id,0,FVector2f(float(I)/float(NX),float(J)/float(NY)));
                Colors[Id]=FVector4f(1.f,1.f,1.f,1.f);
                if(!I || !J) continue;
                const auto A=IDs[Index-Stride-1],C=IDs[Index];
                const auto B=IDs[Index-(Flip>0.?Stride:1)],D=IDs[Index-(Flip>0.?1:Stride)];
                const FVertexInstanceID Tri1[]={A,B,C},Tri2[]={A,C,D};
                Desc.CreateTriangle(Groups[Mat],MakeArrayView(Tri1));
                Desc.CreateTriangle(Groups[Mat],MakeArrayView(Tri2));
                // The runtime mesh uses a full unit UV square per patch.
                const FVector Diag=Pts[Index]-Pts[Index-Stride-1];
                const double Area=.5*(FVector::CrossProduct(Diag,Pts[Index-1]-Pts[Index-Stride-1]).Size()+
                                      FVector::CrossProduct(Diag,Pts[Index-Stride]-Pts[Index-Stride-1]).Size());
                DensityArea[Mat]+=Area;
                Weighted[Mat]+=Area*FMath::Sqrt(Area*NX*NY);
            }
    };
    GaragePanels(AddPatch);
    // FastBuild skips the editor's UV density pass. Initialize the sole
    // populated channel before publishing the slots to the streaming manager.
    for(int I=0;I<EVFinishCount;++I)
    {
        auto& Info=Slots[I].UVChannelData;
        Info.LocalUVDensities[0]=DensityArea[I]>0.?float(Weighted[I]/DensityArea[I]):1.f;
        Info.bInitialized=true;
    }
    Mesh->SetStaticMaterials(Slots);
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bCommitMeshDescription=false;
    Params.bBuildSimpleCollision=false;
    Params.bMarkPackageDirty=false;
    TArray<const FMeshDescription*> Descriptions;
    Descriptions.Add(&Desc);
    if(!Mesh->BuildFromMeshDescriptions(Descriptions,Params)) return nullptr;
    return Mesh;
}

// The indicator participates in the same instance clearing as the car, so a
// scene change cannot leave a light behind. No extra light or tick component.
void GarageLED(FVector P,FQuat Q,int32 Ink,FVector Size)
{
    const int32 Key=Ink; // unique cube colours reserved for the station
    auto& Slot=Set.Batches.FindOrAdd(Key);
    if(!Slot)
    {
        auto* Parent=solarpaint::Material(TEXT("M_Pane"));
        if(Parent && Set.Cube)
        {
            auto* Led=NewObject<UInstancedStaticMeshComponent>(&Set);
            auto* Mat=UMaterialInstanceDynamic::Create(Parent,Led);
            if(Mat)
            {
                const auto Color=FLinearColor::FromSRGBColor(FColor(uint8(Ink>>16),uint8(Ink>>8),uint8(Ink),255));
                Mat->SetVectorParameterValue(TEXT("Color"),Color);
                Mat->SetVectorParameterValue(TEXT("Interior"),Color*6.f);
                Mat->SetScalarParameterValue(TEXT("Night"),1.f);
                Led->SetupAttachment(Set.GetRootComponent());
                Led->SetMobility(EComponentMobility::Movable);
                Led->SetCanEverAffectNavigation(false);
                Led->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Led->SetGenerateOverlapEvents(false);
                Led->SetStaticMesh(Set.Cube.Get());
                Led->SetCastShadow(false);
                Led->SetMaterial(0,Mat);
                Led->RegisterComponent();
                Slot=Led;
            }
        }
    }
    Part(P,Size,Ink,Q);
}

void Garage(const solar::Build& B,bool AtHome,bool Plugged,bool Charging)
{
    using namespace solarpaint;
    const auto Bay=GarageBay(B);
    const auto Q=Bay.Rotation;
    const bool Connected=AtHome && Plugged;
    const int32 Status=Connected?(Charging?0x2dffb3:0x61b8ff):0xffb449;
    auto Block=[&](FVector P,FVector Scale,int32 Ink,FQuat R=FQuat::Identity,int Shape=0)
    {
        Part(Bay.World(P),Scale,Ink,Q*R,Shape);
    };
    auto Orb=[&](FVector P,FVector Size,int32 Ink){ Block(P,Size,Ink,FQuat::Identity,2); };
    auto Rod=[&](FVector A,FVector C,double D,int32 Ink,bool Round=true)
    {
        Beam(Bay.World(A),Bay.World(C),D,Ink,Round);
    };
    auto Cord=[&](FVector A,FVector C,FVector D,FVector E)
    {
        FVector Prev=A;
        for(int I=1;I<=20;++I)
        {
            const double T=I/20.,U=1.-T;
            const auto Next=A*(U*U*U)+C*(3.*T*U*U)+D*(3.*T*T*U)+E*(T*T*T);
            const auto Extra=(Next-Prev).GetSafeNormal()*.22;
            Rod(Prev-Extra,Next+Extra,2.1,Graphite);
            Prev=Next;
        }
    };
    if(!Bay.Curb && !Bay.Wall)
    {
        // Permeable pavers, with a flush edge instead of a raised platform.
        Block({0.,-23.,-1.6},{498.,298.,2.55},0x747573);
        for(int I=0;I<10;++I)
            for(int J=0;J<6;++J)
                Block({(I-4.5)*49.8,(J-2.5)*49.6-23.,-.55},{49.2,49.,1.1},
                    (I*13+J*7)%5<2?0xa2a4a4:0xaba9a4);
    }
    const double CX=Bay.Wall?292.:225.;
    constexpr double CY=-151.;
    auto Wall=[&](double X,double Y,double Z){ return FVector(CX+X,CY+Y,Z); };
    if(!Bay.Wall)
    {
        Block(Wall(9.,0.,1.6),{22.,27.,3.2},Iron);
        Block(Wall(9.,0.,72.),{9.,14.,140.},Dark);
        Block(Wall(9.,0.,142.),{10.,15.,1.8},Alloy);
        Block(Wall(4.4,0.,54.),{.45,7.,100.},Iron);
        for(double X:{1.,17.}) for(double Y:{-10.,10.})
            Rod(Wall(X,Y,3.),Wall(X,Y,4.2),2.,Alloy);
    }
    else
    {
        Rod(Wall(6.,0.,1.),Wall(6.,0.,112.),2.2,Iron);
        for(double Z:{19.,62.,101.}) Block(Wall(6.,0.,Z),{4.,4.,1.8},Alloy);
    }
    // A soft-edged two-piece case, gasket, reader and illuminated light bar.
    Block(Wall(4.,0.,125.),{8.,23.,34.},Graphite);
    Block(Wall(-.3,0.,125.),{9.6,22.,37.},White);
    Block(Wall(-.3,0.,125.),{9.6,26.,33.},White);
    for(double Y:{-11.,11.}) for(double Z:{108.5,141.5})
        Rod(Wall(-5.1,Y,Z),Wall(4.5,Y,Z),4.,White);
    Block(Wall(-5.36,0.,125.),{.7,22.,33.},Dark);
    Block(Wall(-5.91,0.,126.),{.63,20.,30.5},Graphite);
    Block(Wall(-6.3,0.,136.),{.6,17.,3.1},Encapsulant);
    GarageLED(Bay.World(Wall(-6.74,0.,136.)),Q,Status,FVector(.7,15.4,1.55));
    Rod(Wall(-6.2,0.,125.),Wall(-6.6,0.,125.),8.1,Iron);
    Rod(Wall(-6.5,0.,125.),Wall(-6.8,0.,125.),7.45,Rim);
    for(int I=0;I<3;++I) Block(Wall(-6.92,-1.+I,125.),{.24,.39,1.+I*.65},Alloy);
    Rod(Wall(-1.,0.,108.),Wall(-1.,0.,101.5),4.6,Rubber);
    if(Connected)
    {
        // The socket lives on the rear quarter above the wheel arch. The
        // bend clears the tyre and deliberately stays off the paving.
        Cord(Wall(-1.,0.,102.),Wall(-1.,0.,-8.),{158.,-152.,-7.},{158.,-120.,67.});
        Rod({158.,-120.,66.},{158.,-116.,74.},4.6,Rubber);
        Rod({158.,-116.,73.},{158.,-108.,84.},7.,White);
        Rod({158.,-110.,84.},{158.,-95.,84.},8.,White);
        Rod({158.,-97.,84.},{158.,-90.6,84.},7.,Rubber);
    }
    else
    {
        // A stored tether with two full turns and the plug in its holster.
        Block(Wall(-5.,0.,99.),{15.,11.,3.},Iron);
        Block(Wall(-12.,0.,101.),{2.,11.,6.},Iron);
        const auto Coil=[&](double T)
        {
            return Wall(-5.-T*4.5,16.*std::sin(T*4.*UE_PI),73.+29.*std::cos(T*4.*UE_PI));
        };
        Rod(Wall(-1.,0.,102.),Coil(0.),2.1,Graphite);
        auto Prev=Coil(0.);
        for(int I=1;I<=88;++I)
        {
            const auto Next=Coil(I/88.);
            const auto Extra=(Next-Prev).GetSafeNormal()*.22;
            Rod(Prev-Extra,Next+Extra,2.1,Graphite);
            Prev=Next;
        }
        Cord(Prev,Wall(-21.,18.,102.),Wall(-24.,14.,83.),Wall(-22.,0.,99.));
        Rod(Wall(-22.,0.,98.),Wall(-19.,0.,104.),4.6,Rubber);
        Rod(Wall(-19.,0.,103.),Wall(-18.,0.,114.),6.8,White);
        Rod(Wall(-20.,0.,115.),Wall(-10.,0.,115.),8.,White);
        Rod(Wall(-11.,0.,115.),Wall(-5.,0.,115.),7.4,Rubber);
    }
    if(!AtHome) return;
    if(!Set.WorkModels.Contains(119)) Set.WorkModels.Add(119,GarageBody());
    if(!Model(119,Bay.Origin,Q))
    {
        // Same wheelbase, socket and silhouette when runtime mesh creation
        // is unavailable. The charger state remains fully functional.
        Block({0.,0.,55.},{397.,167.,60.},EVCoat);
        Orb({0.,0.,58.},{430.,181.,77.},EVCoat);
        Orb({20.,0.,91.},{316.,164.,117.},Glass);
        Block({23.,0.,145.},{155.,119.,6.},EVCoat);
        for(double S:{-1.,1.})
        {
            Block({S*202.,0.,47.},{17.,129.,42.},EVCoat);
            Block({S*209.,0.,62.},{6.,118.,6.},S<0.?White:0xbe212d);
            Rod({-131.,73.*S,83.},{-54.,58.*S,144.},5.,EVCoat);
            Rod({172.,73.*S,81.},{101.,58.*S,144.},7.,EVCoat);
        }
    }
    // Contact shadows, rocker mouldings and a closed underside.
    Orb({0.,0.,.07},{402.,154.,.39},0x4a4d50);
    Block({0.,0.,20.},{398.,136.,7.},Rim);
    for(double S:{-1.,1.})
    {
        Block({0.,83.3*S,18.},{198.,6.,5.},Dark);
        Block({0.,86.4*S,19.},{183.,.8,1.3},Alloy);
        Rod({-98.,79.*S,94.},{-91.,95.*S,101.},4.1,Graphite);
        Orb({-91.,97.*S,102.},{14.,20.,9.},Graphite);
        Orb({-92.,97.*S,104.},{13.6,19.8,6.6},EVCoat);
        Orb({-85.2,97.*S,102.},{2.,16.,6.6},Alloy);
        for(double Axle:{-137.,137.})
        {
            auto Wheel=[&](double Y,double R=0.,double Angle=0.)
            {
                // Three centimetres further in than before: rim and hub
                // end flush with the lip of the arch instead of standing
                // out of the body like the wheels of a toy.
                return FVector(Axle+R*std::cos(Angle),(Y-3.)*S,34.+R*std::sin(Angle));
            };
            Orb({Axle,78.*S,.12},{56.,29.,.5},0x35383a);
            Rod(Wheel(65.),Wheel(88.8),68.,0x1d2125);
            Rod(Wheel(88.6),Wheel(89.6),64.5,0x24292c);
            Rod(Wheel(89.4),Wheel(90.),61.8,0x1d2125);
            Rod(Wheel(89.8),Wheel(90.5),48.6,Alloy);
            Rod(Wheel(90.3),Wheel(90.8),46.3,Graphite);
            Rod(Wheel(90.7),Wheel(91.),34.5,Iron);
            Rod(Wheel(90.9),Wheel(91.4),24.,Rim);
            for(int J=0;J<5;++J)
            {
                const double A=2.*UE_PI*J/5.+.44;
                Rod(Wheel(91.7,4.,A),Wheel(91.7,22.,A+.29),3.7,Alloy,false);
                Rod(Wheel(91.8,8.,A+.14),Wheel(91.8,22.,A-.09),1.85,Alloy,false);
                Rod(Wheel(93.7,3.8,A),Wheel(94.4,3.8,A),1.4,Rim);
            }
            Rod(Wheel(91.8),Wheel(94.),12.7,Alloy);
            Rod(Wheel(93.9),Wheel(94.5),6.,Dark);
        }
        Block({S*215.,0.,46.},{2.4,54.,12.},Rim);
        Block({S*216.3,0.,46.},{.6,52.,11.},White);
        Block({S*216.65,S*23.6,46.},{.3,4.,10.8},0x224b96);
    }
    if(Connected)
    {
        Rod({158.,-86.,84.},{158.,-91.,84.},16.,Rim);
        Block({170.,-97.,84.},{1.6,17.,15.},EVCoat,FRotator(0.,-11.,0.).Quaternion());
        GarageLED(Bay.World({152.,-91.1,84.}),Q,Status,{1.,.72,4.});
    }
    else
    {
        Rod({158.,-85.,84.},{158.,-89.5,84.},14.6,Iron);
        Rod({158.,-89.4,84.},{158.,-89.9,84.},13.8,EVCoat);
    }
}
