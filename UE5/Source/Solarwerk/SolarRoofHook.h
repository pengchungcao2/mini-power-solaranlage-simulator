#pragma once

#include "SolarLayout.h"

// Local roof art in cm. The rail centres and the paid mounting plan are
// invariant. The movable clay pan, the hook and its preview share one seam.
namespace solar::roofhook
{
struct Grid
{
    int rows, cols;
    double depth, spacing;
    explicit Grid(const Home& h)
    {
        const double span=(h.right-h.left)*.5/std::cos(h.slope*rad);
        const double width=h.halfWidth*2.+40.;
        rows=std::max(1,int(std::round(span/33.)));
        cols=std::max(1,int(std::round(width/30.)));
        depth=span/rows;
        spacing=width/cols;
    }
};
constexpr double railPlane=14.8, tileGap=.57, stemHalf=.32;
struct Seat
{
    int row, col;
    double seam, trough;
    int key() const { return (row<<16)|col; }
};
inline Seat locate(const Build& b,int i,double rail,double at)
{
    const auto h=b.house();
    const Grid grid(h);
    const auto base=b.local(i,rail,at,-railPlane);
    const double run=std::cos(h.slope*rad);
    const double u=(base.x-h.left)/run;
    // The foot of the rail is railPlane*tan(slope) uphill of its surveyed
    // position. Bound the full pan by the vertical projection of the panel
    // edge. On short panels the lower hook must leave a course for the upper.
    const double edge=(b.center(i).x-h.left)/run+.5*b.panelHeight(i);
    const int complete=std::min(grid.rows,int(std::floor(edge/grid.depth)));
    const auto course=[&](double along){return int(std::round((along+4.)/grid.depth));};
    // Keep an idle course between the two seats. In batch mode the folded
    // arm projects 6.82 cm downhill before the lower pan swings back.
    // Measured rail pads stay put, only the sliding shoe changes its reach.
    const int baseRow=std::clamp(int(std::ceil((edge-b.panelHeight(i))/grid.depth)),0,std::max(0,complete-2));
    const int upper=std::clamp(course(u+std::abs(rail)-rail),baseRow+1,std::max(baseRow+1,complete-1));
    // A compact flexible panel may cover only two complete courses.
    // Keep the entire moving tile inside its footprint. Its projecting
    // elbow goes on with the sliding shoe after both pans have closed.
    const int row=rail>0.?upper:std::max(baseRow,std::min(course(u),upper-2));
    // During a garden-to-roof retrofit an accepted skylight can sit right
    // beside the new module. A whole pan swings, not just its trough. Pick
    // the nearest complete pan inside the module's lateral footprint.
    const double center=b.center(i).y/grid.spacing+.5*grid.cols;
    const double half=.5*b.panelWidth(i)/grid.spacing;
    const int first=std::clamp(int(std::ceil(center-half)),0,grid.cols-1);
    const int last=std::clamp(int(std::floor(center+half))-1,first,grid.cols-1);
    const int col=std::clamp(int(std::floor(base.y/grid.spacing+.5*grid.cols)),first,last);
    const double mid=(col+.5-.5*grid.cols)*grid.spacing;
    // Keep the seat under a single pan. The slotted upper bracket can
    // slide laterally so the adapter still lands on the original bolt.
    const double valley=mid+grid.spacing*(base.y>=mid?.25:-.25);
    return {row,col,rail+row*grid.depth-u,at+valley-base.y};
}
// Check the corridor to the lifted pan. A vertical chimney can obstruct
// the whole view even when both the eye and the hook clear the shaft.
inline bool obscures(const Build& b,const Decor& item,V aim,V eye)
{
    if(item.item!=Item::Chimney)return false;
    const V local=aim-b.surface(item.at),ray=eye-aim;
    double nearT=0.,farT=1.;
    auto clip=[&](double v,double delta,double half)
    {
        if(std::abs(delta)<1.e-6)return std::abs(v)<=half;
        const double a=(-half-v)/delta,c=(half-v)/delta;
        nearT=std::max(nearT,std::min(a,c));
        farT=std::min(farT,std::max(a,c));
        return nearT<=farT;
    };
    return clip(local.x,ray.x,.5*item.roofLength()+13.) &&
           clip(local.y,ray.y,.5*item.roofWidth()+19.) &&
           clip(local.z-72.,ray.z,113.+item.stackRise(b.inclination(item.at.face)));
}
inline V camera(const Build& b,int i,V aim,bool extension=false)
{
    const V n=b.normal(i),up=b.upAxis(i),side=b.sideAxis(i);
    auto clear=[&](V eye)
    {
        if(!b.large() && !b.emptyLot &&
           obscures(b,{Item::Chimney,{Face::Roof,494.,524.}},aim,eye))return false;
        for(int k=0;k<b.items;++k)if(obscures(b,b.decor[k],aim,eye))return false;
        return true;
    };
    for(double sign:{1.,-1.})
    {
        const V eye=extension?aim+n*69.-up*44.+side*(sign*36.):
                              aim+n*86.-up*51.+side*(sign*46.);
        if(clear(eye))return eye;
    }
    // Move along the eaves first. Retain the framing distance and only
    // use a bird's-eye view if both side approaches are obstructed.
    for(double sign:{1.,-1.})
    {
        const V eye=aim+V{0.,0.,93.}+side*(sign*58.);
        if(clear(eye))return eye;
    }
    return aim+V{0.,0.,109.};
}
inline double smooth(double t,double a,double b)
{
    const double x=std::clamp((t-a)/(b-a),0.,1.);
    return x*x*(3.-2.*x);
}
// Stay above the surveyed footprint until clear of a vertical shaft.
// Turn towards the roof normal for the last few cm. Otherwise the frame
// can brush the uphill neighbour in close rows, especially at 45 degrees.
inline V descent(const Build& b,int i,double height)
{
    const V normal=b.normal(i);
    if(b.panelSite(i)!=Site::Tile)return normal*height;
    const double approachCm=height*(1.-smooth(height,4.4,9.7));
    return V{0.,0.,height-approachCm}+normal*approachCm;
}
struct Motion
{
    double lift, slide, angle, drop, fix, cap;
};
constexpr double seconds=2.65, approachHeight=21., approachRun=3., insertion=.29;
inline double approach(double t)
{
    // Wait for the opening, then travel close to the roof normal. A long
    // approach from the eaves crosses a chimney beside a small extension.
    return approachRun*(1.-smooth(t,insertion,.34));
}
inline double pickupCut(int qty){ return .09+.18/qty; }
inline double rackDuration(int qty){ return 2.4+1.15*(qty-1); }
struct Sequence { double progress,hook; };
inline Sequence sequence(double progress,int qty,bool tile)
{
    if(!tile || qty<=0)return {progress,1.};
    const double original=rackDuration(qty),cut=pickupCut(qty);
    const double time=progress*(original+seconds);
    if(time<original*cut)return {time/original,0.};
    const double hook=(time-original*cut)/seconds;
    if(hook<1.)return {cut,hook};
    return {std::clamp((time-seconds)/original,cut,1.),1.};
}
inline Motion motion(double t)
{
    // Clear the neighbouring edges vertically before tipping the pan.
    // The base is already secured before the return stroke starts.
    const double raised=smooth(t,.06,.15)*(1.-smooth(t,.73,.81));
    const double tilt=smooth(t,.15,.29)*(1.-smooth(t,.60,.73));
    // Swing about a floating hinge. An uphill slide would drive the
    // top of the tilted pan through the edge of a neighbouring panel.
    return {6.*raised,-9.*tilt,56.*rad*tilt,1.-smooth(t,.34,.49),
            smooth(t,.49,.59),smooth(t,.82,.92)};
}
}
