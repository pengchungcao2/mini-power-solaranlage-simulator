#pragma once

#include <atomic>
#include <cstdint>

namespace solar::delivery
{
// Mini Power residential PV, EUR, mainland standard delivery. The destination
// is independent of the climate station and UI language. Prices in cents.
// See research/spec/minute-validation-1012.md for scope and checkout fixtures.
struct Market { const char* code; int vatBps,rigid; };
inline constexpr Market countries[]={
    {"DE",0,9900},{"AT",2000,9900},{"BE",2100,11900},{"BG",2000,11900},
    {"HR",2500,11900},{"CZ",2100,11900},{"DK",2500,11900},{"EE",2400,11900},
    {"ES",2100,17900},{"FI",2550,11900},{"FR",2000,11900},{"GR",2400,11900},
    {"HU",2700,11900},{"IE",2300,17900},{"IT",1000,11900},{"LT",2100,11900},
    {"LU",1700,11900},{"LV",2100,11900},{"NL",2100,11900},{"PL",2300,11900},
    {"PT",2300,17900},{"RO",2100,17900},{"SE",2500,11900},{"SI",2200,11900},
    {"SK",2300,11900}
};
inline constexpr int countryCount=int(sizeof(countries)/sizeof(countries[0]));
inline std::atomic<int> selectedCountry{0};
inline int countryIndex() { return selectedCountry.load(); }
inline const char* countryCode() { return countries[countryIndex()].code; }
inline int rateBps() { return countries[countryIndex()].vatBps; }
inline void selectRelative(int delta)
{
    selectedCountry.store((countryIndex()+delta%countryCount+countryCount)%countryCount);
}
inline constexpr int thresholdGrams=40000,freightCents=9900;
enum class Contents { Equipment, Modules, Mounts, Flexible, SmallParts, CompleteKit };
// A loose goods cart is not a single complete-kit variant. Count each
// carton separately. Only the most expensive applicable service is charged.
constexpr int fee(long long heaviest,Contents items=Contents::Equipment,int count=1,int country=0)
{
    if(items==Contents::Modules || items==Contents::CompleteKit)
        return country==0 && (count>=10 || items==Contents::CompleteKit)?0:countries[country].rigid;
    if(items==Contents::Flexible) return country==0 && count>=8?0:7900;
    if(country==0) return items==Contents::SmallParts && count<8?390:0;
    if(items==Contents::Equipment && heaviest>thresholdGrams) return country==1?4900:6900;
    return country==1?1490:1990;
}
constexpr int tax(int cents,int country)
{
    return int((std::int64_t(cents)*countries[country].vatBps+5000)/10000);
}
struct Charges
{
    int shipping=0,vat=0;
    int total() const { return shipping+vat; }
};
struct Shipment
{
    Contents kind=Contents::Equipment;
    int count=1,heaviest=0;
    bool separateMeter=false;
    // 12218/12219/12221 have a dedicated freight profile, despite their
    // individual cartons. 12220 currently uses the ordinary package rate.
    bool freightProfile=false;
    bool pallet() const
    {
        return kind==Contents::Modules || kind==Contents::Flexible || kind==Contents::CompleteKit ||
               (kind==Contents::Equipment && heaviest>thresholdGrams);
    }
    Charges calculate(int net,int country=countryIndex()) const
    {
        int shipping=fee(freightProfile?thresholdGrams+1:heaviest,kind,count,country);
        // SKU 38101 has its own delivery group in Shopify checkout.
        if(separateMeter) shipping+=fee(0,Contents::Equipment,1,country);
        return {shipping,tax(net,country)+tax(shipping,country)};
    }
};
// Preserve historical totals without repricing a saved purchase for today's
// destination. Both the merchandise and final payment already exist on disk.
inline Charges paid(int extra,const auto& calculate)
{
    if(extra==0) return {};
    for(int i=0;i<countryCount;++i)
    {
        const auto c=calculate(i);
        if(c.total()==extra) return c;
    }
    return {-1,0};
}
constexpr Shipment modules(int panel,int count)
{
    return {panel==3?Contents::Flexible:Contents::Modules,count,0};
}
}
