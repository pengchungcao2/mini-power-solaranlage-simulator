// Real maths for the engine types the facade code uses, so it can run outside the engine.
#pragma once
#include <cmath>
#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>
#include <cstdio>
using int32=int; using uint32=unsigned; using uint8=unsigned char;
constexpr double UE_PI=3.14159265358979323846;
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector()=default; FVector(double a,double b,double c):X(a),Y(b),Z(c){} explicit FVector(double a):X(a),Y(a),Z(a){}
    FVector operator+(const FVector& v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator-(const FVector& v) const {return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator*(double k) const {return {X*k,Y*k,Z*k};}
    FVector operator*(const FVector& v) const {return {X*v.X,Y*v.Y,Z*v.Z};}
    FVector operator/(double k) const {return {X/k,Y/k,Z/k};}
    FVector operator-() const {return {-X,-Y,-Z};}
    double Size() const {return std::sqrt(X*X+Y*Y+Z*Z);}
    FVector GetSafeNormal() const {double s=Size(); return s>1e-9?*this/s:FVector();}
    static const FVector UpVector,ForwardVector,RightVector,ZeroVector;
    static FVector CrossProduct(const FVector&a,const FVector&b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
    static double DotProduct(const FVector&a,const FVector&b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
};
inline const FVector FVector::UpVector{0,0,1},FVector::ForwardVector{1,0,0},FVector::RightVector{0,1,0},FVector::ZeroVector{};
inline FVector operator*(double k,const FVector& v){return v*k;}
struct FQuat
{
    double X=0,Y=0,Z=0,W=1;
    static const FQuat Identity;
    FQuat()=default; FQuat(double x,double y,double z,double w):X(x),Y(y),Z(z),W(w){}
    FQuat(const FVector& Axis,double Angle){ const double s=std::sin(Angle*.5); X=Axis.X*s; Y=Axis.Y*s; Z=Axis.Z*s; W=std::cos(Angle*.5); }
    FQuat operator*(const FQuat& q) const
    {   // Hamilton product: the right-hand rotation is applied first.
        return { W*q.X+X*q.W+Y*q.Z-Z*q.Y, W*q.Y-X*q.Z+Y*q.W+Z*q.X, W*q.Z+X*q.Y-Y*q.X+Z*q.W, W*q.W-X*q.X-Y*q.Y-Z*q.Z };
    }
    FVector RotateVector(const FVector& v) const
    {
        const FVector q(X,Y,Z); const FVector t=FVector::CrossProduct(q,v)*2.;
        return v+t*W+FVector::CrossProduct(q,t);
    }
    FVector GetAxisX() const {return RotateVector({1,0,0});} FVector GetAxisY() const {return RotateVector({0,1,0});} FVector GetAxisZ() const {return RotateVector({0,0,1});}
    static FQuat FindBetweenNormals(const FVector& a,const FVector& b)
    {
        const double w=1.+FVector::DotProduct(a,b);
        FQuat r;
        if(w<1e-9) r=std::abs(a.X)>std::abs(a.Z)?FQuat(-a.Y,a.X,0,0):FQuat(0,-a.Z,a.Y,0);
        else { const FVector c=FVector::CrossProduct(a,b); r=FQuat(c.X,c.Y,c.Z,w); }
        const double n=std::sqrt(r.X*r.X+r.Y*r.Y+r.Z*r.Z+r.W*r.W); return {r.X/n,r.Y/n,r.Z/n,r.W/n};
    }
};
inline const FQuat FQuat::Identity{};
struct FRotator
{
    double Pitch=0,Yaw=0,Roll=0;
    FRotator()=default; FRotator(double p,double y,double r):Pitch(p),Yaw(y),Roll(r){}
    FQuat Quaternion() const
    {
        const double k=UE_PI/360.;
        const double SP=std::sin(Pitch*k),SY=std::sin(Yaw*k),SR=std::sin(Roll*k),CP=std::cos(Pitch*k),CY=std::cos(Yaw*k),CR=std::cos(Roll*k);
        return { CR*SP*SY-SR*CP*CY, -CR*SP*CY-SR*CP*SY, CR*CP*SY-SR*SP*CY, CR*CP*CY+SR*SP*SY };
    }
};
struct FRandomStream
{
    unsigned s; explicit FRandomStream(int seed):s(unsigned(seed)){}
    float Frac(){ s=s*196314165u+907633515u; return float(s>>8)/16777216.f; }
    float FRand(){return Frac();} float FRandRange(float a,float b){return a+(b-a)*Frac();}
    int RandRange(int a,int b){ return a+std::min(b-a,int(Frac()*(b-a+1))); }
};
namespace FMath
{
    template<class T> T Max(T a,T b){return a>b?a:b;} template<class T> T Min(T a,T b){return a<b?a:b;}
    template<class T> T Clamp(T v,T a,T b){return v<a?a:v>b?b:v;}
    template<class T,class U> T Lerp(T a,T b,U t){return a+(b-a)*t;}
    inline int RoundToInt(double x){return int(std::lround(x));}
}
