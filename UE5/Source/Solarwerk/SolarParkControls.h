#pragma once

// Logical 1440 × 810 coordinates shared by drawing, controls and replay.
namespace solarparkui
{
struct Area
{
    float x,y,w,h;
    constexpr float center() const { return x+w*.5f; }
    constexpr float mid() const { return y+h*.5f; }
    constexpr bool hit(float u,float v) const { return u>=x && u<x+w && v>=y && v<y+h; }
};
constexpr Area leave{1248,43,143,54};
constexpr Area batch{46,192,361,44};
constexpr int sizes[]={1,10,100,1000};
constexpr Area quantity(int i) { return {46.f+92*i,batch.y,85,batch.h}; }
constexpr Area view(int i) { return {445.f+159*i,134,152,45}; }
constexpr Area reset{1272,134,139,45};
constexpr Area action(int n)
{
    switch(n)
    {
        case 1:return {980,654,411,53};
        case 2:return {46,249,361,86};
        case 3:return {46,535,361,76};
        case 4:return {46,344,361,86};
        case 5:return {46,439,361,86};
        case 6:return {980,718,411,51};
        default:return {};
    }
}
constexpr Area nextYear=action(1);
constexpr Area sample=action(6);
constexpr int nextSize(int value)
{
    return value==1?10:value==10?100:value==100?1000:1;
}
constexpr int orderAt(float x,float y)
{
    for(int n=1;n<=6;++n) if(action(n).hit(x,y)) return n;
    return 0;
}
}
