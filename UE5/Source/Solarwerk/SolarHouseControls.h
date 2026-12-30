#pragma once

// Letterboxed canvas coordinates, shared by the hit tests and the HUD.
namespace solar::houseui
{
struct Button
{
    float x,y,w,h;
    constexpr float center() const { return x+w*.5f; }
    constexpr float mid() const { return y+h*.5f; }
    constexpr bool hit(float u,float v) const { return u>=x && u<x+w && v>=y && v<y+h; }
};
constexpr Button tab(int i) { return {68.f+i*101.f,122,98,51}; }
constexpr Button undo{362,34,126,43},redo{496,34,126,43};
constexpr Button view{630,34,102,43},colourPlan{740,34,102,43},blueprint{850,34,104,43};
constexpr Button grid{966,34,78,43},dimensions{1052,34,100,43};
constexpr Button roofSize(int axis) { return {76.f+198*axis,577,190,42}; }
constexpr Button roofEntry(int axis) { return {114.f+198*axis,577,114,42}; }
// Distance of the selected roof object or reserved patch from the left and
// from the upper edge of the drawn surface, below the drawing.
constexpr Button roofPlace(int axis) { return {628.f+258*axis,680,150,30}; }
constexpr Button minus{1160,34,38,43},fit{1198,34,62,43},plus{1260,34,38,43},overview{1306,34,100,43};
constexpr Button angle(int i) {return {966.f+i*112.f,34,104,43};}
constexpr Button storey(int i) { return {76.f+198*i,189,190,39}; }
constexpr Button draw{76,238,190,40},snap{274,238,190,40};
constexpr Button preset(int i) { return {76.f+132*i,317,124,59}; }
constexpr Button sample(int i,int row)
{
    const float top[]={220,313,406,499,409,490};
    return {76.f+66*i,top[row],58,row<4?49.f:40.f};
}
constexpr Button outsideReset{76,571,388,41},indoorReset{76,562,190,44},classic{274,562,190,44};
constexpr Button catalogue{76,238,190,40},electric{274,238,190,40};
inline constexpr const wchar_t* furnitureSections[]={L"Wohnen",L"Küche",L"Wohnzimmer",L"Schlafen & Bad"};
constexpr Button category{76,287,388,39};
constexpr Button object(int i,bool furniture)
{
    return {76,333.f+i*(furniture?47.f:32.f),388,furniture?43.f:30.f};
}
constexpr Button pick{1134,162,252,43};
constexpr Button snapApps{1134,628,252,36};
constexpr Button prop(int row) { return {1134,240.f+row*68.f,252,39}; }
constexpr Button input(int row) { return {1200,prop(row).y,120,prop(row).h}; }
constexpr Button matchShell{1134,408,252,42},standardSize{1134,459,252,42};
constexpr Button outletHouse{1134,582,252,45},outletPlan{1048,90,343,64};
constexpr Button outletFloor(int i) { return {222.f+145*i,205,136,42}; }
constexpr Button outletReset{222,505,281,42},outletCancel{222,564,120,49},outletApply{350,564,153,49};
constexpr Button turn{1134,529,123,40},remove{1263,529,123,40},transfer{1134,578,252,40};
constexpr Button camera(int i)
{
    const float x[]={546,677,809,989,1121};
    return {x[i],673,i==2?172.f:124.f,40};
}
}
