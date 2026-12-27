#pragma once

#include "SolarFeedback.h"
#include <vector>

namespace solar::sounds
{
// One-shot sound design. Each impact combines filtered friction noise with a
// damped material resonance, in mono signed PCM. No tracks or external files.
constexpr int rate=48000;
struct Effect
{
    const char* name;
    int ms,hz,hits;
    double brightness,friction,peak;
};
inline constexpr Effect effects[]={
    {"quiet",  0,   0,0, .00,.00,.00},
    {"tap",   41,1160,1, .34,.37,.11},
    {"stamp",127, 185,2, .28,.51,.22},
    {"brake",244,  95,1, .12,.91,.17},
    {"carton",183,177,4, .44,.95,.18},
    {"lift",  97, 188,1, .12,.83,.14},
    {"seat", 122, 148,2, .29,.58,.21},
    {"foot",  86, 126,1, .17,.69,.10},
    {"drill",181, 410,8, .18,.73,.16},
    {"ratchet",126,1700,5,.42,.71,.13},
    {"lock",  93, 762,2, .34,.44,.19},
    {"cut",   85, 972,2, .64,.90,.17},
    {"strip",145, 588,1, .47,.94,.13},
    {"plug",  97, 515,2, .39,.40,.19},
    {"relay",142, 320,2, .38,.49,.21},
    {"reject",113,146,2, .24,.35,.15},
    {"unlock",104,850,2, .57,.46,.18},
    {"credit",129,2130,3,.63,.24,.14}
};
static_assert(sizeof(effects)/sizeof(effects[0])==int(Cue::Count));

inline std::vector<std::int16_t> synth(Cue cue)
{
    const auto& e=effects[int(cue)];
    const int size=e.ms*(rate/1000);
    std::vector<std::int16_t> pcm(size);
    std::uint32_t seed=21431u+unsigned(cue);
    double low=0.,body=0.,peak=1.;
    const bool scrape=cue==Cue::Carton || cue==Cue::Strip || cue==Cue::Brake || cue==Cue::Drill;
    for(int i=0;i<size;++i)
    {
        const double t=double(i)/size;
        const double p=t*e.hits;
        const double u=p-int(p);
        seed=1664525u*seed+1013904223u;
        const double noise=double(seed>>8)/8388608.-1.;
        low+=(noise-low)*e.brightness;
        body+=(low-body)*.028;
        const double impact=std::min(1.,u*36.)*(1.-u)*(1.-u)*(1.-u);
        const double rubbing=scrape ? .64*std::sin(3.14159265*t) : 0.;
        // The small metal impact has stable, inharmonic resonances.
        const bool coin=cue==Cue::Credit;
        const double phase=6.2831853*e.hz*(u*size/(rate*e.hits))*(coin?1.:1.09-.18*u);
        const double ring=std::sin(phase)+.23*std::sin(phase*2.39)+(coin?.33*std::sin(phase*1.67):0.);
        const double sound=(1.-e.friction)*ring*impact+
            e.friction*(low-body)*(impact+rubbing)*1.55;
        const double sample=std::clamp(sound*12000.*(1.-t*.32),-30000.,30000.);
        peak=std::max(peak,std::abs(sample));
        pcm[i]=std::int16_t(sample);
    }
    const double level=e.peak*32767./peak;
    for(auto& v:pcm) v=std::int16_t(double(v)*level);
    return pcm;
}
}
