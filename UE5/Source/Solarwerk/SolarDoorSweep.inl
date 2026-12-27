#include "SolarDoorPaths.inl"
                const int DoorTint=FloorStyle==2 || FloorStyle>=4?White:Graphite;
                DrawDoorPaths(Design,Floor,[&](double X,double Y,double EndX,double EndY,double Pen)
                {
                    DoorStroke(X,Y,EndX,EndY,Pen,DoorTint);
                });
