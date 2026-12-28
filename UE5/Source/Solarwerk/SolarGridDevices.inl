// Manufacturer AC charging limits, not bypass wattage. See research/spec/smard/grid-charging.md.
// Use factory plug power for MAX and the smaller of pack/input limits for modular units.
    if(id=="sb3pro") return {true,1200.};
    if(id=="sb4pro") return {true,2500.};
    if(id=="sbmax") return {true,3500.};
    if(id=="sbmaxac") return {true,3000.};
    if(id=="sf800pro2") return {true,1000.};
    if(id=="sf2400ac" || id=="sf2400acplus" || id=="sf2400pro") return {true,2400.};
    if(id=="sxt500" || id=="sxt500pro") return {true,2400.};
    if(id=="hb4020x" || id=="hb4020ac") return {true,b.storage()>4020.?2500.:2000.};
    if(id=="streamultra") return {true,1050.};
    if(id=="stream5000" || id=="streamac5000") return {true,b.storage()>5024.?3000.:2500.};
