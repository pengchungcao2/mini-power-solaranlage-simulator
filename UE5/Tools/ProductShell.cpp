// Standalone geometry backend for ProductShell.cjs, outside the Unreal module.
// Replays the portrait build and its case joints in centimetres. The selected
// body, lid and radiator calls are marked by the generator in a private copy.
#include "SolarTestBench.h"
#include "SolarJackets.h"
#include "SolarTrialAC.h"
#include "SolarConnector.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>

using int32=int;
using uint32=unsigned;
constexpr double UE_PI=solar::rad*180.;
struct FCStringAnsi { static int Strcmp(const char* a,const char* b) {return std::strcmp(a,b);} };
struct FMath {
    static double Sqrt(double v){return std::sqrt(v);}
    static double Atan(double v){return std::atan(v);}
};
struct FVector2D {double X,Y;};
struct FVector {
    double X=0.,Y=0.,Z=0.;
    FVector()=default;
    explicit FVector(double a):X(a),Y(a),Z(a){}
    FVector(double a,double b,double c):X(a),Y(b),Z(c){}
    static const FVector ZeroVector,ForwardVector,RightVector,UpVector;
    FVector operator+(FVector v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator-(FVector v) const {return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator-() const {return {-X,-Y,-Z};}
    FVector operator*(double s) const {return {X*s,Y*s,Z*s};}
    FVector operator/(double s) const {return *this*(1./s);}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    FVector cross(FVector b) const {return {Y*b.Z-Z*b.Y,Z*b.X-X*b.Z,X*b.Y-Y*b.X};}
    double Size() const {return std::sqrt(DotProduct(*this,*this));}
    FVector GetSafeNormal() const {const double n=Size();return n>1.e-8?*this/n:ZeroVector;}
};
const FVector FVector::ZeroVector{},FVector::ForwardVector{1.,0.,0.},FVector::RightVector{0.,1.,0.},FVector::UpVector{0.,0.,1.};

// Store rotations as three basis vectors. Beam roll matters for the AABB of
// an oblique cylindrical instance, so use the same shortest rotation from +Z.
struct FQuat {
    FVector x=FVector::ForwardVector,y=FVector::RightVector,z=FVector::UpVector;
    static const FQuat Identity;
    FQuat()=default;
    FQuat(FVector a,FVector b,FVector c):x(a),y(b),z(c){}
    FQuat(FVector axis,double angle) {
        const double c=std::cos(angle),s=std::sin(angle);
        auto turn=[&](FVector v){return v*c+axis.cross(v)*s+axis*((1.-c)*FVector::DotProduct(axis,v));};
        x=turn(x);y=turn(y);z=turn(z);
    }
    FVector RotateVector(FVector v) const {return x*v.X+y*v.Y+z*v.Z;}
    FQuat operator*(const FQuat& b) const {return {RotateVector(b.x),RotateVector(b.y),RotateVector(b.z)};}
    FVector GetAxisX() const {return x;}
    FVector GetAxisZ() const {return z;}
    static FQuat FindBetweenNormals(FVector a,FVector b){
        const auto axis=a.cross(b);
        const double dot=FVector::DotProduct(a,b);
        if(dot<-1.+1.e-6)return FQuat(FVector::RightVector,UE_PI);
        return FQuat(axis.GetSafeNormal(),std::atan2(axis.Size(),dot));
    }
};
const FQuat FQuat::Identity{};
struct FRotationMatrix {
    FQuat q;
    static FRotationMatrix MakeFromZX(FVector z,FVector x) {
        z=z.GetSafeNormal();
        const auto y=z.cross(x).GetSafeNormal();
        return {{y.cross(z),y,z}};
    }
    static FRotationMatrix MakeFromXZ(FVector x,FVector z) {
        x=x.GetSafeNormal();
        const auto y=z.cross(x).GetSafeNormal();
        return {{x,y,x.cross(y)}};
    }
    FQuat ToQuat() const {return q;}
};
struct Piece {FVector center,size; FQuat rotation; const char *role;};
struct ASolarSet {std::vector<Piece> pieces;};
struct Extents {
    FVector lo{1.e30,1.e30,1.e30},hi=-lo;
    const char* edges[6]{};
    int count=0;
    void add(const Piece& part){
        ++count;
        const auto s=part.size*.5;
        for(int i=0;i<8;i++){
            const auto v=part.center+part.rotation.RotateVector({i&1?s.X:-s.X,i&2?s.Y:-s.Y,i&4?s.Z:-s.Z});
            if(v.Y<lo.Y)edges[0]=part.role;
            if(v.Y>hi.Y)edges[1]=part.role;
            if(v.X<lo.X)edges[2]=part.role;
            if(v.X>hi.X)edges[3]=part.role;
            if(v.Z<lo.Z)edges[4]=part.role;
            if(v.Z>hi.Z)edges[5]=part.role;
            lo={std::min(lo.X,v.X),std::min(lo.Y,v.Y),std::min(lo.Z,v.Z)};
            hi={std::max(hi.X,v.X),std::max(hi.Y,v.Y),std::max(hi.Z,v.Z)};
        }
    }
    FVector mm() const {return (hi-lo)*10.;}
};
struct FSolarPainterBase {
    ASolarSet& set;
    const char* role=nullptr;
    struct Scope {
        const char*& active;
        const char* prior;
        Scope(const char*& target,const char* name):active(target),prior(target){active=name;}
        ~Scope(){active=prior;}
    };
    void Part(FVector p,FVector s,int32,FQuat q=FQuat::Identity,int=0) {
        set.pieces.push_back({p,s,q,role});
    }
    // Never called for loose products. Fail if a future portrait adds a
    // connected string, external rack, or routed optimizer to this backend.
    template<class... T> void UpgradeLead(T...){std::abort();}
    template<class... T> void UpgradeDrop(T...){std::abort();}
    template<class... T> void SolarMaxSupport(T...){std::abort();}
    template<class... T> void TrialACLead(T...){std::abort();}
};
#include "ProductCalls.inc"
struct Entry {int source,id,variant;const char *key,*name;};
constexpr Entry products[]={
#include "SolarProductList.inl"
};
int main(){
    for(const auto& item:products){
        ASolarSet stage;
        Extents all,body;
        if(!replay(stage,item.source,item.id,item.variant,all,body)||!body.count){
            std::fprintf(stderr,"No shell for %s\n",item.key);
            return 1;
        }
        const auto a=all.mm(),b=body.mm();
        std::printf("%s,%d,%.8f,%.8f,%.8f,%d,%.8f,%.8f,%.8f",item.key,all.count,
            a.Y,a.X,a.Z,body.count,b.Y,b.X,b.Z);
        for(const auto* edge:body.edges)std::printf(",%s",edge);
        std::puts("");
    }
}
