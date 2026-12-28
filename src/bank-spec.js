import {solarbankMax} from './solarbank-max-spec.js'
// Signed single-unit game comparison. A BP2700 adds capacity only.
export const sb3ComparisonWatts=1200
// Four parallel MPPT inputs, except AE111 with three series inputs.
// SunEnergyXT 500 · https://www.sunenergyxt.com/details-500-series
// Two-module groups are a game scenario, not an electrical approval.
export const isSXT=id=>id==='sxt500'||id==='sxt500pro'
export const inputWatts=id=>id===solarbankMax.id?solarbankMax.inputWatts:id==='sf2400pro'?750:isSXT(id)?625:id==='solix'||id==='sb3pro'?900:1250
export const maxBranches=id=>isSXT(id)||id==='solix'?2:3
export const bankHead=id=>isSXT(id)||['sb3pro','sb4pro','stream5000'].includes(id)
export const comparisonInput=(p,v)=>v.integrated&&(bankHead(v.b?.id)||v.b?.id==='sf2400pro'||v.b?.id===solarbankMax.id)?inputWatts(v.b.id):p.dev==='solix'?900:1250
export const sxtWarning='SunEnergyXT 500 / Pro · Simulation mit 2.500 W gesamt. Gerät je Eingang 625 W, 22 A, max. 25 A Kurzschlussstrom.'
