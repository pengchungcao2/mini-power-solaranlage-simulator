#pragma once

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
// The pans and hook bases follow the roof, even if an adjustable post
// raises the rail above them. Use the same coordinates for the tool and art.
inline V frame(const Build& b,int i,double u,double v,double n)
{
    if(!b.tileOffset) return b.local(i,u,v,n);
    const auto h=b.house();
    const auto p=b.center(i);
    const double c=std::cos(h.slope*rad),s=std::sin(h.slope*rad);
    return {p.x+u*c-n*s,p.y+v,h.roofZ(p.x)+railPlane/c+u*s+n*c};
}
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
    const auto base=frame(b,i,rail,at,-railPlane);
    const double run=std::cos(h.slope*rad);
    const double u=(base.x-h.left)/run;
    // The foot of the rail is railPlane*tan(slope) uphill of its surveyed
    // position. Bound the full pan by the vertical projection of the panel
    // edge. On short panels the lower hook must leave a course for the upper.
    const double span=b.tileOffset?2.*b.panelHalfRun(i)/run:b.panelHeight(i);
    const double edge=(b.center(i).x-h.left)/run+.5*span;
    const int complete=std::min(grid.rows,int(std::floor(edge/grid.depth)));
    const auto course=[&](double along){return int(std::round((along+4.)/grid.depth));};
    // Keep an idle course between the two seats. In batch mode the folded
    // arm projects 6.82 cm downhill before the lower pan swings back.
    // Measured rail pads stay put, only the sliding shoe changes its reach.
    const int baseRow=std::clamp(int(std::ceil((edge-span)/grid.depth)),0,std::max(0,complete-2));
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
}
