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

// The civil-minute integral of a node's triangular basis. Its radius is
// at most one minute, so a node can reach only its two adjacent bins.
inline void minuteNode(MinuteDay& bins,double clock,double radius,double ac,double dc)
{
    const int mid=int(clock);
    const double f=clock-mid;
    const double left=std::max(0.,radius-f),right=std::max(0.,radius-(1.-f));
    const double before=left*left/(2.*radius),after=right*right/(2.*radius);
    const auto deposit=[&](int i,double weight)
    {
        auto& bin=bins[std::clamp(i,0,1439)];
        bin.pv+=ac*weight;
        bin.captureW+=dc*weight;
    };
    if(before>0.) deposit(mid-1,before);
    deposit(mid,radius-before-after);
    if(after>0.) deposit(mid+1,after);
}

// Manual weather presets only have hourly energy. Reconstruct a bounded
// linear ramp in the illuminated part of each hour. The symmetric slope
// adds no energy and cannot overshoot either power limit.
inline void trialMinutes(MinuteDay& bins,const Day& day,const ArraySpec& spec,const Sky& sky,bool dated)
{
    const double half=sky.halfDay(),noon=12.+sky.offset;
    const double rise=dated?noon-half:0.,set=dated?noon+half:24.;
    for(int h=0;h<24;++h)
    {
        const double first=std::max(0.,(rise-h)*60.),last=std::min(60.,(set-h)*60.);
        if(last<=first) continue;
        const auto channel=[&](bool dc)
        {
            const auto value=[&](int hour){
                if(hour<0 || hour>=24) return 0.;
                return dc?day.h[hour].captureW:day.h[hour].pv;
            };
            const double mean=value(h)*60./(last-first);
            if(mean<=0.) return;
            const double ceiling=dc?spec.excess(spec.dcInputW):spec.acLimitW;
            const double room=std::max(0.,std::min(mean,ceiling-mean));
            const double slope=std::clamp(.25*(value(h+1)-value(h-1)),-room,room);
            for(int i=int(first);i<last;++i)
            {
                const double a=std::max(double(i),first),b=std::min(i+1.,last);
                auto& row=bins[h*60+i];
                (dc?row.captureW:row.pv)=(b-a)*(mean+slope*(a+b-first-last)/(last-first));
            }
        };
        channel(false);
        channel(true);
    }
}

// Integrate the capped PV and available battery surplus on one clock.
// Contributions of a node form a triangular hat. Split a hat at a civil
// hour boundary before adding it to the ledger. Sunrise and sunset are zero.
inline void meterDay(Day& day,const ArraySpec& spec,const Sky& sky,const double samples[][18],
                     std::span<const SampleRow> unoptimized={},MinuteDay* minutes=nullptr)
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
    const bool uniform=count==1 && !spec.perInput();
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
        const double available=sum*yieldFactor;
        const double ac=std::min(available,spec.acLimitW),dc=spec.excess(available);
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
        if(minutes) minuteNode(*minutes,t*60.,spacing*60.,ac,dc);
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
