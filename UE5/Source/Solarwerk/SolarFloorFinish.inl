                // All finishes share a level walking surface at zero. Tile
                // joints align across the plan. Timber has staggered joints.
                const bool Wood=FloorStyle<3;
                // Add courses instead of stretching boards or tiles when a
                // room grows. Retain the joint counts of the original floor.
                const int Rows=FMath::RoundToInt(Wood?Depth/20.8:Width/(FloorStyle==5?41.:60.));
                const int Columns=FMath::RoundToInt(Depth/(FloorStyle==5?40.:FloorStyle==4?80.:61.));
                // The long grain of M_Timber's world-space XY projection
                // follows Y. Lay the boards parallel to the back wall.
                const double W=(Wood?Depth:Width)/Rows;
                const double Span=Wood?Width:Depth;
                const double Gap=Wood?.28:.49;
                for(int Row=0;Row<Rows;++Row)
                {
                    const double Cross=(Row+.5)*W;
                    double Along=0.;
                    for(int Column=0;Along<Span-.01;++Column)
                    {
                        const double Nominal=Wood?(Column?178.:64.+(Row*67)%109):Depth/Columns;
                        const double Remaining=Span-Along;
                        const double D=Remaining<=Nominal+18.?Remaining:Nominal;
                        const bool Varied=(Row*17+Column*11+Row*Column)%5==0;
                        const int Tint=Varied?solar::interior::floorVariation[FloorStyle]:
                            solar::interior::floorTones[FloorStyle];
                        const double Mid=Along+D*.5;
                        if(Wood) Slab(Plan::front+Cross,Mid-HalfWidth,-.45,W-Gap,D-Gap,.9,Tint);
                        else Slab(Plan::front+Mid,Cross-HalfWidth,-.45,D-Gap,W-Gap,.9,Tint);
                        Along+=D;
                    }
                }
