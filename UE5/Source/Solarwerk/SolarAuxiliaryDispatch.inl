// Part of Life. Each PV circuit has its own generation curve, but there is
// only one clock, one set of appliances, one EV and one purchase ledger.
energy::SharedMeter joint{};
std::shared_ptr<Life> secondCurve;
double balconyPV=0.;

void changeArray(const energy::ArraySpec& next)
{
    if(next.auxiliary() && !spec.auxiliary() && spec.count)
    {
        joint.initialized=true;
        joint.bank[next.acBranch.existing?2:0].stored=stored;
    }
    else if(!next.auxiliary() && spec.auxiliary())
    {
        stored=joint.bank[spec.acBranch.existing?2:0].stored;
        joint={};
        balconyPV=0.;
    }
    spec=next;
}
void prepareAuxiliary()
{
    secondCurve.reset();
    if(!spec.auxiliary()) return;
    joint.configure(spec,stored);
    stored=joint.sum();
    if(!spec.balcony) return;
    // The second curve uses exactly the same dawn/dusk, weather override,
    // shadow and cell-group treatment as a stand-alone installation.
    secondCurve=std::make_shared<Life>();
    secondCurve->spec=*spec.balcony;
    secondCurve->year=year;
    secondCurve->month=month;
    secondCurve->day=day;
    secondCurve->trialSky=trialSky;
    secondCurve->prepare();
}
void prepareBalconyDay()
{
    if(!secondCurve || secondCurve->profileDay==day) return;
    // Simulation snapshots are copied for previews. Never change the live
    // curve while advancing an independent annual comparison.
    if(secondCurve.use_count()>1) secondCurve=std::make_shared<Life>(*secondCurve);
    secondCurve->day=day;
    secondCurve->prepareDay();
}
const energy::Hour& atHour(double h) const
{
    const int slot=int(h);
    if(!diffuse.empty())
    {
        if(h<beamEdges[0] && slot==int(beamEdges[0])) return diffuse[0];
        if(h>=beamEdges[1] && slot==int(beamEdges[1])) return diffuse[1];
    }
    return profile.h[slot];
}
// Per-panel Wh are metered by hour. Apportion this minute's independent
// AC and DC channels to those panels without allocating 1440 × 40 entries.
energy::MinutePower minuteFactors(double h,const energy::Hour& row) const
{
    if(!minutePower) return {};
    const int i=minuteOfDay(h);
    auto reading=(*minutePower)[i];
    if(!diffuse.empty())
    {
        if(&row==&diffuse[0] && i==minuteOfDay(beamEdges[0])) reading=shoulder[0];
        if(&row==&diffuse[1] && i==minuteOfDay(beamEdges[1])) reading=shoulder[1];
    }
    return {row.pv>0.?reading.pv/row.pv:0.,row.captureW>0.?reading.captureW/row.captureW:0.};
}
void sampleAuxiliary(const energy::Hour& row,double scale,double dcScale,double extra)
{
    joint.sun[0]=pv;
    joint.clip[0]=extra;
    joint.sun[1]=joint.clip[1]=0.;
    if(secondCurve)
    {
        const auto& other=secondCurve->atHour(hour);
        const auto weights=secondCurve->minuteFactors(hour,other);
        joint.sun[1]=scale*other.pv*weights.pv;
        joint.clip[1]=scale*other.captureW*weights.captureW;
    }
    levelSunW=joint.sun[0]+joint.sun[1];
    const auto* levels=loadseconds::enabled()?&spread():nullptr;
    levelled=levels && !levels->steady();
    joint.prepare(batteryCelsius(),policy==Policy::Reserve?reservePercent*.01:-1.,
                  !isolated && policy!=Policy::Direct,levelled);
    energy::SharedMeter::Flow flow;
    if(levelled)
    {
        const auto dispatch=[&]()
        {
            flow={};
            flow.bought=levels->other;
            for(int i=0;i<levels->size;++i) if(levels->p[i]>0.)
                flow.add(joint.at(levels->level(i)),levels->p[i]);
        };
        dispatch();
        for(int i=0;i<3;++i) if(joint.balance(i,flow)) dispatch();
    }
    else flow=joint.at(load);
    double received=0.,drawn=0.;
    for(int i=0;i<3;++i)
    {
        auto& b=joint.bank[i];
        b.accepted=flow.accepted[i];
        b.withdrawn=flow.withdrawn[i];
        charge+=flow.charge[i];
        discharge+=flow.discharge[i];
        received+=b.accepted;
        drawn+=b.withdrawn;
        if(b.wh>0. && flow.charge[i]<=0. && flow.discharge[i]<=0.)
            ownDrawW+=storagecycle::idleW(b.profile,b.stored<=b.reserve+energy::SharedMeter::tolerance);
    }
    if(charge>0.) batteryPoint.inLeg=received/charge;
    if(drawn>0.) batteryPoint.outLeg=discharge/drawn;
    balconyPV=joint.sun[1]+flow.capture[1];
    pv+=flow.capture[0]+balconyPV;
    if(flow.capture[0]>0.)
    {
        const double fraction=dcScale*flow.capture[0]/extra;
        for(int i=0;i<spec.count;++i)
            module[i]+=row.capturePart[i]*fraction*(faulted && fault==Fault::Shade && i==affected?.55:1.);
    }
    if(levelled) burst=std::max(0.,flow.bought-std::max(0.,load-(pv-charge+discharge)));
}
void integrateAuxiliary(double dt)
{
    for(auto& b:joint.bank)
    {
        acceptedWh+=dt*b.accepted;
        withdrawnWh+=dt*b.withdrawn;
        b.stored=std::clamp(b.stored+dt*(b.accepted-b.withdrawn),0.,b.wh);
    }
    stored=joint.sum();
}
