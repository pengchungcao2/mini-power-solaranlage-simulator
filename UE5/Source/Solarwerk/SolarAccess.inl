    // Included inside FSolarPainter. One telescoping assembly moves from
    // its trestles to the player's hands, then to the two landing pads.
    void AccessLadder(const solar::Build& B,FVector Center,FQuat Rot,double Extension)
    {
        using namespace solarpaint;
        const double Height=B.platform(), Span=std::hypot(108.,Height+56.);
        const double Length=FMath::Lerp(148.,Span,Extension);
        const auto Axis=Rot.GetAxisX(),Across=Rot.GetAxisY(),Normal=Rot.GetAxisZ();
        const auto Foot=Center-Axis*(Length*.5);
        for(double Side:{-1.,1.})
        {
            const auto Base=Foot+Across*(Side*30.);
            Part(Base+Axis*(.5*Length),FVector(Length,6.4,6.4),Alloy,Rot);
            Part(Base+Axis*1.7,FVector(9.,9.1,10.3),Rubber,Rot);
            Part(Base+Axis*11.,FVector(9.4,7.,7.),Gold,Rot);
            Part(Base+Axis*(Length-5.),FVector(9.,7.1,7.1),Gold,Rot);
            Part(Base+Axis*(Length-1.),FVector(3.2,7.5,7.5),Rubber,Rot);
        }
        for(int I=1;I<=B.rungs();++I)
        {
            const double Z=Height*I/B.rungs();
            const double Run=FMath::Lerp(6.+132.*I/(B.rungs()+1.),Span*(Z-4.)/(Height+56.),Extension);
            const auto Seat=Foot+Axis*Run;
            const double Thick=FMath::Lerp(3.1,4.7,Extension);
            Part(Seat,FVector(Thick,65.,9.),I%3?Alloy:Gold,Rot);
            for(double R:{-2.,0.,2.}) Part(Seat+Normal*R+Axis*(Thick*.5+.17),FVector(.34,56.,.68),Iron,Rot);
            for(double Side:{-1.,1.})
                Part(Seat+Across*(30.*Side),FVector(Thick+.5,7.85,9.3),Dark,Rot);
        }
    }

    void AccessSite(const solar::Game& G)
    {
        using namespace solarpaint;
        using solar::Step;
        const auto& B=G.cfg;
        const FVector Store=P(solar::Game::ladderStore());
        if(G.step<=Step::Ladder)
        {
            for(double Side:{-1.,1.})
            {
                const double X=Store.X+54.*Side;
                Box(X,Store.Y,23.,12.,76.,7.,Gold);
                for(double Y:{Store.Y-26.,Store.Y+26.})
                {
                    Box(X,Y,10.,8.,12.,20.,Iron);
                    Box(X,Y,1.7,15.,16.,3.4,Rubber);
                }
            }
            if(!G.holdingLadder && !G.ladderSet) AccessLadder(B,Store,FQuat::Identity,0.);
            if(!G.ladderSet)
                for(double Y:{B.ladderSide()-30.,B.ladderSide()+30.})
                {
                    Box(-104.,Y,1.2,29.,20.,2.4,Dark);
                    Box(-104.,Y,2.7,23.,16.,.7,Mint);
                }
        }
        if(G.step>=Step::Climb)
        {
            const FVector Base(-104.,B.ladderSide(),4.),End(4.,B.ladderSide(),B.platform()+60.);
            AccessLadder(B,(Base+End)*.5,FRotationMatrix::MakeFromXY(End-Base,FVector::RightVector).ToQuat(),1.);
        }
    }
