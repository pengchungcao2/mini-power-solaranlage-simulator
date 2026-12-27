#pragma once

namespace solar
{
// The directional lights share lux. Compare the sky's intensity separately
// because it is a multiplier, not another source measured in lux.
struct YardLight
{
    float lux=0.f, sky=0.f;
    bool valid() const { return lux>0.f && sky>0.f; }
    bool risesFrom(YardLight prior) const
    {
        return lux>=4.f*prior.lux || sky>=4.f*prior.sky; // two stops
    }
};

struct YardExposure
{
    YardLight last{};
    bool rose=false;

    bool update(YardLight now,bool outdoor,bool rapid)
    {
        const bool compare=outdoor && last.valid() && now.valid();
        const bool rise=compare && now.risesFrom(last);
        // Very fast clocks can alternate noon and midnight on successive
        // frames. Always meter the bright arrival, but let normal adaptation
        // handle an immediate reversal rather than discard TSR every frame.
        const bool fall=compare && last.risesFrom(now) && !(rapid && rose);
        last=now;
        rose=rise;
        return rise || fall;
    }
};
}
