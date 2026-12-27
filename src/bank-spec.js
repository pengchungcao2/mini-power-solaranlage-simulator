// Four MPPT inputs in the game and in imported test projects.
// SunEnergyXT 500 · https://www.sunenergyxt.com/details-500-series
// Two-module groups are a game scenario, not an electrical approval.
export const isSXT=id=>id==='sxt500'||id==='sxt500pro'
export const inputWatts=id=>id==='sf2400pro'?750:isSXT(id)?625:id==='solix'||id==='sb3pro'?900:1250
export const maxBranches=id=>isSXT(id)||id==='solix'?2:3
export const bankHead=id=>isSXT(id)||['sb3pro','sb4pro','stream5000'].includes(id)
export const comparisonInput=(p,v)=>v.integrated&&(bankHead(v.b?.id)||v.b?.id==='sf2400pro')?inputWatts(v.b.id):p.dev==='solix'?900:1250
export const sxtWarning='Nur im Spiel. Zwei Module an einem Eingang können 625 W, 22 A Eingangsstrom oder 25 A Kurzschlussstrom überschreiten. Nicht nachbauen!'
