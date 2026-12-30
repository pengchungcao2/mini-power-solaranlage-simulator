// Included in energy::ShadowField. Panel axes are the original 5 x 5
// sampling grid's steps. In these coordinates the glass spans [-2.5,2.5]
// on each axis, and a scenery sample represents exactly one unit of area.
struct Footprints
{
    static constexpr int maxMasks=maxPanels+maxScenery;
    struct Point
    {
        double u,v,t;
        Point operator+(Point b) const { return {u+b.u,v+b.v,t+b.t}; }
        Point operator-(Point b) const { return {u-b.u,v-b.v,t-b.t}; }
        Point operator*(double k) const { return {u*k,v*k,t*k}; }
        double cross(Point b) const { return u*b.v-v*b.u; }
    };
    struct Polygon
    {
        // A gable prism has seven faces. Pairing lower and upper ray
        // bounds including t=0 gives at most 16 cuts, plus the four
        // glass edges. A cell can only narrow the same four edges.
        Point p[24];
        int n;
        double area() const
        {
            double a=0.;
            for(int i=1;i+1<n;++i) a+=(p[i]-p[0]).cross(p[i+1]-p[0]);
            return .5*a;
        }
        template<class Distance> void cut(Distance distance)
        {
            if(n<3) return;
            Point next[24];
            int size=0;
            Point a=p[n-1];
            double da=distance(a);
            for(int i=0;i<n;++i)
            {
                const Point b=p[i];
                const double db=distance(b);
                if((da<0. && db>0.) || (da>0. && db<0.))
                    next[size++]=a+(b-a)*(da/(da-db));
                if(db>=0.) next[size++]=b;
                a=b; da=db;
            }
            n=size;
            std::copy_n(next,n,p);
        }
        void clip(double u,double v,double half)
        {
            cut([=](Point x){return x.u-(u-half);});
            cut([=](Point x){return u+half-x.u;});
            cut([=](Point x){return x.v-(v-half);});
            cut([=](Point x){return v+half-x.v;});
        }
    };
    Polygon masks[maxMasks];
    int count=0;
    void project(const std::vector<Panel>& panels,int receiver,double sx,double sy,double sz)
    {
        const auto& a=panels[receiver];
        // Invert [U V Sun] once. The first two coordinates project a point
        // along the solar ray; the sign of the third rejects panels behind
        // the receiving face. Normal and sun direction are in site space.
        const double nx=-a.uz*a.vy, ny=a.uz*a.vx, nz=a.ux*a.vy-a.uy*a.vx;
        const double det=nx*sx+ny*sy+nz*sz;
        if(std::abs(det)<=1.e-8) return;
        const auto map=[&](double x,double y,double z)->Point
        {
            return {((a.vy*x-a.vx*y)*sz+(a.vx*sy-a.vy*sx)*z)/det,
                ((sy*a.uz-sz*a.uy)*x+(sz*a.ux-sx*a.uz)*y+(sx*a.uy-sy*a.ux)*z)/det,
                (det>0.?1.:-1.)*(nx*x+ny*y+nz*z)};
        };
        constexpr double front=1.e-5;
        for(int i=0;i<int(panels.size());++i)
        {
            if(i==receiver) continue;
            const auto& b=panels[i];
            const auto centre=map(b.x-a.x,b.y-a.y,b.z-a.z);
            const bool aligned=a.ux==b.ux && a.uy==b.uy && a.uz==b.uz && a.vx==b.vx && a.vy==b.vy;
            if(aligned && (centre.t<=front || std::abs(centre.u)>=5. || std::abs(centre.v)>=5.)) continue;
            const auto u=aligned?Point{2.5,0.,0.}:map(b.ux,b.uy,b.uz)*2.5;
            const auto v=aligned?Point{0.,2.5,0.}:map(b.vx,b.vy,0.)*2.5;
            if(centre.t+std::abs(u.t)+std::abs(v.t)<=front ||
               std::abs(centre.u)>=2.5+std::abs(u.u)+std::abs(v.u) ||
               std::abs(centre.v)>=2.5+std::abs(u.v)+std::abs(v.v)) continue;
            auto& m=masks[count];
            m.n=4;
            m.p[0]=centre-u-v; m.p[1]=centre+u-v; m.p[2]=centre+u+v; m.p[3]=centre-u+v;
            if(!aligned) m.cut([](Point x){return x.t-front;});
            m.clip(0.,0.,2.5);
            const double area=m.area();
            if(std::abs(area)<1.e-10) continue;
            if(area<0.) std::reverse(m.p,m.p+m.n);
            if(++count==maxPanels) break;
        }
    }

