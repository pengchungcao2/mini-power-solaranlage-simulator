// Standalone C++20. Count the transforms submitted to UE, not GPU frame time.
#include "../Source/Solarwerk/SolarRenderWork.h"
#include "../Source/Solarwerk/SolarParkGeometry.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <random>
#include <vector>

namespace solarpaint
{
enum {Iron=0x59666c,Dark=0x29343a,Rubber=0x18272a,Alloy=0xafbdc4,White=0xe7e5df,Gold=0xffac20,
      Mint=0x38ecbd,Brick=0x9f4f34,Slate=0x454954,Zinc=0x808689,Graphite=0x12171c,Lea=0x677a49,Wheat=0xa1894e};
struct FVector
{
    double X,Y,Z;
    static const FVector ForwardVector,UpVector;
    FVector operator+(FVector v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator-(FVector v) const {return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator*(double k) const {return {X*k,Y*k,Z*k};}
    bool operator==(const FVector&) const=default;
};
inline const FVector FVector::ForwardVector{1.,0.,0.},FVector::UpVector{0.,0.,1.};
struct FQuat
{
    double pitch;
    static const FQuat Identity;
    FVector RotateVector(FVector v) const
    {
        const double c=std::cos(pitch),s=std::sin(pitch);
        return {v.X*c-v.Z*s,v.Y,v.X*s+v.Z*c};
    }
};
inline const FQuat FQuat::Identity{0.};
inline FQuat Tilt(double pitch){return {pitch*solar::rad};}
struct Pose
{
    FVector a,b;
    double angle,diameter;
    bool operator==(const Pose&) const=default;
};
using Groups=std::map<int,std::vector<Pose>>;
struct Capture
{
    Groups batches;
    void Part(FVector p,FVector s,int tint,FQuat rot){batches[tint].push_back({p,s,rot.pitch,0.});}
    void Box(double x,double y,double z,double a,double b,double c,int tint){Part({x,y,z},{a,b,c},tint,FQuat::Identity);}
    void Beam(FVector a,FVector b,double d,int tint,bool round=false){batches[tint|(int(round)<<24)].push_back({a,b,0.,d});}
    void Model(int,FVector,FQuat){}
    void Tree(double,double,double,bool,int){}
    #include "../Source/Solarwerk/SolarParkArt.inl"
};
}

struct Counts {int before=0,after=0,items=0;};
template<typename T>
static void check(std::vector<T> old,const std::vector<T>& next,Counts& count)
{
    const int a=int(old.size()),b=int(next.size());
    count.items+=b;
    if(old!=next) count.before+=b;
    if(solar::render::incremental(a,b))
    {
        const auto span=solar::render::changes(a,b,[&](int i){return old.at(i)==next.at(i);});
        assert(span.first>=0 && span.size()>=0 && span.end<=std::min(a,b));
        for(int i=span.first;i<span.end;++i) old[i]=next[i];
        if(b>a) old.insert(old.end(),next.begin()+a,next.end());
        else old.resize(b);
        count.after+=span.size()+std::max(0,b-a);
    }
    else {old=next;count.after+=b;}
    assert(old==next && count.after<=count.before);
}

static void park()
{
    // Same purchases as FSolarParkTour. Compile the production array builder
    // against a recorder of primitive parameters instead of the UE renderer.
    solar::Game g;
    g.cfg=solar::Build{solar::Site::Park};
    solarpaint::Groups old;
    Counts total;
    struct Stage {int groups,cabinets,containers;};
    constexpr Stage stages[]={{1,1,0},{11,1,0},{11,2,0},{11,2,1},{12,2,1},{13,2,1}};
    for(auto stage:stages)
    {
        g.farm.groups=stage.groups;
        g.farm.cabinets=stage.cabinets;
        g.farm.containers=stage.containers;
        solarpaint::Capture record;
        record.ParkArrays(g);
        Counts edits;
        for(const auto& [key,poses]:record.batches)
        {
            const auto prior=old.find(key);
            check(prior==old.end()?std::vector<solarpaint::Pose>{}:prior->second,poses,edits);
        }
        if(!old.empty())
        {
            std::printf("park %d/%d/%d items=%d writes=%d -> %d\n",stage.groups,stage.cabinets,stage.containers,
                        edits.items,edits.before,edits.after);
            total.before+=edits.before;
            total.after+=edits.after;
        }
        old=std::move(record.batches);
    }
    assert(total.after<total.before);
    std::printf("5 park expansions: %d -> %d transform writes\n",total.before,total.after);
}

static void edits()
{
    std::mt19937 rng{20261227};
    Counts total;
    for(int k=0;k<20000;++k)
    {
        const int n=int(rng()%200);
        std::vector<int> old(n);
        for(auto& x:old) x=int(rng()%1000);
        auto next=old;
        next.resize(std::max(0,n+(k%4==0?0:int(rng()%23)-11)));
        for(int i=0;i<k%6 && !next.empty();++i) next[rng()%next.size()]+=1;
        check(old,next,total);
    }
    std::printf("20000 random edits: %d target instances checked\n",total.items);
}

struct Stream
{
    unsigned seed;
    float FRand()
    {
        seed=seed*196314165U+907633515U;
        return float(seed>>9)/8388608.f;
    }
};
static void weather()
{
    const solar::render::Precipitation<Stream> pattern;
    int samples=0;
    Stream original{34761};
    for(int i=0;i<pattern.rain;++i)
    {
        const auto& d=pattern.drops[i];
        for(float v:{d.speed,d.drift,d.offset,d.x,d.y,d.radius})
        {
            assert(v==original.FRand());++samples;
        }
        if(i==pattern.snow-1) assert(samples==11820);
        if(i==pattern.rain-1)
        {
            assert(samples==16080);
            auto glints=pattern.glints;
            for(int j=0;j<36*35*3;++j) assert(glints.FRand()==original.FRand());
        }
    }
    int lights=0;
    for(int i=0;i<=24;++i) for(int j=0;j<=24;++j) for(int k=0;k<=24;++k)
    {
        const float rain=i/24.f,snow=j/24.f,cover=k/24.f;
        const float cloud=std::min(1.f,.72f*cover+std::max(rain,snow));
        solar::render::Sky sky(rain,snow,cover);
        assert(sky.cloud==cloud);
        for(float base:{0.f,.00048f,.64f,1.22f,8650.f,11600.f,20600.f,45100.f})
        {
            float key=base,fill=base;
            if(cloud>0.f){key*=1.f-.74f*cloud;if(cover>0.f) fill*=1.f+.17f*cover;}
            assert(sky.sunlight(base)==key && sky.fill(base)==fill);
            ++lights;
        }
    }
    std::printf("%d particle samples, 3780 glint draws, %d lighting cases matched\n",samples,lights);
}

int main()
{
    edits();park();weather();
}
