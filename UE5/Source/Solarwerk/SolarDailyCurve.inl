// Exactly the same monotone cubic and energy normalisation as daylightCurve
// in the browser. Output nodes are in W. The source bins each represent one hour.
inline void solarCurve(const double* row,double rise,double set,int steps,double spacing,double* values)
{
    values[0]=values[steps]=0.;
    double x[20]{}, y[20]{}, slopes[20]{}, target=0.;
    int last=1;
    for(int h=0;h<18;++h)
    {
        const double time=h+3.5, watts=row[h];
        target+=watts;
        if(time<=rise || time>=set) continue;
        x[last]=(time-rise)/spacing;
        y[last++]=watts;
    }
    // A sub-hour polar day can fall between both hourly centres.
    // Anchor its modelled energy at solar noon before normalisation.
    if(last==1 && target>0. && steps>1)
    {
        x[last]=steps*.5;
        y[last++]=target;
    }
    x[last]=steps;
    for(int k=1;k<last;++k)
    {
        const double lo=(y[k]-y[k-1])/(x[k]-x[k-1]);
        const double hi=(y[k+1]-y[k])/(x[k+1]-x[k]);
        if(lo*hi>0.) slopes[k]=2.*lo*hi/(lo+hi);
    }
    double sum=0.;
    for(int i=1,k=0;i<steps;++i)
    {
        while(k+1<last && i>x[k+1]) ++k;
        const double dx=x[k+1]-x[k], f=(i-x[k])/dx;
        values[i]=y[k]+(y[k+1]-y[k])*f*f*(3.-2.*f)+
            dx*f*(1.-f)*((1.-f)*slopes[k]-f*slopes[k+1]);
        sum+=values[i];
    }
    const double scale=sum>0.?target/(sum*spacing):0.;
    for(int i=1;i<steps;++i) values[i]*=scale;
}

// Keep the ordinary daily profile. Normalising a whole curve after
// recovering midday Wh can spuriously reduce power at dawn or dusk.
// Spread each extra hourly sample between its two neighbouring centres,
// using the same zero-slope cubic and conserving that sample's Wh alone.
// Thus fitting a second optimizer cannot undo the first one's recovery.
inline void panelCurve(const double* row,double rise,double set,int steps,double spacing,double* values,
                       std::span<const SampleRow> unoptimized,int panel)
{
    const double* base=unoptimized.empty()?row:unoptimized[panel].data();
    solarCurve(base,rise,set,steps,spacing,values);
    if(unoptimized.empty() || steps<2) return;
    for(int k=0;k<18;++k)
    {
        const double gain=row[k]-base[k];
        if(gain==0.) continue;
        const double center=std::clamp((k+3.5-rise)/spacing,1.,double(steps-1));
        const int lo=std::max(1,int(center-1./spacing)+1),hi=std::min(steps-1,int(center+1./spacing));
        auto weight=[&](int i)
        {
            const double x=std::max(0.,1.-std::abs(i-center)*spacing);
            return x*x*(3.-2.*x);
        };
        double sum=0.;
        for(int i=lo;i<=hi;++i) sum+=weight(i);
        const double scale=gain/(sum*spacing);
        for(int i=lo;i<=hi;++i) values[i]+=scale*weight(i);
    }
}

// Integrate the capped PV and available battery surplus on one clock.
// Contributions of a node form a triangular hat. Split a hat at a civil
// hour boundary before adding it to the ledger. Sunrise and sunset are zero.
inline void meterDay(Day& day,const ArraySpec& spec,const Sky& sky,const double samples[][18],
                     std::span<const SampleRow> unoptimized={})
{
    const double half=sky.halfDay(), rise=std::max(12.-half,-sky.offset), set=std::min(12.+half,24.-sky.offset);
    if(set<=rise || spec.count<=0) return;
    const int steps=std::max(2,int(std::ceil((set-rise)*60.)));
    const double spacing=(set-rise)/steps, dawn=rise+sky.offset;
    // Duplicate panel curves share a single interpolation. Never merge
    // different sampled outputs, even if the nameplate and angles match.
    int curve[maxPanels]{}, count=0;
    for(int j=0;j<spec.count;++j)
    {
        int prior=0;
        while(prior<j && (!std::equal(samples[j],samples[j]+18,samples[prior]) ||
              (!unoptimized.empty() && unoptimized[j]!=unoptimized[prior]))) ++prior;
        curve[j]=prior==j?count++:curve[prior];
    }
    std::vector<double> profiles(size_t(count)*(steps+1));
    int next=0;
    for(int j=0;j<spec.count;++j)
        if(curve[j]==next)
            panelCurve(samples[j],rise,set,steps,spacing,profiles.data()+(next++)*(steps+1),unoptimized,j);
    const bool uniform=count==1 && !spec.inputLimitW;
    double power[maxPanels]{};
    for(int i=1;i<steps;++i)
    {
        double sum=0.;
        if(uniform) sum=profiles[i]*spec.count;
        else
        {
            for(int j=0;j<spec.count;++j) power[j]=profiles[curve[j]*(steps+1)+i];
            spec.capInputs(power);
            for(int j=0;j<spec.count;++j) sum+=power[j];
        }
        if(sum<=0.) continue;
        const double ac=std::min(sum,spec.acLimitW),dc=spec.excess(sum);
        auto add=[&](int hour,double hours)
        {
            auto& out=day.h[std::clamp(hour,0,23)];
            out.pv+=ac*hours;
            out.captureW+=dc*hours;
            if(uniform) return;
            const double perW=hours/sum;
            for(int j=0;j<spec.count;++j)
            {
                const double weight=power[j]*perW;
                out.module[j]+=ac*weight;
                if(dc>0.) out.capturePart[j]+=dc*weight;
            }
        };
        const double t=dawn+i*spacing;
        const int h=int(t);
        const double edge=std::min(t-h,h+1.-t);
        if(edge<spacing)
        {
            const double side=.5*(spacing-edge)*(spacing-edge)/spacing;
            add(t-h<.5?h-1:h+1,side);
            add(h,spacing-side);
        }
        else add(h,spacing);
    }
    if(uniform) for(auto& row:day.h)
    {
        std::fill_n(row.module,spec.count,row.pv/spec.count);
        std::fill_n(row.capturePart,spec.count,row.captureW/spec.count);
    }
}
