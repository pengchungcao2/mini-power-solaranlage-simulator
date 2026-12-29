// All editable scenery is generated from the same world-space dimensions
// as the household shade calculation. Templates contain no world assets.
void NeighbourHouse(const solar::Decor& D)
{
    using namespace solarpaint;
    // Keep windows, trim and slate in house-local space. Reuse a template
    // while dragging. The front door faces the lane on its own side.
    const bool Reverse=D.at.u<-1720.;
    const int Style=D.variant%6;
    const int Key=Style+int(Reverse)*6+int(HasLeafCards)*12;
    const FVector Origin(Reverse?-2400.:0.,0.,0.);
    static TMap<int32,TMap<int32,TArray<FTransform>>> Templates;
    auto& HouseParts=Templates.FindOrAdd(Key);
    if(HouseParts.IsEmpty()){
        Swap(Queue,HouseParts);
        const int Floors=Style%3?2:1;
        House(Origin.X,0.,Floors,Style==1?Klinker:0xefe6d4,Style%2?Slate:Brick);
        // Keep the trained plants in the same local template as the wall.
        // They follow a drag or resize and disappear with the house.
        if(Style==0 || Style==3 || Style==4)
            GableVine(Origin.X,0.,Style==3?-1.:1.,Floors,5711+Style*137);
        Swap(Queue,HouseParts);
    }
    const FVector Root(D.at.u,D.at.v,solar::groundLevel(D.at.u,D.at.v));
    const FVector Size(D.depth()/411.,D.width()/505.,D.height()/D.baseHeight());
    if(Root.Z>1.) Box(Root.X,Root.Y,Root.Z*.5,750.*Size.X,944.*Size.Y,Root.Z+1.,0x99928a);
    const bool Uniform=std::abs(Size.X-Size.Z)<.00001;
    for(const auto& Group:HouseParts){
        auto& Out=Queue.FindOrAdd(Group.Key);
        Out.Reserve(Out.Num()+Group.Value.Num());
        for(const auto& Pose:Group.Value){
            const auto Place=Root+(Pose.GetLocation()-Origin)*Size;
            const auto Rotation=Pose.GetRotation();
            if(Uniform){
                Out.Emplace(Rotation,Place,Pose.GetScale3D()*Size);
                continue;
            }
            // Pitch changes when height and ground dimensions are adjusted
            // independently. Follow the actual scaled slope with every roof
            // sheet and gutter, and the long axis of cylindrical drainpipes.
            const auto X=Rotation.GetAxisX()*Size;
            const auto Y=Rotation.GetAxisY()*Size;
            const auto Z=Rotation.GetAxisZ()*Size;
            // The leaf atlas runs along local Y, while the strips beneath
            // it run along X. Preserve both axes' stem attachments.
            const int Shape=Group.Key>>24;
            const auto Facing=Shape==1?FRotationMatrix::MakeFromZX(Z,X).ToQuat():
                Shape==3?FRotationMatrix::MakeFromYX(Y,X).ToQuat():
                FRotationMatrix::MakeFromXY(X,Y).ToQuat();
            // Orthogonalising the frame discards shear. Keep the projected
            // width so tall, narrow houses cannot stretch leaves through
            // adjacent windows or behind the plaster.
            const double Width=Shape==3?FVector::CrossProduct(X,Y).Size()/Y.Size():X.Size();
            Out.Emplace(Facing,Place,Pose.GetScale3D()*FVector(Width,Y.Size(),Z.Size()));
        }
    }
}

void DecorSelection(const solar::Decor& D,bool Selected,bool Valid)
{
    using namespace solarpaint;
    const int Tone=!Valid?OutlineError:Selected?OutlineSelected:OutlineObject;
    const double Depth=D.depth(),Width=D.width(),H=D.height();
    const double Weight=Selected?13.:7.4;
    const bool HousePlot=D.item==solar::Item::House;
    const double Ground=solar::groundLevel(D.at.u,D.at.v);
    auto At=[&](double X,double Y,double Z){return FVector(D.at.u+X,D.at.v+Y,Ground+Z);};
    if(HousePlot){
        for(double X:{-1.,1.})for(double Y:{-1.,1.}){
            const double U=X*(Depth+25.),V=Y*(Width+25.);
            const auto Base=At(U,V,10.);
            const double Span=Selected?1.:.25;
            Beam(Base,At(U*(1.-Span),V,10.),Weight,Tone);
            Beam(Base,At(U,V*(1.-Span),10.),Weight,Tone);
            if(!Selected)continue;
            const auto Edge=At(U,V,D.eavesHeight()+11.);
            Beam(Base,Edge,5.3,Tone);
            Beam(Edge,At(0.,V,H+11.),Weight*.53,Tone);
            Beam(Edge,At(U,0.,D.eavesHeight()+11.),Weight*.53,Tone);
        }
    }else{
        const int Steps=Selected?40:24;
        auto RimPoint=[&](int K){
            const double Angle=K*(2.*UE_PI/Steps);
            return At((Depth+16.)*std::cos(Angle),(Width+16.)*std::sin(Angle),10.);
        };
        for(int K=0;K<Steps;++K)
            if(Selected || K%2==0)Beam(RimPoint(K),RimPoint(K+1),Weight,Tone);
    }
    if(!Selected)return;
    const double X=HousePlot?-Depth-48.:0.,Y=Width+48.;
    Beam(At(X,Y,6.),At(X,Y,H),7.,Tone);
    for(double Z=100.;Z<H-18.;Z+=100.)
        Beam(At(X,Y-8.,Z),At(X,Y+17.,Z),5.,Tone);
    for(double Z:{8.,H})Beam(At(X,Y-22.,Z),At(X,Y+22.,Z),9.,Tone);
    // The top tab remains visible in a straight-down view.
    const auto Tab=At(0.,0.,H+26.);
    for(const auto Axis:{FVector::ForwardVector,FVector::RightVector}){
        Beam(Tab-Axis*42.,Tab+Axis*42.,12.,Tone);
        for(double S:{-1.,1.})for(double Side:{-1.,1.})
            Beam(Tab+Axis*(S*48.),Tab+Axis*(S*25.)+FVector::CrossProduct(Axis,FVector::UpVector)*(Side*17.),10.,Tone);
    }
}

void Scenery(const solar::Game& G)
{
    using namespace solarpaint;
    const auto& Edit=G.environment;
    const auto& B=Edit.active?Edit.draft:G.cfg;
    for(int I=0;I<B.items;++I){
        const auto& D=B.decor[I];
        if(D.rooftop()){
            RoofDetail(B,D);
            continue;
        }
        if(D.item==solar::Item::House)NeighbourHouse(D);
        else Tree(D.at.u,D.at.v,D.height(),D.item==solar::Item::Fir,837+71*(D.variant%solar::Decor::kindStep),D.radius(),D.baseHeight(),D.kind());
        if(Edit.active)DecorSelection(D,I==Edit.selected,B.itemOK(I));
    }
}
