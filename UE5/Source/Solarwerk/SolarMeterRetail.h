#pragma once
#include "SolarMeterChoice.h"

namespace solar::meterprice
{
using Id=meterchoice::Id;
// Mini Power DE, 2026-12-30. Retail price before destination VAT.
// A reference price can exist even if the shop cannot supply the product.
struct Retail
{
    const char* sku=nullptr;
    const char* variant=nullptr;
    int cents=0;
    bool available=true;
};
constexpr Retail retail(Id id)
{
    switch(id)
    {
        case Id::Solix2: return {"10102","53049868878171",7390};
        case Id::Solix: return {"10101","48790792307035",6390};
        case Id::ZenCT: return {"12102","50996903444827",6890,false};
        case Id::ZenD0: return {"12100","50992231579995",5900};
        case Id::HoyCT: return {"23990","52502873211227",8900,false};
        case Id::ShellyPro: return {"38101","54212398809435",10290};
        case Id::TrackerIR: return {"33100","51310167621979",7500,false};
        case Id::EcoDual: return {"15101","54014264148315",9900};
        case Id::Dtsu: return {"13103","48457732358491",12990};
        case Id::Dhsu: return {"13018","52172996772187",12990};
        case Id::Shelly50: return {"38104","54308897456475",6290,false};
        default: return {};
    }
}
constexpr Id resolved(int profile,Id id)
{
    return id==Id::Legacy?meterchoice::next(profile,-1):id;
}
constexpr bool supplied(int profile,Id id)
{
    // STREAM 5000 / AC 5000 (15006 / 15003), HIT and the fixed LUNA kit.
    return (profile==16 && (id==Id::EcoDual || id==Id::Eco)) ||
           (profile>=8 && profile<=15 && id==Id::HitKit) || (profile==21 && id==Id::Dtsu);
}
constexpr int standalone(int profile,Id id)
{
    id=resolved(profile,id);
    if((profile==4 && id==Id::Solix2) || supplied(profile,id)) return 0;
    return retail(id).cents;
}
}
