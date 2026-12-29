#pragma once

// Where a curtain panel hangs behind a recessed window. Plain arithmetic,
// shared by the painter (SolarJoinery.inl) and DraperyClearanceTests, so the
// clearances that keep cloth out of glass, frame, lining and the things on
// the sill are checked without the engine.
//
// Depths are centimetres from the outer wall plane, negative into the room,
// as in FSolarPainter::FurnishOpening. Layers from outside to inside:
//   reveal and frame      up to FrameBack
//   clear sheet           GlassBack
//   curtain               Depth - reach ... Depth + reach
//   sill pot or jug       LedgeDepth, round
//   furniture silhouettes from SilhouetteFront to the rear surface
namespace solar::drapery
{
inline constexpr double GlassBack=-13.95;      // SashGlass - WindowSetback
inline constexpr double FrameBack=-17.38;      // deepest face of frame, sash and seals
inline constexpr double LedgeDepth=-32.8;      // axis of the pot or jug on the sill
inline constexpr double SilhouetteFront=-41.2; // nearest furniture piece
inline constexpr double Depth=-25.8;           // centre plane of the folds

// The authored panel is 30 x 150 cm before scaling (DraperyMesh).
inline constexpr double FoldReach=3.12;        // folds either side of the centre plane, per depth scale
inline constexpr double HalfSpan=15.52/30.;    // half the real width per unit of nominal width
inline constexpr double HemSag=.84/150.;       // the hem below the nominal height, per unit of height

inline constexpr double Edge=1.2;              // to the lining at the sides, head and sill
inline constexpr double Post=6.5;              // to the axis of the window: half the centre post and a gap
inline constexpr double Gap=2.;                // to a pot or jug
inline constexpr double Least=.07;             // a narrower panel is drawn back altogether
inline constexpr double PlantRadius=11.;       // pot with its leaves
inline constexpr double JugRadius=5.;

struct Panel
{
    bool hung=false;
    double centre=0.;   // across the opening
    double width=0.;    // nominal, the mesh scale is width/30
    double lift=0.;     // centre above the middle of the opening
    double height=0.;   // nominal, the mesh scale is height/150
    double scale=0.;    // depth scale of the folds

    constexpr double outer() const { return (centre<0.?-centre:centre)+HalfSpan*width; }
    constexpr double inner() const { return (centre<0.?-centre:centre)-HalfSpan*width; }
    constexpr double top() const { return lift+height*.5; }
    constexpr double hem() const { return lift-height*.5-HemSag*height; }
    constexpr double front() const { return Depth+FoldReach*scale; }
    constexpr double back() const { return Depth-FoldReach*scale; }
};

// w, h: clear opening. side: -1 or 1. tall: a glazed door, which always
// keeps both panels. ledgeAt, ledgeRadius: what stands on the sill, radius 0
// for a bare sill.
constexpr Panel hang(double w,double h,int room,double side,bool tall,double ledgeAt,double ledgeRadius)
{
    Panel p;
    const int variation=((room+(side>0.?room/3+5:1))%9+9)%9;
    if((variation==1 || variation==6) && !tall) return p;
    const double half=w*.5-Edge;
    double width=w*(.098+.021*variation);
    // Between the lining and the centre post.
    double room_=half-Post;
    // And clear of the pot or jug where it stands on this side.
    if(ledgeRadius>0. && ledgeAt*side>0.)
    {
        const double reach=(ledgeAt<0.?-ledgeAt:ledgeAt)+ledgeRadius+Gap;
        if(half-reach<room_) room_=half-reach;
    }
    const double most=room_/(2.*HalfSpan);
    if(width>most) width=most;
    if(width<w*Least) return p;
    p.hung=true;
    p.width=width;
    p.centre=side*(half-HalfSpan*width);
    p.height=(h-2.*Edge)/(1.+HemSag);
    p.lift=h*.5-Edge-p.height*.5;
    p.scale=.87+.08*(variation%4);
    return p;
}
}