    // Clip the receiving glass directly in (u,v). For each half-space
    // either the ray is parallel to it, or it bounds t from below/above.
    // A hit exists precisely where every lower bound <= every upper one.
    // This also handles a solid straddling the plane of a tilted panel.
    void projectSolid(const Panel& p,const Solid& q,double sx,double sy,double sz)
    {
        auto& m=masks[count];
        m.n=4;
        m.p[0]={-2.5,-2.5,0.}; m.p[1]={2.5,-2.5,0.};
        m.p[2]={2.5,2.5,0.}; m.p[3]={-2.5,2.5,0.};
        Point lower[8]{{0.,0.,0.}},upper[7];
        int nl=1,nh=0;
        auto trim=[&](Point plane)
        {
            const double reach=2.5*(std::abs(plane.u)+std::abs(plane.v));
            if(plane.t< -reach) return false;
            if(plane.t<reach)
                m.cut([=](Point a){return plane.u*a.u+plane.v*a.v+plane.t;});
            return m.n>=3;
        };
        if(!q.boundaries([&](double nx,double ny,double nz,double limit)
        {
            Point bound{-(nx*p.ux+ny*p.uy+nz*p.uz),-(nx*p.vx+ny*p.vy),
                        limit-nx*(p.x-q.x)-ny*(p.y-q.y)-nz*(p.z-q.z)};
            const double step=nx*sx+ny*sy+nz*sz;
            if(std::abs(step)<1.e-10) return trim(bound);
            if(step>0.) upper[nh++]=bound*(1./step);
            else lower[nl++]=bound*(1./step);
            return true;
        })) return;
        for(int i=0;i<nh;++i) for(int j=0;j<nl;++j)
        {
            const auto gap=upper[i]-lower[j];
            if((gap.u==0. && gap.v==0. && gap.t<=0.) || !trim(gap)) return;
        }
        if(m.area()>1.e-10) ++count;
    }

    // Integrate the exposed parts of each counterclockwise boundary. Clip
    // each edge against the other convex silhouettes, then merge the inner
    // intervals. Shared edges facing the same way belong to one polygon.
    static double combined(const Polygon* shapes,int n)
    {
        if(!n) return 0.;
        if(n==1) return shapes[0].area();
        struct Interval {double lo,hi;};
        Interval inside[maxMasks];
        double twice=0.;
        for(int i=0;i<n;++i)
        for(int e=0;e<shapes[i].n;++e)
        {
            const Point a=shapes[i].p[e], b=shapes[i].p[(e+1)%shapes[i].n];
            const double edge=a.cross(b);
            if(std::abs(edge)<1.e-12) continue;
            int hits=0;
            for(int j=0;j<n;++j)
            {
                if(j==i) continue;
                const auto& q=shapes[j];
                double lo=0.,hi=1.;
                for(int k=0;k<q.n && hi>lo;++k)
                {
                    const Point h=q.p[k], d=q.p[(k+1)%q.n]-h;
                    double x=d.cross(a-h), y=d.cross(b-h);
                    if(std::abs(x)<1.e-10) x=0.;
                    if(std::abs(y)<1.e-10) y=0.;
                    if(x<0. && y<0.) hi=0.;
                    else if(x<0.) lo=std::max(lo,x/(x-y));
                    else if(y<0.) hi=std::min(hi,x/(x-y));
                    else if(!x && !y && i<j && d.u*(b.u-a.u)+d.v*(b.v-a.v)>0.) hi=0.;
                }
                if(hi>lo) inside[hits++]={lo,hi};
            }
            std::sort(inside,inside+hits,[](Interval x,Interval y){return x.lo<y.lo;});
            double visible=1.,end=0.;
            for(int j=0;j<hits;++j)
            {
                const auto& cut=inside[j];
                visible-=std::max(0.,cut.hi-std::max(end,cut.lo));
                end=std::max(end,cut.hi);
            }
            twice+=edge*visible;
        }
        return std::clamp(.5*twice,0.,25.);
    }
    double area() const { return combined(masks,count); }
    double openCell(double u,double v,double half=.5) const
    {
        if(!count) return 1.;
        Polygon patches[maxMasks];
        int n=0;
        for(int i=0;i<count;++i)
        {
            auto& q=patches[n];
            q.n=masks[i].n;
            std::copy_n(masks[i].p,q.n,q.p);
            q.clip(u,v,half);
            if(q.n>=3 && q.area()>1.e-10) ++n;
        }
        return std::clamp(1.-combined(patches,n)/(4.*half*half),0.,1.);
    }
};
