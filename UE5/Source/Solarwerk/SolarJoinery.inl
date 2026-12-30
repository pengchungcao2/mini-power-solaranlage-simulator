    // Included in FSolarPainter. Reserve two local shape keys below the
    // authored work models (10+). The clear sheet uses a non-Nanite plane.
    // Components are owned by the set and follow its Flush/SeeThrough path.
    bool FitWindowGlass(FVector Centre,FVector Span,FQuat Facing)
    {
        constexpr int Key=(4<<24)|0x658495;
        auto& Sheet=Set.Batches.FindOrAdd(Key);
        if(!Sheet)
        {
            auto* Parent=MaterialParent(TEXT("M_Work_lens"));
            if(!Parent || !Set.Plane) return false;
            auto* Surface=UMaterialInstanceDynamic::Create(Parent,&Set);
            if(!Surface) return false;
            Surface->SetVectorParameterValue(TEXT("Color"),FLinearColor(.124f,.224f,.286f));
            Surface->SetScalarParameterValue(TEXT("Roughness"),.088f);
            Surface->SetScalarParameterValue(TEXT("Metallic"),.17f);
            Surface->SetScalarParameterValue(TEXT("Opacity"),.245f);
            Sheet=JoineryComponent(Set.Plane.Get(),Surface,false);
        }
        Queue.FindOrAdd(Key).Emplace(Facing,Centre,Span*.01);
        return true;
    }

    UInstancedStaticMeshComponent* JoineryComponent(UStaticMesh* Mesh,UMaterialInterface* Material,bool Shadows)
    {
        auto* Component=NewObject<UInstancedStaticMeshComponent>(&Set);
        Component->SetupAttachment(Set.GetRootComponent());
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetStaticMesh(Mesh);
        Component->SetCastShadow(Shadows);
        Component->SetMaterial(0,Material);
        Component->RegisterComponent();
        return Component;
    }

    // One gathered linen panel. Creases fan out from the rail, the weighted
    // hem follows the folds and the weave turns with the continuous normal.
    // Authored at 30 x 150 cm here; only instance scales change per window.
    UStaticMesh* DraperyMesh(UMaterialInterface* Fabric)
    {
        constexpr int NX=36,NY=7;
        auto* Mesh=NewObject<UStaticMesh>(&Set,NAME_None,RF_Transient);
        FMeshDescription Desc;
        FStaticMeshAttributes Attr(Desc);
        Attr.Register();
        auto Positions=Attr.GetVertexPositions();
        auto Normals=Attr.GetVertexInstanceNormals();
        auto Tangents=Attr.GetVertexInstanceTangents();
        auto Signs=Attr.GetVertexInstanceBinormalSigns();
        auto UV=Attr.GetVertexInstanceUVs();
        UV.SetNumChannels(1);
        auto Colours=Attr.GetVertexInstanceColors();
        const FName Slot(TEXT("GatheredLinen"));
        const auto Group=Desc.CreatePolygonGroup();
        auto Names=Attr.GetPolygonGroupMaterialSlotNames();
        Names[Group]=Slot;
        auto Fold=[](double U,double V)
        {
            const double Wave=U*24.4+.68*std::sin(U*8.6+V*.77)+.29*std::cos(V*5.2+U*5.);
            const double Drop=1.-V;
            const double X=(2.12+.32*Drop)*std::sin(Wave)+.68*std::sin(Wave*.45+Drop);
            const double Y=(U-.5)*(26.+4.*Drop)+.52*std::cos(V*6.6+U*3.);
            const double Z=(V-.5)*150.+Drop*Drop*(.48*std::sin(Wave+.9)+.36*std::cos(U*10.));
            return FVector(X,Y,Z);
        };
        FVertexInstanceID IDs[NY+1][NX+1];
        for(int J=0;J<=NY;++J)
            for(int I=0;I<=NX;++I)
            {
                const double U=double(I)/NX,V=double(J)/NY;
                const auto P=Fold(U,V);
                const auto DU=Fold(U+.002,V)-Fold(U-.002,V);
                const auto DV=Fold(U,V+.002)-Fold(U,V-.002);
                const auto Vertex=Desc.CreateVertex();
                Positions[Vertex]=FVector3f(P);
                const auto ID=Desc.CreateVertexInstance(Vertex);
                IDs[J][I]=ID;
                Normals[ID]=FVector3f(FVector::CrossProduct(DU,DV).GetSafeNormal());
                Tangents[ID]=FVector3f(DU.GetSafeNormal());
                Signs[ID]=1.f;
                UV.Set(ID,0,FVector2f(float(U*.47),float(V*1.65)));
                // Soft folds: a wider swing of the shade drew the panel as
                // separate white and dark strips behind the glass.
                const float Shade=float(.80+.028*P.X-.10*V*V*V);
                Colours[ID]=FVector4f(Shade,Shade,Shade,1.f);
                if(!I || !J) continue;
                const FVertexInstanceID First[]={IDs[J-1][I-1],IDs[J][I-1],ID};
                const FVertexInstanceID Second[]={IDs[J-1][I-1],ID,IDs[J-1][I]};
                Desc.CreateTriangle(Group,MakeArrayView(First));
                Desc.CreateTriangle(Group,MakeArrayView(Second));
            }
        TArray<FStaticMaterial> Slots;
        Slots.Emplace(Fabric,Slot);
        Slots[0].UVChannelData.LocalUVDensities[0]=91.f;
        Slots[0].UVChannelData.bInitialized=true;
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

    void Drapery(FVector Centre,FQuat Facing,double Depth,double W,double H)
    {
        constexpr int Key=(5<<24)|0xc9beaa;
        auto& Panel=Set.Batches.FindOrAdd(Key);
        if(!Panel)
        {
            auto* Parent=MaterialParent(TEXT("M_Work_cloth"));
            if(!Parent) return;
            auto* Fabric=UMaterialInstanceDynamic::Create(Parent,&Set);
            if(!Fabric) return;
            // Unbleached linen, a step below the white of the frame, so the
            // cloth neither glares by day nor shines out of a lit room.
            Fabric->SetVectorParameterValue(TEXT("Color"),FLinearColor(.63f,.78f,.79f));
            Fabric->SetScalarParameterValue(TEXT("Roughness"),.91f);
            auto* Mesh=DraperyMesh(Fabric);
            if(!Mesh) return;
            Panel=JoineryComponent(Mesh,Fabric,true);
        }
        Queue.FindOrAdd(Key).Emplace(Facing,Centre,FVector(Depth,W/30.,H/150.));
    }

    // Compressed interior bays are closed at the back and independent of the
    // cutaway floor plan. One clear sheet sits under the complete set of seals.
    void FurnishOpening(const solar::Home& Home,const FWallJoinery::FOpening& A)
    {
        using namespace solarpaint;
        const bool End=A.Face>=2;
        const double S=A.Face%2?1.:-1.;
        const double Angle=End?S*90.:S<0.?180.:0.;
        const double Plane=End?S*Home.halfWidth:S<0.?Home.front:Home.back;
        const double W=A.W-15.,H=A.H-15.;
        const auto Point=[&](double D,double V,double U)
        { return End?FVector(A.U+V,Plane+S*D,A.Z+U):FVector(Plane+S*D,A.U+V,A.Z+U); };
        const auto Q=FRotator(0.,Angle,0.).Quaternion();
        const auto Face=FRotator(-90.,Angle,0.).Quaternion();
        if(A.Entry)
        {
            FitWindowGlass(Point(8.65-WindowSetback,A.W*.328,0.),FVector(A.H-17.,.217*A.W,1.),Face);
            return;
        }
        FitWindowGlass(Point(SashGlass-WindowSetback,0.,0.),FVector(H+.6,W+.6,1.),Face);
        const double BackDepth=RoomBack-WindowSetback-1.;
        // The inside edge of a framed opening is shaded, not the outdoor
        // stucco. A deep ledge carries the occasional indoor plant.
        // The lining stands a quarter of a centimetre behind the rubber seal.
        // Flush with it, the two shared a strip of the reveal behind the glass
        // and flickered at every window.
        const double Seat=-H*.5-.25;
        const double Mid=-(RoomBack+WindowSetback)*.5;
        for(double Side:{-1.,1.})
        {
            Part(Point(Mid,Side*(W*.5+3.25),0.),FVector(BackDepth+1.6,6.,H+8.),0x696b66,Q);
            Part(Point(Mid,0.,Side*(H*.5+2.2)),FVector(BackDepth+1.87,W+.5,3.9),Side<0.?0xaba9a4:0x696b66,Q);
        }
        // Keep one side of selected living-room windows open. The fanlight
        // continues over the folds, without a second layer of false mullions.
        // SolarDrapery.h places each panel: behind frame and glass, inside
        // the lining at the sides, head and sill, off the centre post and
        // clear of whatever stands on the sill.
        const bool Accessible=A.H>216.;
        const bool Sill=!Accessible && A.Face<2 && W>=114.;
        const bool Planted=Sill && A.Room%3!=2;
        const double LedgeAt=!Sill?0.:Planted?(A.Room%2?.163:-.175)*W:(A.Room%2?-.21:.19)*W;
        const double LedgeRadius=!Sill?0.:Planted?solar::drapery::PlantRadius:solar::drapery::JugRadius;
        for(double Side:{-1.,1.})
        {
            const auto Hung=solar::drapery::hang(W,H,A.Room,Side,Accessible,LedgeAt,LedgeRadius);
            if(!Hung.hung) continue;
            Drapery(Point(solar::drapery::Depth,Hung.centre,Hung.lift),Q,Hung.scale,Hung.width,Hung.height);
        }
        if(!End)
        {
            // The lever and spindle are now inside the glazing.
            Part(Point(-18.,2.15,-7.),FVector(2.4,2.1,7.5),Iron,Q);
            Part(Point(-20.,2.15,-7.),FVector(2.1,1.4,1.4),Alloy,Q);
            Part(Point(-21.22,2.15,-12.),FVector(1.48,1.56,11.8),Zinc,Q);
        }
        if(Planted)
        {
            const double Position=LedgeAt;
            const int Pot=A.Room%2?0xaba9a4:0x6a6b69;
            const auto Ground=Point(-32.8,Position,Seat);
            const auto Up=FVector::UpVector;
            Beam(Ground,Ground+Up*13.,14.,Pot,true);
            Beam(Ground+Up*11.7,Ground+Up*14.35,15.72,Pot,true);
            Beam(Ground+Up*14.,Ground+Up*14.62,13.07,0x60432d,true);
            Model(98,Ground+Up*14.3,FRotator(0.,A.Room*47.,0.).Quaternion(),FVector(.326,.326,.56));
        }
        else if(Sill)
        {
            // Ledges without a plant carry a glazed jug, off centre.
            const auto Ground=Point(-32.8,LedgeAt,Seat);
            const auto Up=FVector::UpVector;
            Beam(Ground,Ground+Up*11.,8.4,0x8f968f,true);
            Beam(Ground+Up*10.6,Ground+Up*15.4,4.6,0x8f968f,true);
            Beam(Ground+Up*15.,Ground+Up*16.,5.6,0x7d7a70,true);
        }
        // The room behind is no flat sheet: a dim ceiling zone and one or
        // two pieces of furniture stand as silhouettes a hand's breadth in
        // front of the rear surface. By day they are a shade apart from it,
        // after dark they stand black against the lit wall. All of it stays
        // behind the drapery and the ledge, inside the lining.
        constexpr int Deep=0x383c3e,MidTone=0x655f57,Soft=0x9b8a74,Shade=0xe6d7b6;
        const double Rest=-H*.5+.3,Top=H*.5-.3,Reach=W*.5-1.;
        // Every piece stands half a centimetre into the rear surface. With
        // all backs on one free plane just in front of it, pieces of two
        // tones shared that plane wherever they overlapped.
        const auto Piece=[&](double V,double U,double Thick,double Wide,double Tall,int Tone)
        { Part(Point(-46.5+(Thick+.9)*.5,V,U),FVector(Thick+.9,Wide,Tall),Tone,Q); };
        // Ceiling zone in two steps, each a little further forward.
        Piece(0.,Top-H*.03,.5,2.*Reach,H*.06,Deep);
        Piece(0.,Top-H*.085,.3,2.*Reach,H*.05,MidTone);
        const double Lean=A.Room%2?1.:-1.;
        switch(((A.Room%4)+4)%4)
        {
        case 0:
        {
            // Sideboard with a table lamp.
            const double Wide=W*.56,Tall=std::min(H*.3,72.);
            Piece(Lean*(Reach-Wide*.5-4.),Rest+Tall*.5,3.6,Wide,Tall,MidTone);
            Piece(Lean*(Reach-Wide*.5-4.),Rest+Tall+.9,4.,Wide+3.,1.8,Soft);
            const double Post=Lean*(Reach-Wide*.28-4.);
            Piece(Post,Rest+Tall+11.,1.6,2.2,20.,Deep);
            Piece(Post,Rest+Tall+27.,3.2,19.,13.,Shade);
            break;
        }
        case 1:
        {
            // Pendant over a table edge.
            const double Hang=Lean*W*.16,Drop=H*.3;
            Piece(Hang,Top-Drop*.5,.9,.9,Drop,Deep);
            Piece(Hang,Top-Drop-6.,3.4,26.,12.,Shade);
            const double Tall=std::min(H*.22,58.);
            Piece(Hang,Rest+Tall-2.,3.8,W*.62,4.,Soft);
            for(double Leg:{-1.,1.}) Piece(Hang+Leg*W*.27,Rest+(Tall-4.)*.5,2.4,3.6,Tall-4.,MidTone);
            break;
        }
        case 2:
        {
            // Two shelves with a few volumes.
            for(int K=0;K<2;++K)
            {
                const double U=Rest+H*(.42+.24*K);
                Piece(Lean*W*.08,U,3.6,W*.66,2.4,Soft);
                for(int J=0;J<3+K;++J)
                {
                    const double Tall=13.+(J*5+K*3+A.Room)%7;
                    Piece(Lean*W*.08-W*.27+J*5.4+K*W*.2,U+1.2+Tall*.5,3.,4.6,Tall,J%2?MidTone:Deep);
                }
            }
            break;
        }
        default:
        {
            // High back of an armchair and a floor lamp.
            const double Wide=std::min(W*.4,62.),Tall=std::min(H*.46,96.);
            Piece(Lean*(Reach-Wide*.5-6.),Rest+Tall*.5,3.8,Wide,Tall,MidTone);
            // The arms end a finger above the foot of the back, not on its plane.
            Piece(Lean*(Reach-Wide*.5-6.),Rest+Tall*.3+.4,4.4,Wide+9.,Tall*.6-.8,Deep);
            const double Post=-Lean*(Reach-14.);
            const double Pole=std::min(H*.7,150.);
            Piece(Post,Rest+Pole*.5,1.2,1.4,Pole,Deep);
            Piece(Post,Rest+Pole+6.,3.2,21.,14.,Shade);
            break;
        }
        }
    }

    // Keep the entry open through the raised plinth as well as the wall.
    // The thin cast-stone cap has a dark shadow joint directly under it.
    void MasonryPlinth(const solar::Build& B,const solar::Home& Home)
    {
        using namespace solarpaint;
        const double High=B.balcony()?38.:B.roof()?34.:B.wall()?32.:36.;
        const double Depth=Home.back-Home.front,Half=Home.halfWidth;
        const double Front=Home.front,Back=Home.back;
        const auto Band=[&](double Low,double Top,double Lip,int Tone)
        {
            const double Height=Top-Low,Mid=(Top+Low)*.5;
            for(double Side:{-1.,1.})
                Box((Front+Back)*.5,Side*(Half+Lip*.5),Mid,Depth,Lip,Height,Tone);
            Box(Back+Lip*.5,0.,Mid,Lip,2.*(Half+Lip),Height,Tone);
            const auto Run=[&](double L,double R)
            { Box(Front-Lip*.5,(L+R)*.5,Mid,Lip,R-L,Height,Tone); };
            for(int I=0;I<Joinery->Count;++I)
            {
                const auto& A=Joinery->Bay[I];
                if(A.Entry && A.Face==0)
                {
                    Run(-Half-Lip,A.U-A.W*.5-3.7);
                    Run(A.U+A.W*.5+3.7,Half+Lip);
                    return;
                }
            }
            Run(-Half-Lip,Half+Lip);
        };
        Band(.03,High-3.9,1.42,0x92979a);
        Band(High-3.9,High-2.37,1.12,0x6a6b69);
        Band(High-2.37,High,1.94,0x8c9493);
    }

    // Narrow, dark-stained boarding marks the entrance on a stock render
    // façade. All custom F12 finishes retain their own trim and cladding.
    void EntranceBoards(const solar::Home& Home)
    {
        using namespace solarpaint;
        const double Left=Home.doorY()-95.,Right=Home.doorY()+95.;
        const double Head=Joinery->Height-10.;
        const int Charcoal=solar::exterior::boards[5];
        auto Course=[&](double L,double R,double B,double T,double D,int Tone)
        {
            const double Rear=D<.5?-.08:.19;
            // The dark backing stops short of the boards at every opening,
            // so the two cut edges never lie in one plane.
            Joinery->Between(0,L,R,B,T,D<.5?.3:.1,[&](double U,double Z,double W,double H)
            {
                Box(Home.front-(D+Rear)*.5,U,Z,D-Rear,W,H,Tone);
            });
        };
        Course(Left,Right,34.,Head,.32,Dark);
        constexpr int N=20;
        const double Step=(Right-Left)/N;
        for(int I=0;I<N;++I)
        {
            const int Batch=(I*37+I*I*13)%17;
            const int Tone=solar::exterior::tint(Charcoal,Batch<5?-6:Batch>13?5:0);
            const double L=Left+Step*I;
            Course(L+.34,L+Step-.34,34.38,Head-.36,1.54,Tone);
        }
        for(double V:{Left,Right})
            Box(Home.front-.9,V,(34.+Head)*.5,1.66,.92,Head-34.,Dark);
        Box(Home.front-.94,(Left+Right)*.5,Head+.57,2.12,Right-Left+1.1,1.14,Iron);
    }

    void FinishJoinery(const solar::Build& B,const solar::Home& Home)
    {
        MasonryPlinth(B,Home);
        for(int I=0;I<Joinery->Count;++I) FurnishOpening(Home,Joinery->Bay[I]);
        if(B.roof() && !B.design.material && !B.design.facade) EntranceBoards(Home);
        if(!B.upperFloor()) return;
        // Real stems meet the soil. Reuse the planted borders' three meshes
        // in place of the old rows of spheres; no separate window assets.
        for(double Y:{Home.leftBay(),Home.rightBay()})
            for(int K=-3;K<=3;++K)
            {
                const auto At=FVector(Home.front-28.+2.13*std::sin(K*1.7),Y+K*20.8,360.58);
                const auto Q=FRotator(0.,K*137.+Y,0.).Quaternion();
                const double Size=.94+.15*std::sin(K*3.47+Y);
                const int Plant=(K==0 || K==-3 || K==2)?96:K%2?98:97;
                Model(Plant,At,Q,(Plant==96?FVector(.274,.274,.312):Plant==98?FVector(.383,.383,.53):
                     FVector(.27,.27,.25))*Size);
            }
    }
