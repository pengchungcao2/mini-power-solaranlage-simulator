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
                    const int Trim=Active?OutlineObject:Timber;
                    // The drawing joins centre lines. End the shorter cutaway
                    // at the plaster of a through wall, not inside its plinth.
                    double BeginAt=0.,EndAt=W.length;
                    for(const auto& CrossWall:Design.walls)
                    {
                        if(CrossWall.floor!=Floor || CrossWall.alongX==W.alongX) continue;
                        const double Axis=W.alongX?W.y:W.x;
                        if(CrossWall.start()>Axis-Thick*.5 || CrossWall.end()<Axis+Thick*.5) continue;
                        const double U=(W.alongX?CrossWall.x:CrossWall.y)-W.start();
                        if(std::abs(U)<=Thick*.5) BeginAt=FMath::Max(BeginAt,U+Thick*.5);
                        if(std::abs(U-W.length)<=Thick*.5) EndAt=FMath::Min(EndAt,U-Thick*.5);
                    }
                    auto Slice=[&](double U,double V,double Z,double D,double A,double Height,int Tone)
                    {
                        if(D<.01 || A<.01) return;
                        if(W.alongX) Block(W.start()+U,W.y+V,Z,D,A,Height,Tone);
                        else Block(W.x+V,W.start()+U,Z,A,D,Height,Tone);
                    };
                    auto Splice=[&](double Low,double High)
                    {
                        Low=FMath::Max(Low,BeginAt);
                        High=FMath::Min(High,EndAt);
                        if(High<=Low) return;
                        const double D=High-Low,U=(Low+High)*.5;
                        Slice(U,0.,(H+8.8)*.5,D,Thick,H-8.8,Shell);
                        Slice(U,0.,4.4,D,Thick-3.,8.8,Shell);
                        Slice(U,0.,H+1.,D,Thick,2.,Active?OutlineObject:White);
                        // Expose the wall core between its plaster faces.
                        if(MarkSections && !Active)
                            Slice(U,0.,H+2.14,D-1.,Thick-6.,.28,Iron);
                        for(double S:{-1.,1.})
                            Slice(U,S*(Thick*.5-.75),4.4,D,1.5,8.8,White);
                    };
                    if(W.door<=0.) { Splice(0.,W.length); continue; }
                    // Cut the plaster, cap and skirting back to the lining. Neither
                    // post projects into the clear opening or out past a wall face.
                    // Only the floor drawing shows the swing of the door leaf.
                    Slice(W.door,0.,.24,Wall::opening,Thick,.48,Sill);
                    for(double S:{-1.,1.})
                    {
                        const double U=W.door+S*Radius;
                        const double Lip=FMath::Min(5.,S<0.?U-BeginAt:EndAt-U);
                        if(Lip<=0.) continue;
                        if(S<0.) Splice(BeginAt,U-Lip);
                        else Splice(U+Lip,EndAt);
                        Slice(U+S*Lip*.5,0.,H*.5,Lip,Thick,H,Trim);
                        Slice(U+S*Lip*.5,0.,H+1.,Lip,Thick,2.,Active?OutlineObject:Oak);
                    }
                }
