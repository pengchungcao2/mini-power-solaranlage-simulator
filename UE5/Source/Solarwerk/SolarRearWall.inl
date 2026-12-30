                // Openings match the rear elevation's bays. Leave the sill,
                // handles and reveal inside the 15 cm perimeter so a cabinet
                // against the wall cannot intersect a window.
                constexpr double Skirt=7.8;
                const double Extent=HalfWidth+15.;
                double Edge=-Extent;
                auto BayWindow=[&](double Y,double W,double Height)
                {
                    const double X=Rear+7.5,Top=214.,Low=Top-Height;
                    const double Start=Y-W*.5,End=Y+W*.5;
                    const double Z=(Top+Low)*.5;
                    Block(X,(Edge+Start)*.5,(226.+Skirt)*.5,15.,Start-Edge,226.-Skirt,Shell);
                    Block(X,Y,(Low+Skirt)*.5,15.,W,Low-Skirt,Shell);
                    Block(X,Y,(Top+226.)*.5,15.,W,226.-Top,Shell);
                    Edge=End;
                    Block(X,Y,Z,6.,W,Height,FrameTone);
                    for(double S:{-1.,1.})
                    {
                        const double V=Y+S*(W-5.)*.25;
                        const double Span=(W-17.)*.5;
                        Block(X-3.1,V,Z,1.,Span,Height-12.,Graphite);
                        Block(X-3.7,V,Z,.8,Span-2.,Height-14.,0x9ab8c7);
                        Block(X-4.1,V,Low+Height*.215,.4,Span-2.,Height*.43-14.,0x849e9a);
                        Block(X-4.3,V,Low+Height*.43-.5,.6,Span-1.,2.,FrameTone);
                    }
                    Block(X-4.2,Y,Z,4.,5.8,Height,FrameTone);
                    Block(X-6.7,Y+1.,Z-3.,1.2,2.,14.,Iron);
                    Block(X-2.8,Y,Low-1.6,9.,W+5.,3.2,FloorStyle<3?Oak:White);
                    for(int Slat=0;Slat<5;++Slat)
                        Block(X-6.,Y,Top-2.6-Slat*3.1,2.4,W-1.,2.6,Linen);
                };
                // Resize only the piers between bays. Glazing, blinds and
                // handles retain their physical sizes even on a 6 m wall.
                struct FOpening { double AtY,Span,Height; };
                auto Openings=[&](std::initializer_list<FOpening> List)
                {
                    double Glazing=0.;
                    for(const auto& Pane:List) Glazing+=Pane.Span;
                    const double Scale=(Width-Glazing)/(2.*Plan::half-Glazing);
                    double Before=0.;
                    for(const auto& Pane:List)
                    {
                        const double Solid=Pane.AtY+Plan::half-Before-Pane.Span*.5;
                        BayWindow(Solid*Scale+Before+Pane.Span*.5-HalfWidth,Pane.Span,Pane.Height);
                        Before+=Pane.Span;
                    }
                };
                // The classic room used to overlay its windows on a solid
                // wall, leaving blinds 6 cm inside the usable footprint.
                if(!Custom) Openings({{-480.,142.,135.},{480.,142.,135.}});
                else if(B.roof()) Openings({{-349.,147.,163.},{-77.,147.,163.},{246.,Upper?147.:188.,163.}});
                else if(B.balcony()) Openings({{-305.,153.,158.},{0.,153.,158.},{305.,153.,158.}});
                else if(B.wall()) Openings({{-366.,149.,157.},{-99.,149.,157.},{224.,149.,157.}});
                else Openings({{-solar::Home::baySpacing,143.,152.},{0.,143.,152.},{solar::Home::baySpacing,143.,152.}});
                Block(Rear+7.5,(Edge+Extent)*.5,(226.+Skirt)*.5,15.,Extent-Edge,226.-Skirt,Shell);
                Block(Rear+7.5,0.,Skirt*.5,15.,Width+30.,Skirt,White);
