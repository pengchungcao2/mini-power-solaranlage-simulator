// Runs the house code of the scene painter outside the engine and reports,
// for the player's house in every style and at both ends of each adjustable
// dimension, and for the neighbours' houses:
//   coplanar  faces of different colours in one plane that overlap in the open
//   pierce    a part that passes through the thin side of another and shows on both sides
//   embed     how deep the surface of one part reaches into another (for review)
//   proud     wall parts that rise above the outer roof surface
// Output is one line per finding with the source line of both parts.
#include "uem.h"
#include <unordered_map>
#include <cstring>
#include <cstdlib>
struct FRotationMatrix
{
    FVector x,y,z;
    static FRotationMatrix MakeFromXY(FVector X,FVector Y)
    {
        X=X.GetSafeNormal();
        FVector Z=FVector::CrossProduct(X,Y.GetSafeNormal()).GetSafeNormal();
        return {X,FVector::CrossProduct(Z,X),Z};
    }
    static FRotationMatrix MakeFromZX(FVector Z,FVector X)
    {
        Z=Z.GetSafeNormal();
        FVector Y=FVector::CrossProduct(Z,X.GetSafeNormal()).GetSafeNormal();
        return {FVector::CrossProduct(Y,Z),Y,Z};
    }
    static FRotationMatrix MakeFromYX(FVector Y,FVector X)
    {
        Y=Y.GetSafeNormal();
        FVector Z=FVector::CrossProduct(X.GetSafeNormal(),Y).GetSafeNormal();
        return {FVector::CrossProduct(Y,Z),Y,Z};
    }
    FQuat ToQuat() const
    {
        const double m00=x.X,m10=x.Y,m20=x.Z,m01=y.X,m11=y.Y,m21=y.Z,m02=z.X,m12=z.Y,m22=z.Z;
        const double tr=m00+m11+m22;
        FQuat q;
        if(tr>0.) { const double s=std::sqrt(tr+1.)*2.; q={(m21-m12)/s,(m02-m20)/s,(m10-m01)/s,.25*s}; }
        else if(m00>m11 && m00>m22) { const double s=std::sqrt(1.+m00-m11-m22)*2.; q={.25*s,(m01+m10)/s,(m02+m20)/s,(m21-m12)/s}; }
        else if(m11>m22) { const double s=std::sqrt(1.+m11-m00-m22)*2.; q={(m01+m10)/s,.25*s,(m12+m21)/s,(m02-m20)/s}; }
        else { const double s=std::sqrt(1.+m22-m00-m11)*2.; q={(m02+m20)/s,(m12+m21)/s,.25*s,(m10-m01)/s}; }
        return q;
    }
};
#include "SolarPhoto.h"
#include "SolarExterior.h"
#include "SolarRoofHook.h"
#include "SolarDrapery.h"
#include "files.inl"
namespace solarpaint {
#include "colours.inl"
FQuat Tilt(double Pitch) { return FRotator(Pitch,0.,0.).Quaternion(); }
}
struct Rec { FVector c,h; FQuat q; int tint,shape; const char* tag; int file,line,owner; FVector ax[3]; FVector lo,hi; };
struct FSolarPainter
{
    std::vector<Rec> R; const char* Tag="scene"; int File=0,Line=0,Owner=0;
    struct Scope { FSolarPainter& P; const char* Old; Scope(FSolarPainter& p,const char* t):P(p),Old(p.Tag){P.Tag=t;} ~Scope(){P.Tag=Old;} };
    FSolarPainter& From(int F,int L) { File=F; Line=L; return *this; }
    FVector P(solar::V A) { return FVector(A.x,A.y,A.z); }
    void Part(FVector Position,FVector Size,int32 Rgb,FQuat Rot=FQuat::Identity,int Shape=0)
    { R.push_back({Position,Size*.5,Rot,Rgb,Shape,Tag,File,Line,Owner}); }
    void Box(double X,double Y,double Z,double A,double B,double C,int32 Rgb) { Part(FVector(X,Y,Z),FVector(A,B,C),Rgb); }
    void Beam(FVector A,FVector B,double D,int32 Rgb,bool Round=false)
    {
        const auto Delta=B-A; const double Len=Delta.Size(); if(Len<.01) return;
        Part((A+B)*.5,FVector(D,D,Len),Rgb,FQuat::FindBetweenNormals(FVector::UpVector,Delta/Len),Round?1:0);
    }
    void Ellipsoid(FVector Center,FVector Diam,int32 Rgb) { Part(Center,Diam,Rgb,FQuat::Identity,2); }
    void Model(int,FVector,FQuat,FVector=FVector(1.),int=0xffffff) {}
    bool HasModel(int) { return false; }
    void Drapery(FVector,FQuat,double,double,double) {}
    bool FitWindowGlass(FVector At,FVector Size,FQuat Q) { Part(At,Size,0x00ff00,Q,3); return true; }
    void Hex(FVector,FVector,int,double=1.,double=0.) {}
    void ParkGround() {}
    void Landscape(const solar::Build&) {}
#include "body.inl"
    // One plot of Neighbourhood(): the house and the fittings that go with its style.
    void Neighbour(double X,double Y,int Floors,int Wall,int Roof,int Style)
    {
        House(X,Y,Floors,Wall,Roof);
        Owner=2;
        if(Style==2 && X<0.) LaneDormer(X,Y+228.,1.,Floors,Wall);
        if(Style==0 && X>0.) LaneDormer(X,Y-44.,-1.,Floors,Wall);
        RoofFittings(X,Y,X<0.?1.:-1.,Floors,Wall,Style);
        Owner=0;
    }
};
// ---------------------------------------------------------------- geometry
static double dot(const FVector&a,const FVector&b){return FVector::DotProduct(a,b);}
static void finish(Rec& r)
{
    r.ax[0]=r.q.GetAxisX(); r.ax[1]=r.q.GetAxisY(); r.ax[2]=r.q.GetAxisZ();
    FVector e(0,0,0);
    for(int i=0;i<3;++i) { const double h=i==0?r.h.X:i==1?r.h.Y:r.h.Z; e.X+=std::abs(r.ax[i].X)*h; e.Y+=std::abs(r.ax[i].Y)*h; e.Z+=std::abs(r.ax[i].Z)*h; }
    r.lo=r.c-e; r.hi=r.c+e;
}
static double half(const Rec& r,int i){return i==0?r.h.X:i==1?r.h.Y:r.h.Z;}
// Depth of a point inside a part: distance to its nearest face, negative outside.
static double depth(const Rec& r,const FVector& p)
{
    const FVector d=p-r.c;
    if(r.shape==1)
    {
        const double z=dot(d,r.ax[2]),x=dot(d,r.ax[0]),y=dot(d,r.ax[1]);
        return std::min(r.h.Z-std::abs(z),r.h.X-std::sqrt(x*x+y*y));
    }
    if(r.shape!=0) return -1e9;
    double m=1e9;
    for(int i=0;i<3;++i) m=std::min(m,half(r,i)-std::abs(dot(d,r.ax[i])));
    return m;
}
// Points over the surface of a part, about one every 1.5 cm, at most 17 a side.
template<class F> static void surface(const Rec& r,F&& f)
{
    if(r.shape==1)
    {
        const int N=std::clamp(int(r.h.Z*2./1.5),2,24),M=16;
        for(int i=0;i<=N;++i) for(int k=0;k<M;++k)
        {
            const double a=k*2.*UE_PI/M,z=r.h.Z*(2.*i/N-1.);
            f(r.c+r.ax[0]*(r.h.X*std::cos(a))+r.ax[1]*(r.h.X*std::sin(a))+r.ax[2]*z);
        }
        for(double s:{-1.,1.}) for(int k=0;k<M;++k) for(double t:{.5,.0})
        {
            const double a=k*2.*UE_PI/M;
            f(r.c+r.ax[0]*(r.h.X*t*std::cos(a))+r.ax[1]*(r.h.X*t*std::sin(a))+r.ax[2]*(s*r.h.Z));
        }
        return;
    }
    if(r.shape!=0) return;
    for(int a=0;a<3;++a) for(double s:{-1.,1.})
    {
        const int b=(a+1)%3,c=(a+2)%3;
        const int Nb=std::clamp(int(half(r,b)*2./1.5),1,16),Nc=std::clamp(int(half(r,c)*2./1.5),1,16);
        for(int i=0;i<=Nb;++i) for(int j=0;j<=Nc;++j)
            f(r.c+r.ax[a]*(s*half(r,a))+r.ax[b]*(half(r,b)*(2.*i/Nb-1.))+r.ax[c]*(half(r,c)*(2.*j/Nc-1.)));
    }
}
struct Grid
{
    static constexpr double Cell=60.;
    std::unordered_map<long long,std::vector<int>> cells;
    static long long key(int x,int y,int z){return ((long long)(x+4096)<<40)|((long long)(y+4096)<<20)|(long long)(z+4096);}
    void build(const std::vector<Rec>& R)
    {
        for(size_t i=0;i<R.size();++i)
        {
            const auto& r=R[i]; if(r.shape>1) continue;
            for(int x=int(std::floor(r.lo.X/Cell));x<=int(std::floor(r.hi.X/Cell));++x)
            for(int y=int(std::floor(r.lo.Y/Cell));y<=int(std::floor(r.hi.Y/Cell));++y)
            for(int z=int(std::floor(r.lo.Z/Cell));z<=int(std::floor(r.hi.Z/Cell));++z) cells[key(x,y,z)].push_back(int(i));
        }
    }
    const std::vector<int>* at(const FVector& p) const
    {
        auto it=cells.find(key(int(std::floor(p.X/Cell)),int(std::floor(p.Y/Cell)),int(std::floor(p.Z/Cell))));
        return it==cells.end()?nullptr:&it->second;
    }
};
static std::vector<std::pair<int,int>> CoverLines; // file,line of roof-cover parts: tiles, courses, rolls
static bool cover(const Rec& r)
{
    if(!std::strcmp(r.tag,"tile")) return true;
    for(auto& c:CoverLines) if(c.first==r.file && c.second==r.line) return true;
    return false;
}
static bool roofish(const Rec& r)
{
    for(const char* t:{"roof","house","dormer","fitting","rooftop","finish","setting","tile"}) if(!std::strcmp(r.tag,t)) return true;
    return false;
}
static void describe(const Rec& r)
{
    std::printf("%s:%d %s %06x o%d size(%.2f %.2f %.2f) c(%.1f %.1f %.1f)",SourceFiles[r.file],r.line,r.tag,r.tint,r.owner,r.h.X*2,r.h.Y*2,r.h.Z*2,r.c.X,r.c.Y,r.c.Z);
}
static void analyse(const char* scene,std::vector<Rec>& R,const solar::Home* Roof,double RoofY)
{
    for(auto& r:R) finish(r);
    if(const char* dump=std::getenv("EAVES_DUMP"))
    {
        // One line per part for the section viewer (section.py).
        FILE* f=std::fopen(dump,"w");
        for(const auto& r:R) std::fprintf(f,"%d %d %s %06x %d %.4f %.4f %.4f %.4f %.4f %.4f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",r.file,r.line,r.tag,r.tint,r.shape,
            r.c.X,r.c.Y,r.c.Z,r.h.X,r.h.Y,r.h.Z,r.ax[0].X,r.ax[0].Y,r.ax[0].Z,r.ax[1].X,r.ax[1].Y,r.ax[1].Z,r.ax[2].X,r.ax[2].Y,r.ax[2].Z);
        std::fclose(f);
    }
    Grid G; G.build(R);
    auto exposed=[&](const FVector& p,int skipA,int skipB)
    {
        if(p.Z<.3) return false; // under the paving
        const auto* list=G.at(p); if(!list) return true;
        for(int i:*list) if(i!=skipA && i!=skipB && depth(R[i],p)>.05) return false;
        return true;
    };
    // Candidate pairs from the grid.
    std::vector<std::pair<int,int>> pairs;
    {
        std::unordered_map<long long,char> seen;
        for(auto& cell:G.cells)
        {
            const auto& v=cell.second;
            for(size_t a=0;a<v.size();++a) for(size_t b=a+1;b<v.size();++b)
            {
                const int i=std::min(v[a],v[b]),j=std::max(v[a],v[b]);
                const auto&A=R[i],&B=R[j];
                if(A.file==B.file && A.line==B.line && A.owner==B.owner) continue;
                if(!roofish(A) && !roofish(B)) continue;
                if(cover(A) && cover(B) && A.owner==B.owner) continue;
                if(A.lo.X>B.hi.X+.2 || B.lo.X>A.hi.X+.2 || A.lo.Y>B.hi.Y+.2 || B.lo.Y>A.hi.Y+.2 || A.lo.Z>B.hi.Z+.2 || B.lo.Z>A.hi.Z+.2) continue;
                const long long k=((long long)i<<32)|j;
                if(seen.emplace(k,1).second) pairs.push_back({i,j});
            }
        }
    }
    for(auto& pr:pairs)
    {
        const auto&A=R[pr.first],&B=R[pr.second];
        // --- embed depth, both ways
        double deep=0.; FVector where;
        for(int w=0;w<2;++w)
        {
            const auto&S=w?B:A,&T=w?A:B;
            surface(S,[&](const FVector& p){ const double d=depth(T,p); if(d>deep){deep=d;where=p;} });
        }
        // --- pierce: S shows on both sides of T's thinnest axis, inside T's outline
        double through=0.; int piercer=-1;
        if(deep>.2) for(int w=0;w<2;++w)
        {
            const auto&S=w?B:A,&T=w?A:B; const int si=w?pr.second:pr.first,ti=w?pr.first:pr.second;
            if(T.shape!=0) continue;
            int k=0; for(int i=1;i<3;++i) if(half(T,i)<half(T,k)) k=i;
            const int u=(k+1)%3,v=(k+2)%3;
            const double mu=std::min(.5,half(T,u)*.25),mv=std::min(.5,half(T,v)*.25);
            double plus=0.,minus=0.;
            surface(S,[&](const FVector& p)
            {
                const FVector d=p-T.c;
                if(std::abs(dot(d,T.ax[u]))>half(T,u)-mu || std::abs(dot(d,T.ax[v]))>half(T,v)-mv) return;
                const double w2=dot(d,T.ax[k]),out=std::abs(w2)-half(T,k);
                if(out<.3 || !exposed(p,si,ti)) return;
                if(w2>0.) plus=std::max(plus,out); else minus=std::max(minus,out);
            });
            const double t=std::min(plus,minus);
            if(t>through) { through=t; piercer=w; }
        }
        if(through>0. || deep>2.)
        {
            std::printf("%s %s deep %.2f through %.2f at(%.1f %.1f %.1f) | ",through>0.?"pierce":"embed",scene,deep,through,where.X,where.Y,where.Z);
            const auto&S=piercer==1?B:A,&T=piercer==1?A:B;
            describe(S); std::printf(" | "); describe(T); std::printf("\n");
        }
        // --- coplanar faces of different colours, overlapping in the open
        if(A.shape!=0 || B.shape!=0 || A.tint==B.tint) continue;
        for(int a=0;a<3;++a) for(double sa:{-1.,1.}) for(int b=0;b<3;++b) for(double sb:{-1.,1.})
        {
            const FVector na=A.ax[a]*sa,nb=B.ax[b]*sb;
            if(dot(na,nb)<.99995) continue;
            const int au=(a+1)%3,av=(a+2)%3,bu=(b+1)%3,bv=(b+2)%3;
            if(half(A,au)*half(A,av)*4.<.3 || half(B,bu)*half(B,bv)*4.<.3) continue;
            const FVector ca=A.c+na*half(A,a),cb=B.c+nb*half(B,b);
            const double gap=dot(na,cb)-dot(na,ca); if(std::abs(gap)>.195) continue;
            int open=0; FVector at; const int N=24;
            for(int x=0;x<N;++x) for(int y=0;y<N;++y)
            {
                const FVector p=ca+A.ax[au]*(half(A,au)*((x+.5)/N*2-1))+A.ax[av]*(half(A,av)*((y+.5)/N*2-1));
                const FVector d=p-cb; if(std::abs(dot(d,B.ax[bu]))>half(B,bu) || std::abs(dot(d,B.ax[bv]))>half(B,bv)) continue;
                if(exposed(p+na*.25,-1,-1)) { ++open; at=p; }
            }
            const double area=open*half(A,au)*half(A,av)*4./(N*N);
            if(area<.3) continue;
            std::printf("coplanar %s area %.1f gap %+.3f n(%.2f %.2f %.2f) at(%.1f %.1f %.1f) | ",scene,area,gap,na.X,na.Y,na.Z,at.X,at.Y,at.Z);
            describe(A); std::printf(" | "); describe(B); std::printf("\n");
        }
    }
    // --- wall parts that rise above the outer roof surface
    if(Roof && Roof->slope>0.)
    {
        const double Half=Roof->halfWidth+20.;
        for(size_t i=0;i<R.size();++i)
        {
            const auto& r=R[i];
            if(r.owner==2 || r.shape>1 || std::strcmp(r.tag,"roof")==0 || std::strcmp(r.tag,"tile")==0 || std::strcmp(r.tag,"rooftop")==0 ||
               std::strcmp(r.tag,"dormer")==0 || std::strcmp(r.tag,"fitting")==0 || std::strcmp(r.tag,"roofwin")==0 || std::strcmp(r.tag,"finish")==0) continue;
            if(r.hi.Z<Roof->edgeZ-30. || r.hi.X<Roof->left || r.lo.X>Roof->right || r.hi.Y<RoofY-Half || r.lo.Y>RoofY+Half) continue;
            double proud=0.; FVector where;
            surface(r,[&](const FVector& p)
            {
                if(p.X<Roof->left || p.X>Roof->right || std::abs(p.Y-RoofY)>Half) return;
                const double over=(p.Z-Roof->roofZ(p.X))*std::cos(Roof->slope*solar::rad);
                if(over>proud && exposed(p,int(i),-1)) { proud=over; where=p; }
            });
            if(proud>.2) { std::printf("proud %s above %.2f at(%.1f %.1f %.1f) | ",scene,proud,where.X,where.Y,where.Z); describe(r); std::printf("\n"); }
        }
    }
    std::fprintf(stderr,"%s parts %zu pairs %zu\n",scene,R.size(),pairs.size());
}
int main(int argc,char** argv)
{
    if(FILE* f=std::fopen(argc>1?argv[1]:"cover.txt","r")) { int a,b; while(std::fscanf(f,"%d %d",&a,&b)==2) CoverLines.push_back({a,b}); std::fclose(f); }
    const char* only=argc>2?argv[2]:nullptr;
    char name[160];
    // ---- the player's house
    using solar::Site;
    struct Kind { Site site; int style; const char* label; };
    const Kind kinds[]={{Site::Tile,0,"einfamilien-ziegel"},{Site::Tile,2,"doppel-ziegel"},{Site::Flat,1,"bungalow-flach"},{Site::Flat,0,"einfamilien-flach"},
        {Site::Flat,2,"doppel-flach"},{Site::Garden,2,"doppel-garten"},{Site::Garden,0,"einfamilien-garten"},{Site::Fence,0,"einfamilien-zaun"},
        {Site::Fence,2,"doppel-zaun"},{Site::Wall,0,"einfamilien-wand"},{Site::Balcony,4,"etage-balkon"}};
    for(const auto& K:kinds)
    {
        solar::Build Base; Base.assignJob(int(K.site)); Base.homeStyle=K.style;
        const int w0=Base.minWidthStep(),w1=solar::Build::maxWidthStep,d0=Base.minDepthStep(),d1=solar::Build::maxDepthStep;
        struct Var { int w,d,h,angle,large; };
        std::vector<Var> vars={{0,0,0,30,0},{w0,0,0,30,0},{w1,0,0,30,0},{0,d0,0,30,0},{0,d1,0,30,0},{0,0,-2,30,0},{0,0,8,30,0},{w0,d0,-2,30,0},{w1,d1,8,30,0},{0,0,0,30,1},{w1,d1,8,30,1}};
        if(K.site==Site::Tile) for(int a:{20,25,35,40,45}) { vars.push_back({0,0,0,a,0}); vars.push_back({w1,d1,8,a,1}); vars.push_back({w0,d0,-2,a,0}); }
        for(const auto& V:vars)
        {
            solar::Build B=Base; B.widthStep=V.w; B.depthStep=V.d; B.heightStep=V.h; B.roofAngle=V.angle;
            B.housePlanned=true; B.houseLarge=V.large!=0;
            if(!B.dimensionsOK()) continue;
            std::snprintf(name,sizeof name,"%s/w%+d/d%+d/h%+d/%ddeg/%s",K.label,V.w,V.d,V.h,V.angle,V.large?"gross":"klein");
            if(only && !std::strstr(name,only)) continue;
            FSolarPainter P; P.Setting(B);
            const auto H=B.house();
            // Parts of the second half of a pair belong to another owner.
            if(B.homeStyle==2) for(auto& r:P.R) if(r.c.Y>B.twinY()*.5+ (std::strcmp(r.tag,"setting")?0.:1e9)) r.owner=1;
            analyse(name,P.R,&H,0.);
            if(B.canAddBalcony())
            {
                // Setting paints the house first. The retrofit may not
                // pierce the troughs or the folded band under the windows.
                B.balconyUnit=0;
                const auto first=P.R.size();
                P.ApartmentBalcony(B,false);
                for(size_t i=first;i<P.R.size();++i)
                {
                    auto& rail=P.R[i];
                    finish(rail);
                    if(rail.hi.Z<=B.balconyDeck()) continue;
                    for(size_t j=0;j<first;++j)
                    {
                        const auto& w=P.R[j];
                        if(std::strcmp(w.tag,"roofwin") || w.lo.X>=rail.hi.X || w.hi.X<=rail.lo.X ||
                           w.lo.Y>=rail.hi.Y || w.hi.Y<=rail.lo.Y || w.lo.Z>=rail.hi.Z || w.hi.Z<=rail.lo.Z) continue;
                        std::fprintf(stderr,"%s balcony rail intersects window detail\n",name);
                        return 1;
                    }
                }
            }
        }
    }
    // ---- the neighbours' houses, as placed by Neighbourhood()
    using namespace solarpaint;
    struct Plot { double x,y; int floors,wall,roof,style; };
    const Plot plots[]={{-2660.,-3560.,2,0xe7e1d6,Brick,0},{-2475.,-1720.,1,Klinker,Slate,1},{-2590.,-58.,2,0xefe6d4,0x94452e,3},{-2750.,1690.,1,0xecd9cd,Slate,2},
        {-2515.,3750.,2,Klinker,Brick,1},{618.,-3820.,1,0xe7e1d6,Slate,3},{352.,-2065.,2,0xefe6d4,Slate,0},{564.,2090.,1,Klinker,0xb05d43,2},{243.,3880.,2,0xe9ded2,Brick,1}};
    for(const auto& p:plots)
    {
        std::snprintf(name,sizeof name,"nachbar/x%+.0f/y%+.0f/%dgeschoss/stil%d",p.x,p.y,p.floors,p.style);
        if(only && !std::strstr(name,only)) continue;
        FSolarPainter P; P.Neighbour(p.x,p.y,p.floors,p.wall,p.roof,p.style);
        const double Slope=p.wall==Klinker?38.:p.floors==1?41.:29.;
        const solar::Home Frame{p.x-375.,p.x+375.,485.,p.x-411.,p.x+411.,284.*p.floors,Slope};
        analyse(name,P.R,&Frame,p.y);
    }
    // ---- the houses on the rear lane
    for(int I=-2;I<=2;++I)
    {
        const double X=3070.,Y=I*1810.; const int Floors=I==1 || I==-2?1:2; const int Tone=I%2?0xecd9cd:Klinker;
        std::snprintf(name,sizeof name,"hinterweg/%+d/%dgeschoss",I,Floors);
        if(only && !std::strstr(name,only)) continue;
        FSolarPainter P; P.House(X,Y,Floors,Tone,I<0?Brick:Slate);
        if(std::abs(I)==2) { P.Owner=2; P.LaneDormer(X,Y+(I<0?118.:-147.),-1.,Floors,Tone); P.Owner=0; }
        const double Slope=Tone==Klinker?38.:Floors==1?41.:29.;
        const solar::Home Frame{X-375.,X+375.,485.,X-411.,X+411.,284.*Floors,Slope};
        analyse(name,P.R,&Frame,Y);
    }
    // ---- resizable neighbour houses: the six templates at their size limits
    for(int Variant=0;Variant<6;++Variant) for(int Scale:{50,100,250}) for(double Tall:{.6,1.,1.6})
    {
        solar::Decor D; D.item=solar::Item::House; D.variant=Variant; D.scalePct=Scale; D.heightCm=Tall==1.?0.:D.baseHeight()*Tall;
        if(!D.sizeOK()) continue;
        std::snprintf(name,sizeof name,"umgebung/variante%d/%d%%/hoehe%.1f",Variant,Scale,Tall);
        if(only && !std::strstr(name,only)) continue;
        const int Style=Variant%6,Floors=Style%3?2:1;
        FSolarPainter T; T.House(0.,0.,Floors,Style==1?Klinker:0xefe6d4,Style%2?Slate:Brick);
        // The same placement as NeighbourHouse(): positions scale, pitched parts follow the new slope.
        const FVector Size(D.depth()/411.,D.width()/505.,D.height()/D.baseHeight());
        const bool Uniform=std::abs(Size.X-Size.Z)<.00001;
        std::vector<Rec> Out;
        for(auto r:T.R)
        {
            if(r.shape>1 && r.shape!=3) { continue; }
            const FVector ax[3]={r.q.GetAxisX(),r.q.GetAxisY(),r.q.GetAxisZ()};
            r.c=r.c*Size;
            if(Uniform) { r.h=r.h*Size; Out.push_back(r); continue; }
            const FVector X=ax[0]*Size,Y=ax[1]*Size,Z=ax[2]*Size;
            r.q=(r.shape==1?FRotationMatrix::MakeFromZX(Z,X):r.shape==3?FRotationMatrix::MakeFromYX(Y,X):FRotationMatrix::MakeFromXY(X,Y)).ToQuat();
            const double Width=r.shape==3?FVector::CrossProduct(X,Y).Size()/Y.Size():X.Size();
            r.h=r.h*FVector(Width,Y.Size(),Z.Size());
            Out.push_back(r);
        }
        const double Slope0=Style==1?38.:Floors==1?41.:29.;
        const double Slope=std::atan(std::tan(Slope0*solar::rad)*Size.Z/Size.X)/solar::rad;
        const solar::Home Frame{-375.*Size.X,375.*Size.X,485.*Size.Y,-411.*Size.X,411.*Size.X,284.*Floors*Size.Z,Slope};
        analyse(name,Out,&Frame,0.);
    }
}
