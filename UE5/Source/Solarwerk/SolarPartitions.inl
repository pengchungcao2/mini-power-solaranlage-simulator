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
                    // End a T at the plaster of the through wall. In an L
                    // both walls may end on their centre lines. Only remove
                    // the shared part from the lower wall, leaving its
                    // exposed half intact. This is independent of draw order.
                    struct CornerCut { double Left,Right,Low,High; };
                    std::vector<CornerCut> Cuts;
                    double BeginAt=0.,EndAt=W.length;
                    for(const auto& CrossWall:Design.walls)
                    {
                        if(CrossWall.floor!=Floor || CrossWall.alongX==W.alongX) continue;
                        const double Axis=W.alongX?W.y:W.x;
                        const double U=(W.alongX?CrossWall.x:CrossWall.y)-W.start();
                        const double Lo=CrossWall.start()-Axis,Hi=CrossWall.end()-Axis;
                        constexpr double R=Thick*.5;
                        if(U<=-R || U>=W.length+R || Lo>=R || Hi<=-R) continue;
                        const bool ClipHere=Lo<=-R && Hi>=R && (U<=R || U>=W.length-R);
                        const bool ClipOther=U>=R && U<=W.length-R && (Lo>=-R || Hi<=R);
                        if(ClipOther && (!ClipHere || !W.alongX)) continue;
                        if(ClipHere)
                        {
                            if(U<=R) BeginAt=FMath::Max(BeginAt,U+R);
                            if(U>=W.length-R) EndAt=FMath::Min(EndAt,U-R);
                        }
                        else if(W.alongX) Cuts.push_back({U-R,U+R,Lo,Hi});
                    }
                    auto Slice=[&](double U,double V,double Z,double D,double A,double Height,int Tone)
                    {
                        auto Emit=[&](auto&& Self,int Next,double X0,double X1,double Y0,double Y1)->void
                        {
                            if(X1-X0<.01 || Y1-Y0<.01) return;
                            for(int J=Next;J<int(Cuts.size());++J)
                            {
                                const auto& Cut=Cuts[J];
                                const double L=FMath::Max(Cut.Left,X0),R=FMath::Min(Cut.Right,X1);
                                const double Lo=FMath::Max(Cut.Low,Y0),Hi=FMath::Min(Cut.High,Y1);
                                if(L>=R || Lo>=Hi) continue;
                                Self(Self,J+1,X0,L,Y0,Y1);
                                Self(Self,J+1,R,X1,Y0,Y1);
                                Self(Self,J+1,L,R,Y0,Lo);
                                Self(Self,J+1,L,R,Hi,Y1);
                                return;
                            }
                            const double P0=W.start()+(X0+X1)*.5,P1=(Y0+Y1)*.5;
                            if(W.alongX) Block(P0,W.y+P1,Z,X1-X0,Y1-Y0,Height,Tone);
                            else Block(W.x+P1,P0,Z,Y1-Y0,X1-X0,Height,Tone);
                        };
                        Emit(Emit,0,U-D*.5,U+D*.5,V-A*.5,V+A*.5);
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
