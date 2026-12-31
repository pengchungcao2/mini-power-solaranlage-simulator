// Standard housing parts in a local equipment frame with At and Rot.
    auto Block=[&](double X,double Y,double Z,double D,double W,double H,int Tone){
        Part(At(X,Y,Z),FVector(D,W,H),Tone,Rot);
    };
    auto Disk=[&](double X,double Y,double Z,double D,double Diam,int Tone){
        Beam(At(X,Y,Z),At(X-D,Y,Z),Diam,Tone,true);
    };
    auto Cap=[&](double X,double Y,double Z,double D,double W,double H,double Radius,int Tone){
        // Extruded round-corner fascia. Slight recesses prevent coplanar lids.
        Block(X,Y,Z,D,W-2.*Radius,H,Tone);
        Block(X,Y,Z,D-.035,W,H-2.*Radius,Tone);
        for(double S:{-1.,1.}) for(double J:{-1.,1.})
            Disk(X+D*.5-.025,Y+S*(W*.5-Radius),Z+J*(H*.5-Radius),D-.05,Radius*2.,Tone);
    };
    auto Case=[&](double X,double Y,double Z,double D,double W,double H,double Radius,int Tone){
        const double A=D*.5-Radius,C=W*.5-Radius,E=H*.5-Radius;
        Block(X,Y,Z,D,2.*C,2.*E,Tone);
        Block(X,Y,Z,2.*A,W,2.*E,Tone);
        Block(X,Y,Z,2.*A,2.*C,H,Tone);
        for(double S:{-1.,1.})for(double J:{-1.,1.}){
            Beam(At(X-A,Y+S*C,Z+J*E),At(X+A,Y+S*C,Z+J*E),2.*Radius,Tone,true);
            Beam(At(X+S*A,Y-C,Z+J*E),At(X+S*A,Y+C,Z+J*E),2.*Radius,Tone,true);
            Beam(At(X+S*A,Y+J*C,Z-E),At(X+S*A,Y+J*C,Z+E),2.*Radius,Tone,true);
            for(double K:{-1.,1.})Ellipsoid(At(X+S*A,Y+J*C,Z+K*E),FVector(2.*Radius),Tone);
        }
    };
