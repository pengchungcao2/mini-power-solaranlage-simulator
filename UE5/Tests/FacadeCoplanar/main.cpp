#include "uem.h"
#include "SolarPhoto.h"
#include "SolarExterior.h"
#include "SolarRoofHook.h"
#include "SolarDrapery.h"
namespace solarpaint {
#include "colours.inl"
FQuat Tilt(double Pitch) { return FRotator(Pitch,0.,0.).Quaternion(); }
}
struct Rec { FVector c,h; FQuat q; int tint,shape; const char* tag; int line; };
struct FSolarPainter
{
    std::vector<Rec> R; const char* Tag="setting"; bool TileMode=false;
    struct Scope { FSolarPainter& P; const char* Old; Scope(FSolarPainter& p,const char* t):P(p),Old(p.Tag){P.Tag=t;} ~Scope(){P.Tag=Old;} };
    void Part(FVector Position,FVector Size,int32 Rgb,FQuat Rot=FQuat::Identity,int Shape=0)
    { R.push_back({Position,Size*.5,Rot,Rgb,Shape,Tag,0}); }
    void Box(double X,double Y,double Z,double A,double B,double C,int32 Rgb) { Part(FVector(X,Y,Z),FVector(A,B,C),Rgb); }
    void Beam(FVector A,FVector B,double D,int32 Rgb,bool Round=false)
    {
        const auto Delta=B-A; const double Len=Delta.Size(); if(Len<.01) return;
        Part((A+B)*.5,FVector(D,D,Len),Rgb,FQuat::FindBetweenNormals(FVector::UpVector,Delta/Len),Round?1:0);
    }
    void Ellipsoid(FVector Center,FVector Diam,int32 Rgb) { Part(Center,Diam,Rgb,FQuat::Identity,2); }
    void Model(int,FVector,FQuat,FVector=FVector(1.),int=0xffffff) {}
    void Drapery(FVector,FQuat,double,double,double) {}
    bool FitWindowGlass(FVector At,FVector Size,FQuat Q) { Part(At,Size,0x00ff00,Q,3); return true; }
#include "body.inl"
    void Setting(const solar::Build& B)
    {
        using namespace solarpaint;
        const auto Home=B.house();
        FExterior Exterior(B.design);
        const int Facade=Exterior.Paint(0xe6dfd0);
        const double ShellWidth=2.*Home.halfWidth;
        FWallJoinery Openings;
        Openings.Height=Home.edgeZ-(B.roof() && !B.tile()?20.:12.);
        Joinery=&Openings;
        SideRooms(Home,0.,B.upperFloor()?2:1,false,B.homeStyle==2?1:0,true,&Exterior);
        RoofWindows(B,Home,ShellWidth,Exterior);
        for(double Y:{-349.,-77.,246.}) Window(Home.back,Y,162.,Y>0.?188.:147.,163.,true,false,false,false,true,&Exterior);
        Door(Home.front,468.,145.,240.,false,Timber,14,true,&Exterior);
        Box(7.,0.,-.9,16.,1314.,2.,0x92979a);
        Box(-366.,0.,-.64,735.,1315.,.97,0x6a6b69);
        Gable(Home,0.,Facade,Brick,true,B.homeStyle==2?1:0,&Exterior);
        WallReturns(Home,Facade);
        FinishJoinery(B,Home);
        Joinery=nullptr;
    }
};
// ---- coplanar search ----
struct Face { FVector n,u,v,c; double hu,hv,d; int box; };
static double dot(const FVector&a,const FVector&b){return FVector::DotProduct(a,b);}
static bool inside(const Rec& r,const FVector& p,double eps)
{
    const FVector d=p-r.c; const FVector ax[3]={r.q.GetAxisX(),r.q.GetAxisY(),r.q.GetAxisZ()}; const double h[3]={r.h.X,r.h.Y,r.h.Z};
    if(r.shape==1){ const double z=dot(d,ax[2]); const double x=dot(d,ax[0]),y=dot(d,ax[1]); return std::abs(z)<h[2]-eps && x*x+y*y<(h[0]-eps)*(h[0]-eps); }
    if(r.shape!=0) return false;
    for(int i=0;i<3;++i) if(std::abs(dot(d,ax[i]))>h[i]-eps) return false;
    return true;
}
int main(int argc,char** argv)
{
    solar::Build B; B.assignJob(int(solar::Site::Tile));
    if(argc>1) B.homeStyle=atoi(argv[1]);
    FSolarPainter P;
    if(argc>2)
    {
        // Neighbour style: no recess, both detail levels, plus the simple roof.
        const auto Home=B.house(); const bool Close=atoi(argv[2])>0;
        P.SideRooms(Home,0.,2,true,0,Close);
        for(double Y:{-277.,12.,279.}) for(double Z:{154.,438.}) P.Window(Home.front,Y,Z,147.,164.,false,true,false,true,Close);
        P.Window(Home.back,-77.,162.,147.,230.,true,false,false,false,Close);
        P.Door(Home.front,468.,145.,240.,false,solarpaint::Shutter,16,Close);
        P.Gable(Home,0.,0xd8c6b0,solarpaint::Brick,Close,0);
        P.Box((Home.front+Home.back)*.5,0.,(Home.edgeZ-12.)*.5,Home.back-Home.front,2.*Home.halfWidth,Home.edgeZ-12.,0xd8c6b0);
    }
    else P.Setting(B);
    const auto H=B.house();
    std::printf("house front %.1f back %.1f half %.1f left %.1f right %.1f edgeZ %.1f slope %.1f upper %d parts %zu\n",H.front,H.back,H.halfWidth,H.left,H.right,H.edgeZ,H.slope,int(B.upperFloor()),P.R.size());
    std::vector<Face> F;
    for(size_t i=0;i<P.R.size();++i)
    {
        const auto& r=P.R[i]; if(r.shape!=0) continue;
        const FVector ax[3]={r.q.GetAxisX(),r.q.GetAxisY(),r.q.GetAxisZ()}; const double h[3]={r.h.X,r.h.Y,r.h.Z};
        for(int a=0;a<3;++a) for(double s:{-1.,1.})
        {
            const int b=(a+1)%3,c=(a+2)%3;
            Face f; f.n=ax[a]*s; f.u=ax[b]; f.v=ax[c]; f.hu=h[b]; f.hv=h[c]; f.c=r.c+ax[a]*(s*h[a]); f.d=dot(f.n,f.c); f.box=int(i);
            if(f.hu*f.hv*4.<.3) continue;
            F.push_back(f);
        }
    }
    struct Hit { double area,gap; int a,b; FVector at,n; bool open; };
    std::vector<Hit> hits;
    for(size_t i=0;i<F.size();++i) for(size_t j=i+1;j<F.size();++j)
    {
        const auto&a=F[i],&b=F[j]; if(a.box==b.box) continue;
        const auto&ra=P.R[a.box],&rb=P.R[b.box];
        if(ra.tint==rb.tint) continue;
        if(dot(a.n,b.n)<.99995) continue;
        const double gap=dot(a.n,b.c)-a.d; if(std::abs(gap)>.12) continue;
        if((a.c-b.c).Size()>a.hu+a.hv+b.hu+b.hv) continue;
        // overlap by sampling a grid over face a
        int in=0,total=0,open=0; FVector at;
        const int N=40;
        for(int x=0;x<N;++x) for(int y=0;y<N;++y)
        {
            const FVector p=a.c+a.u*(a.hu*((x+.5)/N*2-1))+a.v*(a.hv*((y+.5)/N*2-1)); ++total;
            const FVector d=p-b.c; if(std::abs(dot(d,b.u))>b.hu || std::abs(dot(d,b.v))>b.hv) continue;
            ++in; at=p;
            const FVector q=p+a.n*.25; bool buried=false;
            for(const auto& r:P.R) if(inside(r,q,0.)) { buried=true; break; }
            if(!buried) ++open;
        }
        if(!in) continue;
        const double cell=a.hu*a.hv*4./total;
        hits.push_back({in*cell,gap,a.box,b.box,at,a.n,open>0});
        hits.back().area=open*cell;
    }
    std::sort(hits.begin(),hits.end(),[](const Hit&x,const Hit&y){return x.area>y.area;});
    int shown=0;
    for(const auto& h:hits)
    {
        if(h.area<.3) continue;
        const auto&a=P.R[h.a],&b=P.R[h.b];
        if(std::string(a.tag)=="tile" && std::string(b.tag)=="tile") continue;
        std::printf("open %.1f cm2 gap %+.3f  n(%.2f %.2f %.2f) at(%.1f %.1f %.1f)  %s#%d %06x size(%.2f %.2f %.2f) c(%.1f %.1f %.1f) | %s#%d %06x size(%.2f %.2f %.2f) c(%.1f %.1f %.1f)\n",h.area,h.gap,h.n.X,h.n.Y,h.n.Z,h.at.X,h.at.Y,h.at.Z,
            a.tag,h.a,a.tint,a.h.X*2,a.h.Y*2,a.h.Z*2,a.c.X,a.c.Y,a.c.Z,b.tag,h.b,b.tint,b.h.X*2,b.h.Y*2,b.h.Z*2,b.c.X,b.c.Y,b.c.Z);
        if(++shown>=100000) break;
    }
    std::printf("candidates %zu shown %d\n",hits.size(),shown);
}
