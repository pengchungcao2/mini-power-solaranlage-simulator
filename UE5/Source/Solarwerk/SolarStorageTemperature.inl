// Internal assumptions and the T1..T11 measurements are documented in
// research/spec/storage.md and storage-dispatch.md. Battery temperature is
// independent of PV module temperature. No hidden persistent thermal state.
inline Climate singleClimate(std::string_view id,Path path,double t,double inW,double outW)
{
    id=standby::trialBase(id);
    const bool ac=path==Path::AC;
    const bool anker=id.starts_with("sb") && id!="sb1", stream=id.starts_with("stream");
    const bool zendure=id.starts_with("sf") || id=="hyper2000" || id=="hallhyper2000";
    const bool hoy=id.starts_with("hb"), sxt=id.starts_with("sxt");
    const bool ab3000x=id=="sf2400ac";
    // These IDs have LFP evidence, but no family-specific heater allowance.
    // Keep DC buffers on their original conversion path.
    const bool extraLfp=id=="aura5000" || id=="msa2" || id=="venusd" ||
        id=="jupiterc" || id=="jupitere" || id=="jupitercplus" || id=="venusa" ||
        id=="venusc" || id=="venuse2" || id=="venuse3" || id=="hp2000ultra" ||
        id=="avocadoorbitm" || id=="conowcbe2000pro" || id=="conowlyra2500pro" ||
        id=="indevolt3000pro" || id=="solakonone" || id=="maxxicharge5v2" ||
        id=="solmate3" || id=="sb1" || id=="pvhub1200" || id=="pvhub2000";
    const bool lfp=anker || stream || zendure || hoy || sxt || extraLfp;
    if(!lfp) return {inW,outW};
    const bool upTo60=ab3000x || id=="aura5000" || id=="jupitercplus" ||
        id=="venusa" || id=="venusd" || id=="pvhub2000";
    const double maxC=id=="pvhub1200"?45.:upTo60?60.:55.;
    if(t< -20. || t>maxC) return {0.,0.};
    const double hotStart=sxt || id=="hp2000ultra"?45.:id=="solmate3"?40.:35.;
    const double hot=interpolate(t,hotStart,maxC,1.,.5);
    // Relative cell efficiency near 0.5 C, J. Power Sources Fig. 6d.
    // Cap the penalty at the coldest measured point. No hot-cell bonus.
    const double leg=lfp?std::sqrt(interpolate(t,10.,25.,.97,1.)):1.;
    const double cold=lfp?interpolate(t,0.,10.,.5,1.):1.;
    Climate c{inW*hot,outW*hot*cold,leg};
    const bool chargeFromZero=id=="msa2" || id=="conowcbe2000pro" ||
        id=="sb1" || id=="pvhub1200";
    if(((ab3000x || id=="conowcbe2000pro") && t>50.) ||
       (id=="pvhub2000" && t>55.) || (chargeFromZero && t<0.))
    {
        c.chargeW=0.;
        return c;
    }

    double watts=inW;
    if(anker)
    {
        const double a=t<12.?interpolate(t,3.,12.,300.,580.):
            t<19.?interpolate(t,12.,19.,580.,860.):interpolate(t,19.,26.,860.,1800.);
        const double b=t<11.?interpolate(t,3.,11.,200.,370.):
            t<18.?interpolate(t,11.,18.,370.,550.):interpolate(t,18.,22.,550.,1000.);
        // Scale the one-unit DC temperature curve to the documented expanded
        // limit. Relative derating of additional packs is a model assumption.
        if(id=="sb3pro") watts=!ac && inW>1800.?a*inW/1800.:a;
        else if(id=="sb2ac") watts=b;
        else watts=inW*.5*(a/1800.+b/1000.);
        if(t<3.) c.heatW=interpolate(t,-18.,3.,135.,0.); // T1, midpoint
    }
    else if(stream)
    {
        const bool large=id=="stream5000" || id=="streamac5000";
        watts=inW*interpolate(t,16.,19.,700./2500.,1.); // T3
        const double on=large?10.:5.;
        if(t<=on) c.heatW=interpolate(t,-18.,on,135.,0.);
    }
    else if(id=="hb1920ac")
    {
        watts=t<18.?200.:1000.; // T4, only for this AC model
        if(t<9.) c.heatW=interpolate(t,-20.,9.,150.,0.);
    }
    else if(zendure)
    {
        const double plus=t<14.?interpolate(t,3.,14.,370.,800.):interpolate(t,14.,21.,800.,1200.);
        if(id=="sf800plus") watts=plus;
        else if(id=="sf4000mixpro" && t<6.) watts=t<3.?interpolate(t,1.5,3.,163.,804.):
            interpolate(t,3.,6.,804.,1206.);
        else if(id=="sf2400pro" || id=="sf800pro")
        {
            // T5 and T7 reach the full limit after preheating.
        }
        else if(id!="sf4000mixpro") watts=inW*plus/1200.;
        if(t<0.)
        {
            const double heat=id=="sf800pro" && ac?90.:ac?75.:22.;
            c.heatW=interpolate(t,-15.,0.,heat,0.);
        }
    }
    else if(id=="venusd") watts=inW*interpolate(t,-5.5,20.,.625,1.); // T10
    else
    {
        // T4's AC point cannot be transferred to the 4020 products.
        watts=inW*interpolate(t,5.,15.,.3,1.);
        if(t<0. && hoy) c.heatW=interpolate(t,-20.,0.,150.,0.);
    }
    c.chargeW=std::min(c.chargeW,watts);
    return c;
}
inline Climate limits(const Profile& p,double t,double inW,double outW)
{
    Climate result{0.,0.,0.};
    for(int i=0;i<p.count;++i)
    {
        const auto c=singleClimate(p.device[i]->id,p.pathFor(i),t,inW*p.share[i],outW*p.share[i]);
        result.chargeW+=c.chargeW;
        result.dischargeW+=c.dischargeW;
        result.heatW+=c.heatW*p.parallelAC;
        result.leg+=p.share[i]*c.leg;
    }
    return result;
}
