// Only called on the disposable portrait actor during -SolarCapture=produkte.
// Invoke the same pieces as the installation, unboxing and test-bench views.
// No new meshes, materials, lights or changes to a player's installation.
bool SolarPaintPortrait(ASolarSet& Stage,int Source,int Id,int Variant)
{
    FSolarPainter Painter(Stage);
    solar::Build Item{solar::Site::Garden,0,0,1};
    double Joint=0.,Back=0.;
    if(Source==6)
    {
        if(Id==0) Painter.ParkInverter({0.,0.,0.},true);
        else if(Id==1) Painter.ParkCabinet({0.,0.,0.},true);
        else Painter.ParkContainer({0.,0.,0.},true);
    }
    else if(Source==1)
        Painter.UpgradeModule(FVector::ZeroVector,FQuat::Identity,Id,false,true);
    else if(Source==2)
        Painter.ACStoreUnit(Id,FVector::ZeroVector,FQuat::Identity,false);
    else if(Source==3)
    {
        Item.site=solar::Site::Tile;
        Item.panel=Id;
        // Front laminate on -X, long axis upright, same as the cabinets.
        Painter.Panel(Item,FVector::ZeroVector,FQuat(FVector::RightVector,-UE_PI*.5));
    }
    else if(Source==4)
    {
        // A private one-panel demo can select every trial item, including
        // AC-only storage. No career/save data is loaded or modified.
        auto Bench=MakeUnique<solar::TestBench>();
        auto Home=MakeUnique<solar::Life>();
        solar::Career Access{};
        Access.tools=(1<<solar::Career::brandPass)|(1<<solar::Career::hallPass);
        Bench->setLabPasses(Access);
        Bench->open(Item,solar::Policy::Self,*Home,true,0,1,0,1);
        for(int I=1;I<Bench->choices();++I)
        {
            if(!Bench->cycle(0,1)) return false;
            if(Bench->setup(0).labModel()==&solar::labModels[Id]) break;
        }
        Item=Bench->setup(0);
        if(Item.labModel()!=&solar::labModels[Id]) return false;
        Item.mount={solar::Face::Ground,0.,0.};
        Item.count=0; // no connected PV string or service leads on the stage
        const double Plinth=Item.unit==7?8.:18.;
        const auto Top=Item.unitAt(0.,0.,Plinth+Item.labModel()->height);
        Joint=Top.z-(Id==solar::labIndex("maxxicharge5v2")?11.3:Id==solar::labIndex("hallhyper2000")?7.8:29.6);
        Back=Top.x+.5*Item.labModel()->depth;
        Painter.DeviceBody(Item,nullptr,true,nullptr);
    }
    else
    {
        Item.unit=Id;
        if(Id==solar::mapSeries::first) Item.commissionedMap0=Variant;
        const FSolarPainter::FUpgradeSample Sample{Id,FVector::ZeroVector,FQuat::Identity,false,-1,true};
        Painter.DeviceBody(Item,nullptr,true,&Sample);
    }
    Painter.Flush();

    // Some renderers emit an entire kit in a single call. Select whole
    // instances at the mechanical joint on this copy only. No vertex edits.
    if(Source>=5 || (Source==2 && Id==1) || (Source==4 && (Id==solar::labIndex("maxxicharge5v2") ||
       Id==solar::labIndex("hallhyper2000") || Id==solar::labIndex("pvhub1200") || Id==solar::labIndex("pvhub2000"))))
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Pieces(&Stage);
        for(auto* Mesh:Pieces)
        for(int I=Mesh->GetInstanceCount()-1;I>=0;--I)
        {
            FTransform Local;
            if(!Mesh->GetInstanceTransform(I,Local,false)) return false;
            const auto C=Local.GetLocation();
            bool Keep=false;
            if(Source==6)
            {
                // Exclude the steel posts, concrete foundation and external
                // PCS rack. Keep the cabinet glands and the container doors.
                Keep=Id==0?C.Z>94. && C.X<21.:Id==1?C.Z>16.:C.Z>22. && C.Y<320.;
            }
            else if(Source==5)
            {
                // HIT storage is beside the inverter. A loose LUNA C1
                // begins 36 cm above one E1 in the 7 kWh packing frame.
                Keep=Id==12?C.Y>11.:C.Y>33. && ((C.Z>=39.-4.65)==(Variant==1));
            }
            else if(Source==2) Keep=(C.Z>=19.4)==(Variant==0);
            else
            {
                // The Hyper's short factory leads drop behind the battery.
                const bool Head=C.Z>=Joint || (Id==solar::labIndex("hallhyper2000") && C.X>Back+1.);
                Keep=Head==(Variant==0);
            }
            if(!Keep && !Mesh->RemoveInstance(I)) return false;
        }
    }
    return true;
}
