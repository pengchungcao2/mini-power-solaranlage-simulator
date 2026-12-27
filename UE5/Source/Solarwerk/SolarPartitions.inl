                // True openings in the cutaway, with no solid slab across
                // a passage. Keep the whole lining inside its 14 cm envelope.
                using Wall=solar::Partition;
                constexpr double Thick=Wall::width;
                constexpr double Radius=Wall::opening*.5;
                for(int I=0;I<int(Design.walls.size());++I)
                {
                    const auto& W=Design.walls[I];
                    if(W.floor!=Floor) continue;
                    const bool Active=I==SelectedWall;
                    const double H=SelectedItem>=0?(W.alongX?35.:38.):W.alongX?68.:81.;
                    const int Sill=FloorStyle<3?Timber:Iron;
                    const int Trim=Active?OutlineObject:MarkSections?(FloorStyle==2 || FloorStyle>=4?White:Iron):Sill;
                    auto Slice=[&](double U,double V,double Z,double D,double A,double Height,int Tone)
                    {
                        if(D<.01 || A<.01) return;
                        if(W.alongX) Block(W.start()+U,W.y+V,Z,D,A,Height,Tone);
                        else Block(W.x+V,W.start()+U,Z,A,D,Height,Tone);
                    };
                    auto Splice=[&](double Low,double High)
                    {
                        const double D=High-Low,U=(Low+High)*.5;
                        Slice(U,0.,H*.5,D,Thick,H,Shell);
                        Slice(U,0.,H+1.,D,Thick,2.,Active?OutlineObject:White);
                        // Expose the wall core between its plaster faces.
                        if(MarkSections && !Active)
                            Slice(U,0.,H+2.14,D-1.,Thick-6.,.28,Iron);
                        for(double S:{-1.,1.})
                            Slice(U,S*(Thick*.5-.3),4.4,D,1.5,8.8,White);
                    };
                    if(W.door<=0.) { Splice(0.,W.length); continue; }
                    Splice(0.,W.door-Radius);
                    Splice(W.door+Radius,W.length);
                    // A highlighted sill reads as a solid wall in the top view.
                    Slice(W.door,0.,.24,Wall::opening,Thick,.48,Sill);
                    for(double S:{-1.,1.})
                    {
                        const double U=W.door+S*Radius;
                        // Restrict the posts to the solid side of the jamb.
                        const double Lip=FMath::Min(5.,S<0.?U:W.length-U);
                        Slice(U+S*Lip*.5,0.,(H+4.)*.5,Lip,Thick+1.6,H+4.,Trim);
                        Slice(U+S*Lip*.5,0.,H+4.4,Lip,Thick+1.6,.8,Active?OutlineObject:Oak);
                        for(double T:{-1.,1.})
                            Slice(U+S*Lip,T*(Thick*.5+.32),H*.5,1.6,.92,H,Trim);
                    }
                }
