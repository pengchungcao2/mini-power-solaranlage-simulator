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
        double crownHeight() const { return height*(kind==0?broadleafHalfHeight:.45); }
        double leafOpacity() const { return kind==0?.82:.90; }
        // Each face bounds a dot product in local centimetres. A tree has
        // a porous crown and a separate, opaque trunk.
        template<class F> bool boundaries(F face) const
        {
            const double width=kind<=1?trunkRadiusCm:dy,depth=kind<=1?trunkRadiusCm:dx;
            if(!face(1.,0.,0.,depth) || !face(-1.,0.,0.,depth) ||
               !face(0.,1.,0.,width) || !face(0.,-1.,0.,width)) return false;
            if(kind==2)
            {
                const double k=(height-eave)/dx;
                if(!face(k,0.,1.,height) || !face(-k,0.,1.,height)) return false;
            }
            else if(!face(-slope,0.,1.,height*(kind<=1?.58:1.))) return false;
            return face(slope,0.,-1.,0.);
        }
        double opacity(double px,double py,double pz,double sx,double sy,double sz) const
        {
            double a=0.,b=1.e7;
            px-=x; py-=y; pz-=z;
            if(boundaries([&](double nx,double ny,double nz,double limit)
            {
                const double step=nx*sx+ny*sy+nz*sz;
                const double dist=limit-nx*px-ny*py-nz*pz;
                if(std::abs(step)<1.e-10) return dist>=0.;
                const double t=dist/step;
                if(step>0.) b=std::min(b,t); else a=std::max(a,t);
                return b>a;
            })) return 1.;
            if(kind>1 || pz>=height) return 0.;
            const double radius=crownHeight();
            const double X=px/dx,Y=py/dy,Z=(pz-height+radius)/radius;
            const double u=sx/dx,v=sy/dy,w=sz/radius;
            const double t=std::max(0.,-(X*u+Y*v+Z*w)/(u*u+v*v+w*w));
            const double r=(X+t*u)*(X+t*u)+(Y+t*v)*(Y+t*v)+(Z+t*w)*(Z+t*w);
            return r<1.?leafOpacity():0.;
        }
    };
    // Scale each ellipsoid to the unit sphere once per panel and solar
    // direction. Distance to the sunward half-ray is 1-Lipschitz, so the
    // farthest corner bounds the full cell without testing its interior.
    struct Crown
    {
        double x,y,z,ux,uy,uz,vx,vy,dx,dy,dz,inv,transmission;
        double radius;
        void setup(const Panel& p,const Solid& q,double sx,double sy,double sz)
        {
            const double h=q.crownHeight();
            x=(p.x-q.x)/q.dx; y=(p.y-q.y)/q.dy; z=(p.z-q.z-q.height+h)/h;
            ux=p.ux/q.dx; uy=p.uy/q.dy; uz=p.uz/h;
            vx=p.vx/q.dx; vy=p.vy/q.dy;
            dx=sx/q.dx; dy=sy/q.dy; dz=sz/h;
            inv=1./(dx*dx+dy*dy+dz*dz);
            transmission=1.-q.leafOpacity();
            const double a=std::abs(ux)+std::abs(vx),b=std::abs(uy)+std::abs(vy);
            radius=.5*std::sqrt(a*a+b*b+uz*uz);
        }
        double dist2(double u,double v) const
        {
            const double X=x+ux*u+vx*v,Y=y+uy*u+vy*v,Z=z+uz*u;
            const double t=std::max(0.,-(X*dx+Y*dy+Z*dz)*inv);
            return (X+t*dx)*(X+t*dx)+(Y+t*dy)*(Y+t*dy)+(Z+t*dz)*(Z+t*dz);
        }
        // 0 clear, 1 wholly covered, 2 refine the curved edge.
        int hit(double u,double v,double side) const
        {
            const double r=radius*side,d=dist2(u,v);
            if(d>=(1.+r)*(1.+r)) return 0;
            return r<1. && d<=(1.-r)*(1.-r)?1:2;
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
    // The full glass extends another half cell beyond the outer centres.
    // Culling must never discard an obstruction along that narrow border.
    static bool candidate(const Panel& p,const Solid& q,double sx,double sy,double sz)
    {
        const double dx=std::max(trunkRadiusCm,q.dx),dy=std::max(trunkRadiusCm,q.dy);
        const double margin=2.5*std::abs(p.uz)+std::abs(q.slope)*dx+1.e-6;
        const double lo=std::max(0.,(q.z-p.z-margin)/sz);
        const double hi=(q.z-p.z+q.height+margin)/sz;
        if(hi<lo) return false;
        const double rx=dx+2.5*(std::abs(p.ux)+std::abs(p.vx))+1.e-6;
        const double ry=dy+2.5*(std::abs(p.uy)+std::abs(p.vy))+1.e-6;
        return q.x-p.x>=std::min(sx*lo,sx*hi)-rx && q.x-p.x<=std::max(sx*lo,sx*hi)+rx &&
               q.y-p.y>=std::min(sy*lo,sy*hi)-ry && q.y-p.y<=std::max(sy*lo,sy*hi)+ry;
    }
    void cells(int i,Sun sun,unsigned char* out) const
    {
        if(sun.up<directUp) std::fill_n(out,25,static_cast<unsigned char>(0));
        else cover(i,sun,out);
    }
    bool longU(int i) const
    {
        if(i<0 || i>=int(panels.size())) return true;
        const auto& p=panels[i];
        return p.ux*p.ux+p.uy*p.uy+p.uz*p.uz>=p.vx*p.vx+p.vy*p.vy;
    }
    // Return the same area for the energy model and cell-string solver.
    // Opaque shapes use the exact projected union. Only curved crown edges
    // need finer sampling, with independent canopies transmitting in series.
    double cover(int i,Sun sun,unsigned char* out=nullptr) const
    {
        if(out) std::fill_n(out,25,static_cast<unsigned char>(0));
        if(!active() || i<0 || i>=int(panels.size()) || sun.up<=0.) return 0.;
        const auto& p=panels[i];
        const double sx=-sun.south*c-sun.west*s,sy=sun.south*s-sun.west*c;
        Footprints fields;
        if(panels.size()>1) fields.project(panels,i,sx,sy,sun.up);
        Crown crowns[maxScenery];
        int n=0;
        double through=1.;
        const int count=std::min({items,int(objects.size()),maxScenery});
        for(int j=0;j<count;++j)
        {
            const auto& q=objects[j];
            if(!candidate(p,q,sx,sy,sun.up)) continue;
            // Repeated entries for one physical tree are not separate
            // layers of foliage. Only distinct crowns attenuate again.
            if(q.kind<=1 && std::find(objects.begin(),objects.begin()+j,q)!=objects.begin()+j) continue;
            fields.projectSolid(p,q,sx,sy,sun.up);
            if(q.kind>1) continue;
            auto& crown=crowns[n];
            crown.setup(p,q,sx,sy,sun.up);
            const int hit=crown.hit(0.,0.,5.);
            if(hit==1) through*=crown.transmission;
            else if(hit==2) ++n;
        }
        const double area=fields.area();
        if(area>=25.-1.e-10)
        {
            if(out) std::fill_n(out,25,static_cast<unsigned char>(255));
            return 1.;
        }
        if(!n && (!out || !fields.count))
        {
            const double shade=std::clamp(area/25.,0.,1.);
            if(out) std::fill_n(out,25,static_cast<unsigned char>(std::lround(255.*(1.-through))));
            return through==1.?shade:1.-(1.-shade)*through;
        }
        double total=0.;
        for(int u=-2;u<=2;++u) for(int v=-2;v<=2;++v)
        {
            const double exposed=fields.openCell(u,v);
            double light=through;
            int edge[maxScenery],edges=0;
            for(int j=0;j<n && exposed>0.;++j)
            {
                const int hit=crowns[j].hit(u,v,1.);
                if(hit==1) light*=crowns[j].transmission;
                else if(hit==2) edge[edges++]=j;
            }
            double open=exposed*light;
            if(edges)
            {
                constexpr int steps=5;
                open=0.;
                for(int a=-2;a<=2;++a) for(int b=-2;b<=2;++b)
                {
                    const double x=u+double(a)/steps,y=v+double(b)/steps;
                    double part=light;
                    for(int j=0;j<edges;++j)
                    {
                        const auto& crown=crowns[edge[j]];
                        if(crown.dist2(x,y)<1.) part*=crown.transmission;
                    }
                    open+=part*(exposed>=1.?1.:fields.openCell(x,y,.5/steps));
                }
                open/=steps*steps;
            }
            const double shade=std::clamp(1.-open,0.,1.);
            if(out) out[(u+2)*5+v+2]=static_cast<unsigned char>(std::lround(255.*shade));
            total+=shade;
        }
        if(!n) return through==1.?std::clamp(area/25.,0.,1.):1.-(1.-area/25.)*through;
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
