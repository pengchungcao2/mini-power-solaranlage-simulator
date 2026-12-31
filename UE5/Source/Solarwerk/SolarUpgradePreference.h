#pragma once
#include "SolarSelection.h"
#include "SolarAuxiliary.h"

// Preferences only choose the initial quote. They never filter the shop,
// alter an existing installation or bypass the review and payment steps.
namespace solar::addon
{
struct Pick
{
    int offer=-1;
    int extra=0; // the first AB3000X is already included with the 2400 AC
};
inline constexpr int ab3000x=9;
inline constexpr std::string_view storeKeys[]={
    "streamac5000","sf2400ac","sf2400acplus","sbmaxac","sf3000mixacplus",
    "sf4000mixacplus","streamac5000x2","streamac5000x3"
};
static_assert(std::size(storeKeys)==acStoreCount);

// Most recently added compatible model wins. A selected Gateway favours
// the corresponding parallel kit over a single STREAM AC 5000.
template<class Accept>
inline Pick storage(const Selection& library,Accept accept)
{
    const bool gateway=library.has(Selection::firstDock+1);
    auto parallel=[&]()
    {
        for(auto it=library.keys.rbegin();it!=library.keys.rend();++it)
            for(int id:{6,7}) if(*it==storeKeys[id] && accept(id,0)) return id;
        return accept(6,0)?6:accept(7,0)?7:-1;
    };
    for(auto it=library.keys.rbegin();it!=library.keys.rend();++it)
    {
        const std::string_view token=*it;
        if(token=="sf2400ac2" || token=="sf2400ac3" || token=="sf2400ac4")
        {
            const int extra=token.back()-'1';
            if(accept(1,extra)) return {1,extra};
        }
        for(int id=0;id<acStoreCount;++id)
        {
            if(token!=storeKeys[id]) continue;
            if(gateway && id==0)
                if(const int joined=parallel();joined>=0) return {joined};
            if(accept(id,0)) return {id};
        }
    }
    if(gateway) return {parallel()};
    return {};
}

inline Pick preferred(const Game& game,const Selection& library,int first)
{
    if(first<0) return {};
    if(std::none_of(library.keys.begin(),library.keys.end(),[](std::string_view key)
        { return !key.starts_with("unit-") && !key.starts_with("map-"); })) return {first};
    const auto base=game.upgradeOffer(first);
    if(!base.valid() || base.addPanel()) return {first};
    const int count=game.upgradeCount();
    if(base.addAC())
    {
        int offers[acStoreCount];
        std::fill_n(offers,acStoreCount,-1);
        for(int i=first;i<count;++i)
        {
            const auto q=game.upgradeOffer(i);
            if(q.addAC()) offers[q.acStore]=i;
        }
        const auto match=storage(library,[&](int store,int extra)
        {
            const int index=offers[store];
            return index>=0 && (!extra || game.upgradePackLimit(index,ab3000x)>=extra);
        });
        if(match.offer>=0) return {offers[match.offer],match.extra};
        // A selected accessory can point to a compatible system, but on
        // its own never adds a paid pack to that system.
        for(auto it=library.keys.rbegin();it!=library.keys.rend();++it)
        {
            if(!it->starts_with("pack-")) continue;
            const int pack=Selection::pack(Selection::index(*it));
            for(int id=0;id<acStoreCount;++id)
                if(offers[id]>=0 && acStackLimit(id,pack)>0) return {offers[id]};
        }
        return {first};
    }
    for(auto it=library.keys.rbegin();it!=library.keys.rend();++it)
    {
        if(!it->starts_with(base.expansion()?"pack-":"dock-")) continue;
        const int id=Selection::index(*it);
        if(id<0) continue;
        for(int i=first;i<count;++i)
        {
            const auto q=game.upgradeOffer(i);
            if(base.expansion()?q.expansion() && q.pack==Selection::pack(id):
                                q.pair() && q.dock==Selection::dock(id)) return {i};
        }
    }
    return {first};
}

inline UpgradeOffer preview(const Game& game,const Selection& library,int first)
{
    const auto pick=preferred(game,library,first);
    auto q=game.upgradeOffer(pick.offer);
    if(pick.extra && game.upgrade.packOffer!=pick.offer)
        q=retrofit::bundle(game.cfg,q,ab3000x,pick.extra,&game);
    return q;
}

inline Pick shared(const Build& b,const Selection& library)
{
    if(b.hasACStore() || b.sharedStore>=0) return {};
    return storage(library,[&](int store,int extra)
    {
        return !extra || (acceptsACStore(b.unit,store) && !b.storage());
    });
}
inline auxiliary::Choice initial(const Build& b,const Selection& library)
{
    const auto ac=shared(b,library);
    if(ac.offer<0) return auxiliary::initial(b);
    auto choice=auxiliary::current(b);
    // sharedStore has no pack field. Never substitute a 1-pack kit for
    // a selected multi-pack kit or sell new balcony panels alongside it.
    if(!ac.extra) choice.store=ac.offer;
    return choice;
}
inline int kitShortcut(const Game& game,const Selection& library)
{
    const int extra=shared(game.cfg,library).extra;
    if(!extra || !retrofit::acceptsAC(game)) return 0;
    const auto quote=retrofit::acQuote(game,1);
    return quote.valid() && retrofit::packLimit(game.cfg,quote,ab3000x)>=extra?extra+1:0;
}
}
