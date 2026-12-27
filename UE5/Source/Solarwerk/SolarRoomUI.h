#pragma once

#include "SolarFront.h"
#include "SolarHouseControls.h"
#include "SolarLife.h"
#include "GameFramework/PlayerController.h"
#include <array>

namespace solarhome
{
using solarfront::Rect;
constexpr Rect floorButton(bool browsing) { return {30,browsing?411.f:508.f,275,45}; }
constexpr Rect add{30,563,275,45}, inspect{30,618,275,45};
constexpr Rect roomArea{310,157,795,555}, card{1112,175,298,526};
constexpr Rect orbitLeft{531,667,48,38}, orbitReset{587,667,256,38}, orbitRight{851,667,48,38};
constexpr Rect previous{1130,191,40,38}, next{1352,191,40,38};
constexpr Rect moveDevice{1130,575,262,44}, other{1130,633,262,44};
constexpr Rect rotate{1130,382,262,44};
constexpr Rect appliances{1130,186,128,34}, furniture{1264,186,128,34};
constexpr Rect furniturePrev{1130,509,44,40},furnitureNext{1348,509,44,40};
constexpr Rect furnitureSection(int i) { return {30,466.f+i*47.f,275,42}; }
constexpr Rect category(int i)
{
    const bool single=i==solar::roomPages-1 && solar::roomPages%2;
    return {30.f+(i%2)*141.f,466.f+(i/2)*47.f,single?275.f:134.f,42};
}
constexpr Rect changeWatts{1130,522,262,41};
constexpr Rect keypad(int i) { return {1130.f+(i%3)*89.f,336.f+(i/3)*53.f,84,47}; }
constexpr int keyValue(int i) { return i==10?0:i+1; }
inline constexpr const TCHAR* categories[]={
#define SOLAR_APPLIANCE_GROUP(Label) TEXT(Label),
#include "SolarAppliances.inl"
#undef SOLAR_APPLIANCE_GROUP
};
static_assert(UE_ARRAY_COUNT(categories)==solar::roomPages);
static_assert(category(0).y>floorButton(true).y+floorButton(true).h);
static_assert(category(solar::roomPages-1).y+category(solar::roomPages-1).h<=701);
constexpr Rect choose(int i) { return {1130,226.f+i*44.f,262,39}; }
static_assert(choose(solar::roomRows-1).y+choose(solar::roomRows-1).h<other.y);
static_assert(UE_ARRAY_COUNT(solar::houseui::furnitureSections)==solar::furniturePages);
static_assert(choose(solar::furnitureRows-1).y+choose(solar::furnitureRows-1).h<furniturePrev.y);
static_assert(furnitureSection(solar::furniturePages-1).y+furnitureSection(0).h<=701);
constexpr Rect mode(int i) { return {1130.f+i*89.f,353,84,41}; }
constexpr Rect timeStep(int row,int side) { return {1191.f+side*155.f,416.f+row*53.f,46,41}; }
constexpr Rect flip{1175,187,154,38}, list{89,177,1262,525};
constexpr Rect entry(int i) { return {109,231.f+i*63.f,294,48}; }
constexpr Rect step(int i,int row,int side) { return {581.f+row*188.f+side*110.f,231.f+i*63.f,42,46}; }
constexpr Rect cycle(int i) { return {957,231.f+i*63.f,211,48}; }
inline constexpr const TCHAR* names[]={
    TEXT("Kühlschrank"),TEXT("Fernseher"),TEXT("Geschirrspüler"),TEXT("Waschmaschine"),
    TEXT("Stehlampe"),TEXT("Herd"),TEXT("Computer"),TEXT("Ventilator"),TEXT("Trockner"),
    TEXT("Sofa"),TEXT("Bücherregal"),TEXT("Beistelltisch"),
#define SOLAR_APPLIANCE(Key,Label,...) TEXT(Label),
#include "SolarAppliances.inl"
#undef SOLAR_APPLIANCE
    TEXT("Doppelbett"),TEXT("Kleiderschrank"),TEXT("Essgruppe"),
#define SOLAR_DECOR(Key,Label,D,W,H) TEXT(Label),
#include "SolarDecorList.inl"
#undef SOLAR_DECOR
};
static_assert(UE_ARRAY_COUNT(names)==solar::roomKinds);

inline FString time(const solar::RoomDevice& a,int row)
{
    return FString::Printf(TEXT("%02d:%02d"),row?a.end:a.start,row?a.endMinute:a.startMinute);
}
inline FString consumption(double value)
{
    if(value>0. && value<1.) return FString::Printf(TEXT("%.1f Wh"),value*1000.).Replace(TEXT("."),TEXT(","));
    return FString::Printf(TEXT("%.2f kWh"),value).Replace(TEXT("."),TEXT(","));
}
inline bool project(APlayerController* pc,solar::V p,FVector2D& at)
{
    int32 w=0,h=0;
    pc->GetViewportSize(w,h);
    const float scale=FMath::Min(w/1440.f,h/810.f);
    if(scale<=0.f || !pc->ProjectWorldLocationToScreen({p.x,p.y,p.z},at)) return false;
    at.X=(at.X-w*.5)/scale+720.;
    at.Y=(at.Y-h*.5)/scale+405.;
    return true;
}
inline bool ray(APlayerController* pc,float x,float y,FVector& origin,FVector& direction)
{
    int32 w=0,h=0;
    pc->GetViewportSize(w,h);
    const float scale=FMath::Min(w/1440.f,h/810.f);
    return scale>0.f && pc->DeprojectScreenPositionToWorld((x-720.f)*scale+w*.5f,
        (y-405.f)*scale+h*.5f,origin,direction);
}

// Use the very same displaced targets for drawing and hit testing. Keep a
// clear margin around both sidebars and the orbit controls on crowded floors.
struct Marker { double x=0.,y=0.,fromX=0.,fromY=0.; bool visible=false; };
inline std::array<Marker,solar::roomObjects> markers(APlayerController* pc,const solar::Build& b,
                                                    const solar::Life& life,solar::Face floor)
{
    std::array<Marker,solar::roomObjects> result{};
    for(int i=0;i<life.items();++i)
    {
        const auto& d=life.apps[i];
        FVector2D anchor;
        if(d.floor!=floor || !project(pc,d.marker(b),anchor) ||
           !roomArea.hit(float(anchor.X),float(anchor.Y))) continue;
        auto& m=result[i];
        double best=1.e7;
        for(int ring=0;ring<=5 && !m.visible;++ring)
            for(int u=-ring;u<=ring;++u) for(int v=-ring;v<=ring;++v)
            {
                if(std::max(std::abs(u),std::abs(v))!=ring) continue;
                const double x=std::clamp(double(anchor.X),329.,1088.)+36.*u;
                const double y=std::clamp(double(anchor.Y),176.,649.)+36.*v;
                const double dist=(x-anchor.X)*(x-anchor.X)+(y-anchor.Y)*(y-anchor.Y);
                if(dist>=best || x<329. || x>1088. || y<176. || y>649.) continue;
                bool clear=true;
                for(int j=0;j<i;++j) if(result[j].visible &&
                   std::abs(x-result[j].x)<35. && std::abs(y-result[j].y)<35.) {clear=false; break;}
                if(clear) {best=dist; m={x,y,anchor.X,anchor.Y,true};}
            }
    }
    return result;
}

// All room meshes are batched with collision disabled. Pick either the small
// marker or the nearest appliance casing along the pointer's actual view ray.
inline int pick(APlayerController* pc,const solar::Build& b,const solar::Life& life,
                solar::Face floor,float x,float y)
{
    int marker=-1,body=-1;
    double nearMarker=17.,nearBody=1.e7;
    const auto targets=markers(pc,b,life,floor);
    FVector origin,direction;
    const bool valid=ray(pc,x,y,origin,direction);
    for(int i=0;i<life.items();++i)
    {
        const auto& d=life.apps[i];
        if(d.floor!=floor) continue;
        const auto& at=targets[i];
        if(at.visible)
        {
            const double dist=std::hypot(at.x-x,at.y-y);
            if(dist<nearMarker) { nearMarker=dist; marker=i; }
        }
        if(!valid) continue;
        if(d.pickBody(b,{origin.X,origin.Y,origin.Z},{direction.X,direction.Y,direction.Z},nearBody)) body=i;
    }
    return marker>=0?marker:body;
}

inline bool pointAtFloor(APlayerController* pc,const solar::Build& b,solar::Life::Interior& room,
                         float x,float y)
{
    auto& d=room.preview;
    FVector origin,direction;
    if(!ray(pc,x,y,origin,direction) || direction.Z>=-.001) return false;
    const auto base=b.surface({d.floor,b.house().front,0.});
    const FVector p=origin+direction*((base.z-origin.Z)/direction.Z);
    const double u=p.X-base.x,v=p.Y-base.y;
    d.x=std::round(u/5.)*5.;
    d.y=std::round(v/5.)*5.;
    // Snap the original item back into its exact niche, keeping the countertop
    // and the underside of built-in machines at their proper elevations.
    if(!b.design.custom && room.slot<solar::roomDefaults && d.floor==solar::livingFloor(b) &&
       std::abs(u-d.model().x)<d.model().depth*.5 && std::abs(v-d.model().y)<d.model().width*.5)
    {
        d.x=d.model().x;
        d.y=d.model().y;
        d.turn=0;
    }
    return true;
}
}
