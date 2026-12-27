            // Bedroom and study on the upper floor. Keep the centre clear for
            // the stair landing and the movable equipment. No duplicate kitchen.
            Block(182.,-142.,.15,227.,294.,.3,Linen);
            for(double S:{-1.,1.})
                for(int K=0;K<3;++K)
                    Block(182.+S*(108.-K*4.),-142.,.4,1.8,286.,.3,K?Sage:Forest);
            for(double U:{-1.,1.}) for(double V:{-1.,1.})
                Block(190.+U*68.,-140.+V*89.,10.,7.,7.,20.,Timber);
            Block(190.,-140.,23.,156.,201.,22.,Timber);
            Block(190.,-239.,53.,156.,9.,99.,Oak);
            for(int K=0;K<11;++K)
                Block(120.+14.*K,-233.,67.,12.8,6.,63.,Forest);
            Block(190.,-137.,39.,152.,196.,19.,White);
            Block(190.,-109.,49.,155.,139.,12.,Sage);
            Block(190.,-168.,55.,155.,24.,6.,Linen);
            for(double U:{-1.,1.})
            {
                Part(At(190.+U*39.,-205.,56.),FVector(72.,44.,18.),Porcelain,
                     FRotator(0.,2.*U,9.).Quaternion(),2);
                Part(At(190.+U*39.,-183.,61.),FVector(45.,19.,19.),U>0.?Clay:Oat,
                     FRotator(0.,-5.*U,3.).Quaternion(),2);
            }
            Block(190.,-80.,56.,157.,51.,3.,Teal);
            for(int K=0;K<6;++K) Block(190.,-60.-K*7.,57.7,157.,1.4,.45,Linen);

            // A slatted partition, dresser, folded laundry and round mirror.
            Block(219.,-252.,25.,268.,8.,50.,Oak);
            for(int K=0;K<18;++K) Block(95.+14.*K,-252.,85.,5.,6.,120.,Timber);
            Block(215.,-252.,146.,259.,9.,4.,Oak);
            Block(216.,-365.,42.,165.,61.,78.,Oak);
            for(int K=0;K<3;++K)
            {
                Block(216.,-332.,17.+25.*K,161.,5.,23.,Porcelain);
                Block(216.,-328.,18.+25.*K,46.,3.,2.,Iron);
                Block(169.,-361.,87.+6.*K,43.,31.,6.,K==1?Oat:White);
            }
            Block(216.,-365.,82.,171.,64.,4.,Timber);
            Block(232.,-401.,94.,114.,7.,188.,Sage);
            Beam(At(232.,-400.,137.),At(232.,-394.,137.),81.,Brass,true);
            Beam(At(232.,-393.,137.),At(232.,-391.,137.),74.,Alloy,true);
            Pot(110.,-369.,0.,29.,78.);

            // Wardrobe and matching bookcase on the back wall.
            Block(628.,-320.,103.,69.,158.,206.,Timber);
            for(int K=0;K<3;++K)
            {
                Block(591.,-372.+52.*K,106.,4.,50.8,191.,K==1?Oat:Linen);
                Block(586.,-356.+52.*K,101.,4.,2.,45.,Brass);
            }
            Block(657.,181.,97.,9.,224.,194.,Oak);
            for(double S:{-1.,1.}) Block(632.,181.+S*110.,97.,52.,5.,194.,Timber);
            for(int K=0;K<6;++K)
                Block(631.,181.,13.+36.*K,54.,219.,4.,Timber);
            for(int K=0;K<5;++K)
            {
                for(int J=0;J<12;++J)
                {
                    const double H=20.+(K*3+J*7)%11;
                    Block(622.,90.+J*6.+(K%2)*104.,15.+K*36.+H*.5,
                          25.,5.5,H,J%4==0?Clay:J%3==0?Forest:J%2?Oat:White);
                }
                Block(630.,229.-(K%2)*96.,26.+K*36.,44.,67.,22.,Linen);
                Block(607.,229.-(K%2)*96.,26.+K*36.,2.,19.,6.,Iron);
            }
            Pot(582.,355.,0.,34.,95.);

            // An oak writing desk facing the front and an upholstered chair.
            Block(150.,205.,74.,101.,200.,5.,Oak);
            for(double S:{-1.,1.}) for(double T:{-1.,1.})
                Block(150.+S*41.,205.+T*91.,36.,6.,6.,72.,Graphite);
            Block(158.,260.,36.,75.,58.,72.,Timber);
            for(int K=0;K<3;++K)
                Block(197.,260.,14.+22.*K,4.,55.,20.,DoorTone);
            Block(168.,177.,77.,47.,73.,1.,Forest);
            for(double S:{-1.,1.})
                Part(At(168.,177.+S*11.,78.),FVector(32.,21.,1.8),White,
                     FRotator(0.,0.,S*3.).Quaternion());
            for(int K=0;K<3;++K)
                Block(138.,260.,78.5+K*4.,33.,44.,4.,K==1?Clay:Linen);
            Pot(125.,126.,76.5,17.,25.);
            for(double S:{-1.,1.}) for(double T:{-1.,1.})
                Beam(At(268.+S*25.,182.+T*24.,1.),At(268.+S*21.,182.+T*19.,44.),4.,Oak,true);
            Block(267.,182.,43.,55.,55.,7.,Timber);
            Block(267.,182.,51.,52.,52.,10.,Teal);
            Block(292.,182.,73.,9.,57.,60.,Teal);
            Block(284.,182.,81.,11.,51.,41.,Sage);
            Pot(230.,356.,0.,35.,93.);
