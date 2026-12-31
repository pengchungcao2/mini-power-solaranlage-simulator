// Manufacturer AC charging limits, not bypass wattage. See research/spec/smard/grid-charging.md.
// Use factory plug power for MAX and the smaller of pack/input limits for modular units.
    if(id=="sb3pro") return {true,1200.};
    if(id=="sb4pro") return {true,2500.};
    if(id=="sbmax") return {true,3500.};
    if(id=="sbmaxac") return {true,b.acLimitW()>800?double(maxACDedicatedW):3000.};
    if(id=="sf3000mixacplus" || id=="sf4000mixacplus" || id=="sf4000mixpro")
        return {true,std::min(b.acLimitW(),id=="sf3000mixacplus"?3000.:4000.)};
    if(id=="sf800pro2") return {true,1000.};
    // Trial units, including one AB2000X on the 1600 AC+. AC input
    // ratings and variant boundaries in research/spec/lab-comparison-1011.md.
    // A17C2 without an expansion pack. Anker's time-of-use mode:
    // https://www.ankersolix.com/de/blogs/balkonkraftwerk-mit-speicher/solarbank2ac-ac-kopplung
    // MS-A2 EU V1.3 p.2: 1000 VA per unit. The qualified pair is limited
    // to the signed level, with no change to the original PV inverter.
    if(id=="msa2") return {true,b.msa2ConverterW()};
    if(id=="sb2ac" || id=="sf800pro" || id=="hb1920ac") return {true,1000.};
    if(id=="sf1600acplus") return {true,1600.};
    if(id=="venusa") return {true,1200.};
    if(id=="venusd") return {true,2200.};
    if(id=="venuse3") return {true,2500.};
    if(id=="sf2400ac" || id=="sf2400acplus" || id=="sf2400pro") return {true,2400.};
    if(id=="sxt500" || id=="sxt500pro") return {true,2400.};
    if(id=="hb4020x" || id=="hb4020ac") return {true,b.storage()>4020.?2500.:2000.};
    if(id=="streamultra") return {true,1050.};
    if(id=="streamac5000") return {true,double(b.streamACPowerW())};
    if(id=="stream5000") return {true,b.storage()>5024.?3000.:2500.};
