// Included in solar::energy. Power ratio at equal front/rear irradiance,
// not the field gain. Exact module rows and data sheets: research/spec/panels.md.
inline constexpr double bifaciality(int module,int wp)
{
    return (module==0 && wp==500) || (module==2 && wp==450) ? .80 : 0.;
}
struct RearView
{
    // Cross-section normal to a row, in panel lengths. clearance is the
    // centre height, wall the depth to the facade and top its height above
    // the centre. A zero clearance denotes a closed back.
    double clearance=0.,wall=0.,top=0.,diffuseFloor=0.;
    bool operator==(const RearView&) const=default;
    // The part of the ground seen from behind a low row is itself partly
    // under the glass. Compute its sky visibility once, not every minute.
    // Equal intervals of projected solid angle include the Lambert weighting.
    static RearView rack(double height,double depth,double above,double tilt)
    {
        RearView v{height,depth,above};
        if(height<=0.) return {};
        const double t=tilt*degree, s=std::sin(t), c=std::cos(t);
        const double floor=depth>0.?.5*(1.+(depth*c-height*s)/std::hypot(depth,height)):.5*(1.+c);
        constexpr int rays=16;
        for(int i=0;i<rays;++i)
        {
            const double x=height*std::tan(t+std::asin(2.*floor*(i+.5)/rays-1.));
            const auto edge=[&](double u)
            {
                const double dx=u*c-x;
                return dx/std::max(1.e-9,std::hypot(dx,height+u*s));
            };
            const double limit=depth>0.?(depth-x)/std::hypot(depth-x,above+height):1.;
            // Use the union of the facade and panel silhouettes. Their
            // overlap cannot obstruct the same patch of sky twice.
            const double blocked=std::abs(std::min(limit,edge(-.5))-std::min(limit,edge(.5)));
            v.diffuseFloor+=floor*.5*std::max(0.,1.+limit-blocked)/rays;
        }
        return v;
    }
    struct Flux { double direct=0.,diffuse=0.; };
    Flux receive(double ghi,double dhi,double up,double incidence,double cosine,double anisotropy) const
    {
        if(clearance<=0. || ghi<=0.) return {};
        const double sine=std::sqrt(std::max(0.,1.-cosine*cosine));
        const double ground=(1.+cosine)*.5;
        const double beam=std::max(0.,ghi-dhi);
        const double base=std::max(up,directUp);
        const double along=sine>1.e-7?(incidence-up*cosine)/sine:0.;
        // Projected solid angle from the centre of an infinitely long row.
        // Cumulative cosine-weighted fraction of ground up to horizontal x.
        const auto seen=[&](double x)
        {
            if(x*sine+clearance*cosine<=0.) return 0.;
            return std::clamp(.5*(1.+(x*cosine-clearance*sine)/std::hypot(x,clearance)),0.,ground);
        };
        const double floor=wall>0.?seen(wall):ground;
        double sky=1.-ground;
        if(wall>0. && top>0.)
            sky=std::max(0.,.5*(1.-(wall*cosine+top*sine)/std::hypot(wall,top)));
        if(wall>0. && top*cosine>=wall*sine) sky=0.;
        // Shade cast by this row onto the reflecting surface. Only sunlit
        // ground receives the beam. A facade cuts off low rays from behind.
        const double mid=clearance*along/base, half=.5*std::abs(incidence)/base;
        double lit=floor;
        if(wall>0. && along<0.) lit=seen(wall+(top+clearance)*along/base);
        lit=std::max(0.,lit-std::max(0.,std::min(lit,seen(mid+half))-seen(mid-half)));
        const bool behind=wall>0. && along<0. && -along*top>=wall*base;
        const double rb=behind?0.:std::clamp(-incidence/base,0.,8.);
        // Lambertian ground, same 0.20 albedo as the front. The balcony
        // wall also restricts diffuse illumination of the deck.
        return {beam*rb,dhi*(anisotropy*rb+(1.-anisotropy)*sky)+.2*(beam*lit+dhi*diffuseFloor)};
    }
};
