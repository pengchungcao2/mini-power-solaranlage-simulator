// Planning-only comparison. Keep the same dated sky, module temperature,
// shadows, string mismatch, AC cap and policy on both sides. Disable only
// the independent tracker limits on the reference installation.
struct InputYear
{
    double reference=0.,planned=0.;
    double lost() const { return std::max(0.,reference-planned); }
    double fraction() const { return reference>0.?lost()/reference:0.; }
    bool discourage() const { return reference>0. && planned*10.<reference*9.; }
};
inline InputYear inputYear(const ArraySpec& spec,int column=0)
{
    InputYear result;
    if(!spec.tracked() || spec.inputs.unsafe() || spec.city<0 || spec.city>=weather::cityCount) return result;
    auto reference=spec;
    reference.applyLimits=false;
    const int policy=std::clamp(column,0,profiles-1);
    MinuteDay minutes;
    std::vector<Flow> rows;
    for(int m=0;m<12;++m)
    {
        const MonthShape shape(spec,m);
        for(int d=1;d<=weather::days[m];++d)
        {
            auto yield=[&](const ArraySpec& b)
            {
                const bool capture=policy && b.dcChargeW>0.;
                auto day=production(b,m,nullptr,Irradiance::Typical,d,&shape,capture?&minutes:nullptr);
                double value=day.kWh();
                if(capture)
                {
                    dispatchMinutes(day,policy,minutes,rows);
                    for(const auto& row:day.h) value+=row.captured*.001;
                }
                return value;
            };
            result.reference+=yield(reference);
            result.planned+=yield(spec);
        }
    }
    return result;
}
