                // Four chairs, a cerused oak table and place settings all turn
                // around the centre of one 158 x 184 cm catalogue footprint.
                for(double S:{-1.,1.}) for(double T:{-1.,1.})
                {
                    Block(S*55.,T*31.,36.,7.,7.,72.,Timber);
                    const double X=S*34.,Y=T*63.;
                    for(double A:{-1.,1.}) for(double C:{-1.,1.})
                        Beam(At(X+A*20.,Y+C*18.,1.),At(X+A*17.,Y+C*16.,43.),4.,Timber,true);
                    Block(X,Y,43.,46.,42.,4.,Oak);
                    Block(X,Y,48.,43.,39.,6.,Cloth);
                    for(double A:{-1.,1.})
                        Beam(At(X+A*19.,Y+T*17.,43.),At(X+A*19.,Y+T*23.,87.),4.,Timber,true);
                    Block(X,Y+T*23.,80.,43.,4.,17.,Oak);
                }
                Block(0.,0.,74.,137.,81.,5.,Oak);
                Block(0.,0.,76.9,134.,23.,.8,Linen);
                for(double S:{-1.,1.}) for(double T:{-1.,1.})
                {
                    const double X=34.*S,Y=22.*T;
                    Block(X,Y,77.9,43.,31.,.5,Cloth);
                    Disc(X,Y,79.,26.,26.,1.7,Porcelain);
                    Disc(X,Y,79.8,19.,19.,.5,Linen);
                    Disc(X+S*18.,Y-T*15.,82.3,7.,7.,8.5,White);
                    Disc(X+S*18.,Y-T*15.,86.7,5.6,5.6,.6,Timber);
                    for(double A:{-1.,1.}) Block(X+A*17.,Y+T*3.,78.7,1.3,17.,1.,Alloy);
                }
                Disc(0.,0.,79.1,21.,21.,3.7,Clay);
                Disc(0.,0.,81.,17.,17.,.8,Porcelain);
                for(int J=0;J<3;++J)
                    Ellipsoid(At(-4.+4.5*J,J==1?3.:-2.,84.),FVector(7.,7.,7.),J==1?Gold:Berry);
