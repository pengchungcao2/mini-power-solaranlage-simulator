        // The bedroom models share their dimensions and local transform with
        // the movable versions in the furniture catalogue. Local -X is front.
        auto DoubleBed=[&]()
        {
            const double BaseZ=Custom?0.:.32;
            for(double S:{-1.,1.}) for(double T:{-1.,1.})
                Block(88.*S,69.*T,(18.+BaseZ)*.5,8.,8.,18.-BaseZ,Timber);
            Block(-4.,0.,21.,197.,159.,23.,Timber);
            Block(99.,0.,53.,9.,159.,99.,Oak);
            for(int K=0;K<11;++K) Block(93.,-70.+14.*K,67.,6.,12.8,63.,Forest);
            Block(-3.,0.,39.,196.,154.,19.,IvoryCloth);
            const int Quilt=Upper?0xa9bbc0:Sage;
            // Keep the soft edges inside the same 157 cm footprint as the quilt.
            Block(-32.,0.,49.,140.,145.,12.,Quilt);
            for(double S:{-1.,1.})
                Beam(At(-101.5,72.5*S,49.),At(37.5,72.5*S,49.),12.,Quilt,true);
            Block(30.,0.,55.,24.,156.,6.,Linen);
            for(double S:{-1.,1.})
            {
                Part(At(65.,39.*S,56.),FVector(44.,72.,18.),IvoryCloth,
                     Turn*FRotator(-9.,S*2.,0.).Quaternion(),2);
                Part(At(46.,39.*S,61.),FVector(19.,48.,19.),S>0.?Clay:Oat,
                     Turn*FRotator(-3.,S*5.,0.).Quaternion(),2);
            }
            Block(-65.,0.,56.,51.,156.,3.,Upper?Forest:Teal);
            for(int K=0;K<6;++K) Block(-84.+K*7.,0.,57.7,1.4,155.,.45,Linen);
        };
        auto Wardrobe=[&]()
        {
            Block(4.,0.,103.,69.,158.,206.,Timber);
            for(int K=0;K<3;++K)
            {
                Block(-33.,-52.+52.*K,106.,5.,50.8,191.,K==1?Oat:Linen);
                for(double Z:{83.,119.}) Block(-35.75,-36.+52.*K,Z,.5,2.,2.,Brass);
                Block(-38.,-36.+52.*K,101.,4.,2.,45.,Brass);
            }
        };
        if(!Custom)
        {
            const auto Axis=FRotator(0.,Living?0.:180.,0.).Quaternion();
            const auto Corner=FVector(Living?0.:solar::apartment::mirrorX,0.,0.);
            auto Frame=[&](double X,double Y,double Angle=0.)
            {
                Offset=Corner+Axis.RotateVector(FVector(X,Y,0.));
                Turn=Axis*FRotator(0.,Angle,0.).Quaternion();
            };
            Frame(847.,-443.,-90.);
            // End the rug just beyond the frame, short of the bedside
            // cabinet. On the other floor the entire suite is mirrored.
            Block(0.,0.,.16,212.,166.,.32,Linen);
            for(int K=0;K<3;++K) Block(-105.+K,0.,.36,.55,160.,.08,Forest);
            DoubleBed();
            Frame(1044.,-298.);
            Wardrobe();
            Frame(732.,-508.);
            Block(0.,0.,24.,53.,52.,48.,Oak);
            Block(0.,27.,29.,49.,2.,28.,Linen);
            Block(0.,29.,29.,13.,2.,2.,Brass);
            Disc(0.,0.,49.,21.,21.,2.,Iron);
            Disc(0.,0.,61.,4.,4.,25.,Brass);
            Disc(0.,0.,78.,29.,29.,21.,Linen);

            Frame(760.,205.);
            Block(0.,0.,74.,100.,200.,5.,Oak);
            for(double S:{-1.,1.}) for(double T:{-1.,1.})
                Block(S*41.,T*91.,36.,6.,6.,72.,Graphite);
            Block(8.,55.,36.,75.,58.,72.,Timber);
            for(int K=0;K<3;++K) Block(47.,55.,14.+22.*K,4.,55.,20.,DoorTone);
            Block(18.,-28.,77.,47.,73.,1.,Forest);
            for(double S:{-1.,1.}) Part(At(18.,-28.+S*11.,78.),FVector(32.,21.,1.8),White,
                                          Turn*FRotator(0.,0.,S*3.).Quaternion());
            for(int K=0;K<3;++K) Block(-12.,55.,78.5+K*4.,33.,44.,4.,K==1?Clay:Linen);
            Pot(-25.,-79.,76.5,17.,25.);
            for(double S:{-1.,1.}) for(double T:{-1.,1.})
                Beam(At(118.+S*25.,-23.+T*24.,1.),At(118.+S*21.,-23.+T*19.,44.),4.,Oak,true);
            Block(117.,-23.,43.,55.,55.,7.,Timber);
            Block(117.,-23.,51.,52.,52.,10.,Teal);
            Block(142.,-23.,73.,9.,57.,60.,Teal);
            Block(134.,-23.,81.,11.,51.,41.,Sage);

            Frame(1047.,182.);
            Block(29.,0.,97.,9.,224.,194.,Oak);
            for(double S:{-1.,1.}) Block(3.,S*110.,97.,52.,5.,194.,Timber);
            for(int K=0;K<6;++K) Block(2.,0.,13.+36.*K,54.,219.,4.,Timber);
            for(int K=0;K<5;++K)
            {
                for(int J=0;J<10;++J)
                {
                    const double H=20.+(K*3+J*7)%11;
                    Block(-7.,-91.+J*6.+(K%2)*104.,15.+K*36.+H*.5,
                          25.,5.5,H,J%4==0?Clay:J%3==0?Forest:J%2?Oat:White);
                }
                Block(0.,48.-(K%2)*96.,26.+K*36.,44.,67.,22.,Linen);
            }
            Pot(-23.,173.,0.,34.,95.);
            Offset=FVector::ZeroVector;
            Turn=FQuat::Identity;
        }
