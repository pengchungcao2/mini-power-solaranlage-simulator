// Included inside solar::energy. Keep only the geometry used by this
// irradiance calculation. The clock and annual forecast cache the same key.
struct Sun { double up, south, west; };
// Below this elevation the transposition model treats all GHI as diffuse.
constexpr double directUp=.06;
constexpr int maxScenery=32;
constexpr double trunkRadiusCm=10.;
struct ShadowField
{
    struct Panel
    {
        double x,y,z, ux,uy,uz, vx,vy;
        bool operator==(const Panel&) const=default;
    };
    struct Solid
    {
        int kind;
        double x,y,z,dx,dy,height,eave,slope;
        double broadleafHalfHeight=.34; // Fraction of tree height. Legacy broadleaf profile.
        bool operator==(const Solid&) const=default;
        double opacity(double px,double py,double pz,double sx,double sy,double sz) const
        {
            double a=0.,b=1.e7;
            px-=x; py-=y; pz-=z;
            // Clip the ray to each half-space. All measurements are cm.
            auto plane=[&](double v,double step,double limit)
            {
                if(std::abs(step)<1.e-10) return v<=limit;
                const double t=(limit-v)/step;
                if(step>0.) b=std::min(b,t); else a=std::max(a,t);
                return b>a;
            };
            double top=1.;
            if(kind<=1)
            {
                if(pz>=height) return 0.;
                // A porous ellipsoidal crown, narrower for the fir.
                const double radius=height*(kind==0?broadleafHalfHeight:.45);
                const double X=px/dx,Y=py/dy,Z=(pz-height+radius)/radius;
                const double u=sx/dx,v=sy/dy,w=sz/radius;
                const double t=std::max(0.,-(X*u+Y*v+Z*w)/(u*u+v*v+w*w));
                const double r=(X+t*u)*(X+t*u)+(Y+t*v)*(Y+t*v)+(Z+t*w)*(Z+t*w);
                if(r<1.) return kind==0?.82:.90;
                if(pz>height*.58) return 0.;
                top=.58;
            }
            const double width=kind<=1?trunkRadiusCm:dy,depth=kind<=1?trunkRadiusCm:dx;
            if(!plane(px,sx,depth) || !plane(-px,-sx,depth) ||
               !plane(py,sy,width) || !plane(-py,-sy,width)) return 0.;
            if(kind==2)
            {
                const double k=(height-eave)/dx;
                if(!plane(pz+k*px,sz+k*sx,height) || !plane(pz-k*px,sz-k*sx,height)) return 0.;
            }
            else if(!plane(pz-px*slope,sz-sx*slope,height*top)) return 0.;
            return plane(-pz+px*slope,-sz+sx*slope,0.)?1.:0.;
        }
    };
#include "SolarPanelShadow.inl"
    int items=0;
    double c=1.,s=0.;
    std::vector<Panel> panels;
    std::vector<Solid> objects;
    bool operator==(const ShadowField&) const=default;
    bool active() const { return items>0 || panels.size()>1; }
    double beamCover(int i,Sun sun) const { return sun.up<directUp?0.:cover(i,sun); }
    // Beam opacity at each sampling point, 0..255 at (u+2)*5+(v+2). The cell
    // groups of a module need to know where the shadow lies, not only its area.
    void cells(int i,Sun sun,unsigned char* out) const
    {
        std::fill_n(out,25,static_cast<unsigned char>(0));
        if(!active() || i<0 || i>=int(panels.size()) || sun.up<directUp) return;
        const auto& p=panels[i];
        const double sx=-sun.south*c-sun.west*s,sy=sun.south*s-sun.west*c;
        Footprints fields;
        if(panels.size()>1) fields.project(panels,i,sx,sy,sun.up);
        const bool rows=fields.area()>0.;
        for(int u=-2;u<=2;++u) for(int v=-2;v<=2;++v)
        {
            const double x=p.x+p.ux*u+p.vx*v, y=p.y+p.uy*u+p.vy*v, z=p.z+p.uz*u;
            double shade=0.;
            for(int j=0;j<items && shade<1.;++j) shade=std::max(shade,objects[j].opacity(x,y,z,sx,sy,sun.up));
            const double open=(rows?fields.openCell(u,v):1.)*(1.-shade);
            out[(u+2)*5+v+2]=static_cast<unsigned char>(std::lround(255.*std::clamp(1.-open,0.,1.)));
        }
    }
    bool longU(int i) const
    {
        if(i<0 || i>=int(panels.size())) return true;
        const auto& p=panels[i];
        return p.ux*p.ux+p.uy*p.uy+p.uz*p.uz>=p.vx*p.vx+p.vy*p.vy;
    }
    double cover(int i,Sun sun) const
    {
        if(!active() || i<0 || i>=int(panels.size()) || sun.up<=0.) return 0.;
        const auto& p=panels[i];
        const double sx=-sun.south*c-sun.west*s,sy=sun.south*s-sun.west*c;
        Footprints fields;
        if(panels.size()>1) fields.project(panels,i,sx,sy,sun.up);
        double total=fields.area();
        if(!items || total>=25.) return std::clamp(total/25.,0.,1.);
        // Bound all 25 rays together at each object's elevation, including
        // the slope of roof furniture and the actual ground level on hills.
        // Surviving objects still use the full per-point intersection tests.
        const double px=2.*(std::abs(p.ux)+std::abs(p.vx))+1.e-6;
        const double py=2.*(std::abs(p.uy)+std::abs(p.vy))+1.e-6;
        const double pz=2.*std::abs(p.uz)+1.e-6;
        int candidates[maxScenery],n=0;
        for(int j=0;j<items;++j)
        {
            const auto& q=objects[j];
            const double dx=std::max(trunkRadiusCm,q.dx),dy=std::max(trunkRadiusCm,q.dy);
            const double margin=pz+std::abs(q.slope)*dx;
            const double lo=std::max(0.,(q.z-p.z-margin)/sun.up);
            const double hi=(q.z-p.z+q.height+margin)/sun.up;
            if(hi<lo ||
               q.x-p.x<std::min(sx*lo,sx*hi)-dx-px || q.x-p.x>std::max(sx*lo,sx*hi)+dx+px ||
               q.y-p.y<std::min(sy*lo,sy*hi)-dy-py || q.y-p.y>std::max(sy*lo,sy*hi)+dy+py)
                continue;
            candidates[n++]=j;
        }
        if(!n) return std::clamp(total/25.,0.,1.);
        for(int u=-2;u<=2;++u) for(int v=-2;v<=2;++v)
        {
            const double x=p.x+p.ux*u+p.vx*v, y=p.y+p.uy*u+p.vy*v, z=p.z+p.uz*u;
            double shade=0.;
            for(int j=0;j<n && shade<1.;++j)
                shade=std::max(shade,objects[candidates[j]].opacity(x,y,z,sx,sy,sun.up));
            // Only the area still exposed to the beam can be shaded by a
            // tree or structure. Never deduct a coincident silhouette twice.
            if(shade>0.) total+=shade*fields.openCell(u,v);
        }
        return std::clamp(total/25.,0.,1.);
    }
};

// Compare the best common current with a bypassed weak module and the
// same candidates with a local converter. These are game approximations,
// not measured TS4 efficiencies. See research/tigo-model.md.
inline void seriesPower(double* watts,int count,int strings,unsigned long long optimized)
{
    if(strings<1 || strings>=count || count>maxPanels) return;
    for(int start=0,end;start<count;start=end)
    {
        double availableW=0.,best=0.,assisted=0.;
        for(end=start;end<count && end*strings/count==start*strings/count;++end)
            availableW+=watts[end];
        if(!availableW) continue;
        for(int k=start;k<end;++k)
        {
            double bare=0.,extra=0.;
            for(int i=start;i<end;++i)
                if(watts[i]>=watts[k]) bare+=watts[k];
                else if(optimized&(1ULL<<i)) extra+=watts[i];
            best=std::max(best,bare);
            assisted=std::max(assisted,bare+extra);
        }
        const double loss=.5*std::max(0.,availableW-best-.8*(assisted-best));
        const double ratio=1.-loss/availableW;
        for(int i=start;i<end;++i) watts[i]*=ratio;
    }
}
