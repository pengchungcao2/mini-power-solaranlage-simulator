#include "SolarRuntime.h"
#include "SolarLocalPicker.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
const TArray<uint8>& LocalRadiationBytes()
{
    static const TArray<uint8> Grid=[]()
    {
        TArray<uint8> Bytes;
        const FString File=FPaths::ProjectContentDir()/TEXT("Weather/Germany-2021-25.dwd");
        if(!FFileHelper::LoadFileToArray(Bytes,*File)) Bytes.Empty();
        return Bytes;
    }();
    return Grid;
}
}

solar::weather::LocalClimate solarcity::localData(const Coordinates& coords)
{
    if(coords.station<0 || coords.pasteError || coords.regionalOnly) return {};
    double lat=0.,lon=0.;
    if(!Coordinates::read(coords.values[0],90.,lat) || !Coordinates::read(coords.values[1],180.,lon) ||
       lat<47. || lat>56. || lon<5. || lon>16.) return {};
    // Round at the same precision used on reopening, before projecting.
    lat=std::round(lat*100000.)/100000.;
    lon=std::round(lon*100000.)/100000.;
    const auto& Grid=LocalRadiationBytes();
    solar::weather::local::Radiation Data;
    if(!solar::weather::local::lookup(Grid.GetData(),Grid.Num(),lat,lon,Data)) return {};
    return solar::weather::LocalClimate::from(Data,coords.station,lat,lon,coords.year);
}

bool solarcity::regionalDetail(int col,int row)
{
    if(!europe::inside(col,row)) return false;
    const int West=europe::west+col,South=europe::north-row-1;
    if(West<5 || West>15 || South<47 || South>55) return false;
    // The map and input are only read on the game thread. Cache the
    // presence mask; never scan large tiles on every frame.
    static uint8 Covered[9][11]{};
    auto& Flag=Covered[South-47][West-5];
    if(!Flag)
    {
        const auto& Bytes=LocalRadiationBytes();
        Flag=solar::weather::local::nearby(Bytes.GetData(),Bytes.Num(),West,South)?2:1;
    }
    return Flag==2;
}

const solarcity::Detail& solarcity::detailFor(int col,int row)
{
    static Detail Cached;
    static const Detail Empty;
    if(!regionalDetail(col,row)) return Empty;
    const int West=europe::west+col,South=europe::north-row-1;
    if(Cached.grid.west==West && Cached.grid.south==South) return Cached;
    const auto& Bytes=LocalRadiationBytes();
    Cached.grid=solar::weather::local::tile(Bytes.GetData(),Bytes.Num(),West,South);
    Cached.places.clear();
    struct Place { const char* text; int lat,lon; };
    static const Place Towns[]={
#include "SolarLocalPlaces.inl"
    };
    for(const auto& Town:Towns)
    {
        if(Town.lon<West*100000 || Town.lon>=(West+1)*100000 ||
           Town.lat<=South*100000 || Town.lat>(South+1)*100000) continue;
        solar::weather::local::Radiation Light;
        if(solar::weather::local::lookup(Bytes.GetData(),Bytes.Num(),Town.lat/100000.,Town.lon/100000.,Light)
           && Cached.grid.contains(Light.cell)) Cached.places.push_back({Town.text,Light.cell});
    }
    return Cached;
}
