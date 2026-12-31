// Native audit. CheckProductOverlaps.ps1 extracts the actual installed
// geometry code. This adapter captures its primitives before batching.
#include "ProductOverlapCases.h"
#include "SolarConnector.h"
#include "SolarTrialAC.h"
#include "SolarMotion.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <tuple>
#include <stdexcept>
#include <string>
#include <vector>
// The game clips duplicate finished cable runs before painting them.
// Provide the small UE container surface used by FreshLeadRun so this
// recorder exercises that exact path rather than omitting the cables.
using int32=int;
template<int> struct TInlineAllocator {};
template<class K,class V> struct TPair { K Key; V Value; };
template<class T,class Alloc=void> struct TArray : std::vector<T>
{
    int Num() const { return static_cast<int>(this->size()); }
    template<class... Args> void Emplace(Args... args) { this->push_back(T{args...}); }
    void RemoveAtSwap(int i) { (*this)[i]=this->back(); this->pop_back(); }
};
constexpr double UE_PI=3.14159265358979323846;
struct FVector {
    double X=0,Y=0,Z=0;
    static const FVector UpVector,ForwardVector,RightVector;
    FVector()=default;
    explicit FVector(double a):X(a),Y(a),Z(a){}
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator+(FVector v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator-(FVector v) const {return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator-() const {return {-X,-Y,-Z};}
    FVector operator*(double k) const {return {X*k,Y*k,Z*k};}
    FVector operator/(double k) const {return *this*(1./k);}
    FVector& operator+=(FVector v){return *this=*this+v;}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    double SizeSquared()const{return DotProduct(*this,*this);}
    double Size()const{return std::sqrt(SizeSquared());}
    FVector GetSafeNormal()const{return SizeSquared()>1.e-16?*this/Size():FVector{};}
};
const FVector FVector::ForwardVector{1,0,0},FVector::RightVector{0,1,0},FVector::UpVector{0,0,1};
double dot(FVector a,FVector b){return FVector::DotProduct(a,b);}
FVector cross(FVector a,FVector b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
struct FQuat {
    FVector i{1,0,0},j{0,1,0},k{0,0,1};
    static const FQuat Identity;
    FQuat()=default;
    FQuat(FVector x,FVector y,FVector z):i(x),j(y),k(z){}
    FQuat(FVector axis,double t){
        auto rot=[&](FVector a){return a*std::cos(t)+cross(axis,a)*std::sin(t)+axis*(dot(a,axis)*(1.-std::cos(t)));};
        i=rot(i);j=rot(j);k=rot(k);
    }
    FVector RotateVector(FVector v)const{return i*v.X+j*v.Y+k*v.Z;}
    FQuat operator*(FQuat r)const{return {RotateVector(r.i),RotateVector(r.j),RotateVector(r.k)};}
    FVector GetAxisX()const{return i;}
    FVector GetAxisY()const{return j;}
    FVector GetAxisZ()const{return k;}
    FQuat ToQuat()const{return *this;}
    static FQuat MakeFromXZ(FVector x,FVector z){
        x=x.GetSafeNormal();
        const auto y=cross(z,x).GetSafeNormal();return {x,y,cross(x,y)};
    }
    static FQuat MakeFromZX(FVector z,FVector x){
        z=z.GetSafeNormal();
        const auto y=cross(z,x).GetSafeNormal();return {cross(y,z),y,z};
    }
    static FQuat FromZ(FVector z){
        z=z.GetSafeNormal();
        const auto axis=cross(FVector::UpVector,z);
        if(axis.SizeSquared()<1.e-16) return z.Z>0.?Identity:FQuat(FVector::RightVector,UE_PI);
        return FQuat(axis.GetSafeNormal(),std::atan2(axis.Size(),z.Z));
    }
};
const FQuat FQuat::Identity{};
using FRotationMatrix=FQuat;
namespace FCStringAnsi {int Strcmp(const char* x,const char* y){return std::strcmp(x,y);}}
namespace FMath {
double Min(double x,double y){return std::min(x,y);}
double Max(double x,double y){return std::max(x,y);}
double Atan(double x){return std::atan(x);}
double Sqrt(double x){return std::sqrt(x);}
template<typename T> T Lerp(T a,T b,double t){return a+(b-a)*t;}
}
namespace solarpaint {
#include "PaintColors.inl"
FQuat Tilt(double pitch){return FQuat(FVector::RightVector,-pitch*solar::rad);}
}

struct Shape {
    std::string group;
    int number,type;
    FVector c,h;
    FQuat q;
    int tone=0;
    FVector support(FVector d)const{
        const double x=dot(d,q.i)*h.X,y=dot(d,q.j)*h.Y,z=dot(d,q.k)*h.Z;
        auto sign=[](double n){return n<0.?-1.:n>0.?1.:0.;};
        const double k=std::sqrt(x*x+y*y+(type==2?z*z:0.));
        if(type==2 && k>0.)return c+q.RotateVector({x*h.X/k,y*h.Y/k,z*h.Z/k});
        if(type==1)return c+q.RotateVector({k?x*h.X/k:0.,k?y*h.Y/k:0.,sign(z)*h.Z});
        return c+q.RotateVector({sign(x)*h.X,sign(y)*h.Y,sign(z)*h.Z});
    }
    FVector extents()const{
        return {support({1,0,0}).X-c.X,support({0,1,0}).Y-c.Y,support({0,0,1}).Z-c.Z};
    }
};
struct Hit {
    double depth=0.,upper=0.;
    FVector position;
    int a=-1,b=-1;
};
// Expand a convex hull inside A-B. Its least signed face distance is
// a lower bound on penetration. A support plane along that normal gives
// an upper bound. Only a proven lower bound above 0.5 cm enters the report.
Hit penetration(const Shape& a,const Shape& b){
    constexpr double limit=.5,epsilon=1.e-7;
    struct Pt {FVector p,wa;};
    struct Face {int i,j,k;FVector normal;double d;};
    std::vector<Pt> pts;
    std::vector<Face> faces;
    auto support=[&](FVector n){
        const auto w=a.support(n);
        return Pt{w-b.support(-n),w};
    };
    for(auto axis:{a.q.i,a.q.j,a.q.k,b.q.i,b.q.j,b.q.k}){
        if(dot(axis,support(axis).p)<=limit+epsilon || dot(-axis,support(-axis).p)<=limit+epsilon) return {};
    }
    FVector n=(b.c-a.c).GetSafeNormal();
    if(n.SizeSquared()<.1)n={1.,0.,0.};
    pts.push_back(support(n));pts.push_back(support(-n));
    const auto along=(pts[1].p-pts[0].p).GetSafeNormal();
    pts.push_back(support(cross(along,std::abs(along.Z)<.8?FVector::UpVector:FVector::RightVector).GetSafeNormal()));
    pts.push_back(support(cross(along,pts[2].p-pts[0].p).GetSafeNormal()));
    const auto inside=(pts[0].p+pts[1].p+pts[2].p+pts[3].p)*.25;
    auto add=[&](int i,int j,int k){
        const auto p=pts[i].p;
        auto axis=cross(pts[j].p-p,pts[k].p-p).GetSafeNormal();
        if(axis.SizeSquared()<.5)return;
        if(dot(axis,inside-p)>0.){axis=-axis;std::swap(j,k);}
        faces.push_back({i,j,k,axis,dot(p,axis)});
    };
    add(0,1,2);add(0,1,3);add(0,2,3);add(1,2,3);
    for(int iter=0;iter<256 && !faces.empty();++iter){
        const auto nearest=*std::min_element(faces.begin(),faces.end(),[](auto& l,auto& r){return l.d<r.d;});
        const auto v=support(nearest.normal);
        const double upper=dot(nearest.normal,v.p);
        if(upper<=limit+epsilon) return {};
        if((upper-nearest.d<=.001 && nearest.d>limit+epsilon) || upper-nearest.d<epsilon || iter==255){
            if(nearest.d<=limit+epsilon) return {};
            FVector contact=(a.c+b.c)*.5;
            // Coplanar rectangular faces have several triangles. Find one
            // containing the perpendicular foot, to avoid a remote camera.
            for(const auto& f:faces){
                if(f.d>nearest.d+.00001) continue;
                const auto& p=pts[f.i]; const auto& u=pts[f.j]; const auto& w=pts[f.k];
                const auto e=u.p-p.p,g=w.p-p.p,t=f.normal*f.d-p.p;
                const double area=dot(cross(e,g),f.normal);
                const double x=dot(cross(t,g),f.normal)/area,y=dot(cross(e,t),f.normal)/area;
                if(x<-.00001 || y<-.00001 || x+y>1.00001) continue;
                contact=p.wa+(u.wa-p.wa)*x+(w.wa-p.wa)*y-f.normal*(f.d*.5);
                break;
            }
            return {nearest.d,upper,contact,a.number,b.number};
        }
        std::vector<std::pair<int,int>> rim;
        auto edge=[&](int i,int j){
            auto it=std::find(rim.begin(),rim.end(),std::make_pair(j,i));
            if(it==rim.end()) rim.emplace_back(i,j); else rim.erase(it);
        };
        std::erase_if(faces,[&](const Face& f){
            if(dot(f.normal,v.p)-f.d<=1.e-9) return false;
            edge(f.i,f.j);edge(f.j,f.k);edge(f.k,f.i);
            return true;
        });
        if(rim.empty()) return {};
        const int id=int(pts.size());pts.push_back(v);
        for(auto [i,j]:rim)add(i,j,id);
    }
    return {};
}
struct Recorder {
    std::vector<Shape> solids;
    int acPackSerial=0;
    std::string role="unit0";
    std::string actor;
    solar::routing::HookBatches HookBatches{};
    struct Scope {
        Recorder& r; std::string saved;
        Scope(Recorder& state,std::string name):r(state),saved(r.role){r.role=name;}
        ~Scope(){r.role=saved;}
    };
    void Part(FVector p,FVector s,int tone,FQuat r={},int type=0){
        if(!std::isfinite(p.X+p.Y+p.Z+s.X+s.Y+s.Z)) throw std::runtime_error("non-finite primitive");
        solids.push_back({actor.empty()?role:actor,int(solids.size()),type,p,{std::abs(s.X)*.5,std::abs(s.Y)*.5,std::abs(s.Z)*.5},r,tone});
    }
    void Box(double x,double y,double z,double d,double w,double h,int tone){Part({x,y,z},{d,w,h},tone);}
    void Beam(FVector a,FVector b,double d,int tone,bool round=false){
        auto delta=b-a;
        if(delta.Size()>=.01) Part((a+b)*.5,{d,d,delta.Size()},tone,FQuat::FromZ(delta),round?1:0);
    }
    void Ellipsoid(FVector p,FVector s,int tone){Part(p,s,tone,{},2);}
    template<typename... T> void ReplacementGlove(T...){throw std::runtime_error("moving hands outside fixture");}
#include "ProductGeometry.inl"
    void service(const solar::Game& G,double T){
        using namespace solarpaint;
        using Phase=solar::UpgradePhase;
        const auto& B=G.cfg;
        const auto& U=G.upgrade;
        const auto& O=U.offer;
        const auto Stage=U.phase;
        const auto Up=FVector::UpVector,Side=FVector::RightVector,F=FVector::ForwardVector;
        const FVector Ground{};
        actor="carton";
#include "ProductService.inl"
    }
    void surroundings(const solar::Build& b){
        const auto h=b.house();
        const auto at=b.unitAnchor();
        const double width=2.*h.halfWidth;
        if(!solar::Build::indoor(at.face)){
            role="wall-front-envelope";
            const double wall=h.edgeZ-(b.tile()?12.:20.);
            Box(h.front+9.,0.,wall*.5,18.,width,wall,0);
            role="roof";
            if(!b.tile()){
                const double run=b.roofRun();
                Box((run-5.)*.5,0.,h.edgeZ-13.,run+5.,width+40.,24.,0);
                const int strips=std::max(1,int(std::round((run+5.)/82.)));
                const double d=(run+5.)/strips;
                for(int i=0;i<strips;++i)
                    Box(-5.+d*(i+.5),0.,h.edgeZ-1.,d-1.,width+36.,2.,0);
            }else{
                const solar::roofhook::Grid grid(h);
                const auto pitch=solarpaint::Tilt(h.slope);
                const auto p=[&](double u,double v,double n){
                    return FVector(h.left,0.,h.edgeZ)+pitch.RotateVector({u,v,n});
                };
                const double span=grid.rows*grid.depth;
                Part(p(span*.5,0.,-14.6),{span+2.,width+38.,22.},0,pitch);
                Part(p(span*.5,0.,-4.15),{span+.5,width+40.,1.8},0,pitch);
                uint32_t seed=2791+int(h.left);
                auto random=[&](){seed=seed*196314165u+907633515u;return (seed>>9)/8388608.f;};
                for(int i=0;i<grid.rows;++i)for(int j=0;j<grid.cols;++j){
                    const double lift=-.13f+.25f*random();
                    random();
                    ClayPan(p((i+.5)*grid.depth,(j+.5)*grid.spacing-(width+40.)*.5,0.),
                            pitch,grid.depth,grid.spacing,lift,0);
                }
            }
        }else{
            using namespace solar::apartment;
            const double floor=b.surface(at).z;
            auto rect=[&](const solar::Furniture& a,double z){
                Box(h.front+(a.left+a.right)*.5,(a.lo+a.hi)*.5,floor+.5*z,
                    a.right-a.left,a.hi-a.lo,z,0);
            };
            role="wall-room-envelope";
            for(const auto& a:dividers)rect(a,wallTop);
            for(double x:{front-8.,rear+8.})rect({x-8.,x+8.,-half,half},wallTop);
            for(double y:{-half-8.,half+8.})rect({front,rear,y-8.,y+8.},wallTop);
            int k=0;
            for(const auto& a:suites){role="furniture-envelope-"+std::to_string(++k);rect(a,250.);}
            for(const auto& a:solar::living){
                role="furniture-envelope-"+std::to_string(++k);
                rect(&a==&solar::living[8]?solar::Furniture{362.,528.,540.,570.}:a,250.);
            }
            if(solar::twoStoreys(b)){role="furniture-stairs-envelope";rect(stairs(b.design),250.);}
        }
    }
    size_t draw(const solar::Game& g){
        const auto& b=g.cfg;
        Equipment(g,true);
        const auto count=solids.size();
        if(!g.acProfessional()) {role="cable-ac";ACEquipmentLead(b);}
        CrossLeads(b);
        for(int i=0;i<b.count;++i){
            role="cable-pv"+std::to_string(i+1);
            Harness(b,i,false,false);
        }
        surroundings(b);
        return count;
    }
};
struct Catalogue {int type,id,variant;const char* key;const char* title;};
constexpr Catalogue names[]={
#include "SolarProductList.inl"
};
struct Case {
    int unit,lab,pack,packs,ac,house,mount,map;
    std::string name()const{
        if(lab>=solar::Selection::retrofitLab)return solar::labModels[lab].key;
        if(unit==solar::hms400)return "hms4001t";
        if(ac>=4){
            for(const auto& model:solar::labModels)
                if(std::string_view(model.name)==solar::acStores[ac].name)return model.key;
            throw std::runtime_error("Missing AC product name");
        }
        if(unit==18) return "hms2000+hms2000";
        if(unit==19) return "hms2000+hms800";
        const int id=map>=0?26:unit==21?20:unit>=12 && unit<=15?unit-4:unit;
        std::string suffix;
        if(id!=unit) suffix=unit==21?"+2luna":map>=0?"+"+std::to_string(unit-26)+"luna":"+hit10kwh";
        for(const auto& n:names)
            if(n.type==(lab>=0?4:ac>=0?2:0) && n.id==(lab>=0?lab:ac>=0?ac:id) && n.variant==std::max(map,0))
                return std::string(n.key)+suffix;
        throw std::runtime_error("Missing product name");
    }
    std::string packName()const{
        if(pack==9)return "ab3000x";
        if(pack==solar::venusDPack)return "mst-e2.5st-d";
        if(pack==solar::msa2Peer)return "msa2-peer";
        for(const auto& n:names)if(n.type==1 && n.id==pack)return n.key;
        return "";
    }
};
struct Pair {
    Case fixture;
    std::string subject,obstacle;
    Hit hit;
    int total=0,preview=0;
    FVector eye,aim;
    std::string matches;
    // "seated" when the deepest pair is two coaxial round parts, such as a
    // plug in its socket or the two halves of a coupler. Anything else
    // stays "review". The pair list itself is unchanged.
    std::string kind="review";
};
bool seated(const Shape& a,const Shape& b){
    if(a.type!=1 || b.type!=1) return false;
    if(std::abs(dot(a.q.k,b.q.k))<.978) return false;
    const auto d=b.c-a.c;
    return (d-a.q.k*dot(d,a.q.k)).Size()<=.45;
}
bool holds(const Shape& s,FVector p){
    const auto d=p-s.c;
    const double x=dot(d,s.q.i)/s.h.X,y=dot(d,s.q.j)/s.h.Y,z=dot(d,s.q.k)/s.h.Z;
    if(s.type==0) return std::abs(x)<=1. && std::abs(y)<=1. && std::abs(z)<=1.;
    if(s.type==1) return std::abs(z)<=1. && x*x+y*y<=1.;
    return x*x+y*y+z*z<=1.;
}
// An internal lead has to enter its device somewhere. Also "seated":
// - the last piece of such a lead ends inside the part it plugs into
//   (one end in, one end out, at most 1.5 cm deep), and
// - the lead passes through a thin round collar or grommet on its way
//   (a disc up to 1 cm thick and 3.2 cm across).
// A lead that crosses a housing with both ends outside stays "review".
bool entered(const Shape& part,const Shape& lead,double depth){
    if(lead.group!="cable-internal" || lead.type!=1) return false;
    const auto reach=lead.q.k*lead.h.Z;
    const bool first=holds(part,lead.c-reach),last=holds(part,lead.c+reach);
    if(first!=last) return depth<=1.5;
    return !first && part.type==1 && part.h.Z<=.5 && part.h.X<=1.6 && part.h.Y<=1.6;
}
bool isProduct(const std::string& k){
    return k.starts_with("unit") || k.starts_with("pack") || k.starts_with("HIT") || k.starts_with("LUNA") ||
           k=="ac-unit" || k.starts_with("trial-ac-");
}
std::vector<Pair> results;
std::ofstream coverage("overlap-coverage.csv");
std::ofstream footClearance("luna-clearance.csv");
std::ofstream trialClearance("trial-ac-clearance.csv");
std::ofstream faces("overlap-faces.csv");
int visibleFaces=0, maxLeadConflicts=0;
std::ostream& operator<<(std::ostream& out,const FVector& p){return out<<p.X<<','<<p.Y<<','<<p.Z;}
std::ostream& operator<<(std::ostream& out,const Case& c){
    return out<<c.name()<<','<<c.unit<<','<<c.map<<','<<c.lab<<','<<c.ac<<','<<c.packName()<<','<<c.packs
              <<','<<(c.house?"Steildach":"Flachdach")<<','<<(c.mount==0?"Dach":c.mount==1?"Fassade":"EG");
}
// Distinct paint on coincident, outward-facing box faces can flicker even
// though the two parts belong to the same rigid assembly. Work in its own
// basis so a sloped roof doesn't hide a conflict. Ignore hidden midpoints,
// seams narrower than 0.8 mm and patches smaller than 15 square mm.
int faceConflicts(const std::vector<Shape>& bodies,size_t count,FQuat basis,const Case* fixture=nullptr){
    const FVector axis[]={basis.i,basis.j,basis.k};
    struct Face { double level; int part; double lo[2],hi[2]; };
    std::vector<Face> planes[3][2];
    for(size_t i=0;i<count;++i){
        const auto& a=bodies[i];
        if(a.type)continue;
        double lo[3],hi[3],volume=1.;
        for(int d=0;d<3;++d){
            const double center=dot(a.c,axis[d]),half=dot(a.support(axis[d])-a.c,axis[d]);
            lo[d]=center-half; hi[d]=center+half;
            volume*=half;
        }
        if(std::abs(volume-a.h.X*a.h.Y*a.h.Z)>1.e-6)continue; // oriented detail
        for(int d=0;d<3;++d)for(int side=0;side<2;++side){
            const int u=(d+1)%3,v=(d+2)%3;
            planes[d][side].push_back({side?hi[d]:lo[d],a.number,{lo[u],lo[v]},{hi[u],hi[v]}});
        }
    }
    int hits=0;
    for(int d=0;d<3;++d)for(int side=0;side<2;++side){
        auto& p=planes[d][side];
        std::sort(p.begin(),p.end(),[](auto& a,auto& b){return a.level<b.level;});
        for(size_t i=0;i<p.size();++i)for(size_t j=i+1;j<p.size() && p[j].level-p[i].level<1.e-6;++j){
            const auto& a=bodies[p[i].part]; const auto& b=bodies[p[j].part];
            if(a.tone==b.tone)continue;
            auto mid=axis[d]*(p[i].level+(side?.001:-.001));
            double area=1.;
            for(int k=0;k<2;++k){
                const double lo=std::max(p[i].lo[k],p[j].lo[k]),hi=std::min(p[i].hi[k],p[j].hi[k]);
                if(hi-lo<.08){area=0.;break;}
                area*=hi-lo;
                mid=mid+axis[(d+k+1)%3]*((hi+lo)*.5);
            }
            if(area<.15 || std::any_of(bodies.begin(),bodies.begin()+count,
                [&](const Shape& s){return holds(s,mid);}))continue;
            if(fixture) faces<<*fixture<<','<<a.group<<','<<b.group<<','<<a.number<<','<<b.number<<','
                <<(side?1:-1)*(d+1)<<','<<area<<','<<mid<<'\n';
            ++hits;
        }
    }
    return hits;
}
bool scan(solar::Game& g,Case c){
    coverage<<c<<',';
    if(!productcheck::setup(g,c.unit,c.lab,c.pack,c.packs,c.ac,c.house,c.mount,c.map)){
        coverage<<"no-placement,,,,,,\n";
        return false;
    }
    const auto& b=g.cfg;
    const auto anchor=b.unitAnchor();
    Recorder r;
    const auto equipment=r.draw(g);
    visibleFaces+=faceConflicts(r.solids,equipment,solarpaint::Tilt(b.unitInclination()),&c);
    std::vector<FVector> ext;
    std::vector<int> subjects,others;
    std::map<std::string,std::pair<FVector,FVector>> bounds;
    for(auto& a:r.solids){
        const auto h=a.extents();
        ext.push_back(h);
        if(isProduct(a.group)){
            subjects.push_back(a.number);
            auto& [lo,hi]=bounds.try_emplace(a.group,a.c,a.c).first->second;
            lo={std::min(lo.X,a.c.X-h.X),std::min(lo.Y,a.c.Y-h.Y),std::min(lo.Z,a.c.Z-h.Z)};
            hi={std::max(hi.X,a.c.X+h.X),std::max(hi.Y,a.c.Y+h.Y),std::max(hi.Z,a.c.Z+h.Z)};
        }else others.push_back(a.number);
    }
    // Both feet and the inverter supports belong to the context, so
    // the product/context pass below would never compare these pairs.
    // A positive world-AABB gap bounds the true distance from below.
    // Never interpret touching envelopes as a proven clear result.
    if(c.mount==1 && (c.unit==21 || (c.map>=0 && c.unit>26))){
        int arms=0;
        for(int i:others) if(r.solids[i].group=="rack-luna-arm"){
            ++arms;
            std::map<std::string,double> gaps;
            for(int j:others){
                const auto& group=r.solids[j].group;
                if(group!="rack" && !group.starts_with("cable-") && group!="wall-front-envelope")continue;
                const auto d=r.solids[i].c-r.solids[j].c;
                const auto h=ext[i]+ext[j];
                const FVector gap{std::max(0.,std::abs(d.X)-h.X),std::max(0.,std::abs(d.Y)-h.Y),
                                  std::max(0.,std::abs(d.Z)-h.Z)};
                auto& best=gaps.try_emplace(group,gap.Size()).first->second;
                best=std::min(best,gap.Size());
            }
            if(!gaps.contains("rack") || !gaps.contains("cable-bat"))
                throw std::runtime_error("Missing LUNA mount or wiring");
            for(const auto& [group,gap]:gaps)
                footClearance<<c<<','<<i<<','<<group<<','<<gap*10.<<','<<(gap>1e-6?"clear":"review")<<'\n';
        }
        if(arms!=2)throw std::runtime_error("Missing LUNA support arms");
    }
    std::map<std::pair<std::string,std::string>,Pair> pairs;
    for(int i:subjects)for(int j:others){
        const auto& a=r.solids[i];const auto& other=r.solids[j];
        const auto separation=other.c-a.c;
        const auto extent=ext[i]+ext[j];
        if(std::abs(separation.X)>=extent.X-.5 || std::abs(separation.Y)>=extent.Y-.5 || std::abs(separation.Z)>=extent.Z-.5) continue;
        const auto hit=penetration(a,other);
        if(hit.depth<=.5)continue;
        // Check every PV crossing, even if a deeper, correctly seated
        // connector in the same pair of groups would mask it below.
        if(b.solarbankMax() && a.group=="unit0" && other.group.starts_with("cable-pv") &&
            !seated(a,other)) ++maxLeadConflicts;
        auto& p=pairs[{a.group,other.group}];
        p.fixture=c;p.subject=a.group;p.obstacle=other.group;
        if(p.total++)p.matches+=" ";
        p.matches+=std::to_string(i)+"/"+std::to_string(j);
        if(p.hit.depth>=hit.depth)continue;
        p.hit=hit;
        p.kind=seated(a,other) || entered(a,other,hit.upper)?"seated":"review";
        const auto [low,high]=bounds.at(a.group);
        const auto midpoint=(low+high)*.5;
        const auto q=solarpaint::Tilt(b.unitInclination());
        const auto side=hit.position-midpoint;
        const double x=dot(side,q.i),y=side.Y;
        const auto dir=FVector(c.mount==1?-.38:x>=0.?.84:-.84,(y>=0.?1.:-1.)*(std::abs(y)>10.?1.35:.86),.51);
        p.eye=hit.position+q.RotateVector(dir.GetSafeNormal())*54.;
        p.aim=hit.position;
        if(c.unit==20 && c.mount==0)
            p.eye=hit.position+q.RotateVector({37.,6.,14.});
        if(c.mount==1 && a.group.starts_with("LUNA"))
            p.eye={b.house().front-3.,hit.position.Y+(y>=0.?38.:-38.),hit.position.Z+8.};
        // Show where the wall rail emerges from the rear of the E1
        // instead of centring a buried witness on the opaque side panel.
        if(c.mount==1 && a.group=="LUNA1"){
            p.eye={b.house().front-1.6,hit.position.Y+26.,hit.position.Z+14.};
            p.aim+=FVector(8.,0.,0.);
        }
        // The isolator post obscures the AC+ cable from the uphill side.
        if(c.ac==2 && a.group=="ac-unit" && c.mount==0){
            p.eye=hit.position+q.RotateVector({-20.,-39.,7.});
            p.aim+=q.RotateVector({0.,-1.5,-1.3});
        }
    }
    if(!bounds.contains("unit0") || (c.ac>=0 && !bounds.contains("ac-unit")))
        throw std::runtime_error("Missing primary device");
    if(solar::trialac::connected(b)){
        const auto key=std::string("trial-ac-")+b.labModel()->key;
        if(!bounds.contains(key) || !std::any_of(others.begin(),others.end(),
                [&](int i){return r.solids[i].group=="cable-ac-trial";}))
            throw std::runtime_error("Missing AC cabinet or AC lead");
        for(const auto& [id,p]:pairs) if(p.subject==key && p.obstacle.starts_with("cable-pv"))
            throw std::runtime_error("PV harness reaches a trial AC cabinet");
        // Report positive lower bounds even when there is no collision row.
        // The retained microinverter and its MC4 sockets are a separate part.
        const auto& [lo,hi]=bounds.at(key);
        const auto& [hostLo,hostHi]=bounds.at("unit0");
        std::map<std::string,double> gaps,separation;
        for(int j:others){
            const auto& part=r.solids[j];
            if(!part.group.starts_with("cable-pv"))continue;
            const auto a=lo-(part.c+ext[j]),d=part.c-ext[j]-hi;
            const FVector gap{std::max({0.,a.X,d.X}),std::max({0.,a.Y,d.Y}),std::max({0.,a.Z,d.Z})};
            auto& best=gaps.try_emplace(part.group,gap.Size()).first->second;
            best=std::min(best,gap.Size());
            // A pitched stand and a long cable can have intersecting world
            // boxes. Resolve the lower bound on each actual primitive pair.
            // A strictly positive support-plane gap proves separation even
            // for cylinders; failure to find an axis does not prove a hit.
            for(int i:subjects){
                const auto& body=r.solids[i];
                if(body.group!=key)continue;
                double lower=gap.Size();
                auto test=[&](FVector direction){
                    const auto n=direction.GetSafeNormal();
                    if(n.SizeSquared()<.5)return;
                    lower=std::max({lower,dot(n,part.support(-n)-body.support(n)),
                                          dot(n,body.support(-n)-part.support(n))});
                };
                test(body.c-part.c);
                for(auto axis:{body.q.i,body.q.j,body.q.k}){
                    test(axis);
                    for(auto other:{part.q.i,part.q.j,part.q.k})test(cross(axis,other));
                }
                for(auto axis:{part.q.i,part.q.j,part.q.k})test(axis);
                auto& distance=separation.try_emplace(part.group,lower).first->second;
                distance=std::min(distance,lower);
            }
        }
        if(int(gaps.size())!=b.count)throw std::runtime_error("Missing PV harness");
        for(const auto& [group,gap]:gaps)
            trialClearance<<c<<','<<key<<','<<group<<','<<gap*10.<<','<<separation.at(group)*10.
                          <<','<<(separation.at(group)>1e-6?"clear":"review")
                          <<','<<lo<<','<<hi<<','<<hostLo<<','<<hostHi<<'\n';
    }
    if(c.pack==solar::msa2Peer){
        // The extra device shares the AC trial harness and sits beside the
        // first unit. A stacked battery or two bodies at the same spot fail.
        std::vector<FVector> centres;
        for(const auto& part:r.solids)if(part.group=="trial-ac-msa2" && part.type==0 &&
                std::abs(part.h.Y*2.-b.labModel()->width)<1.e-6 && part.h.Z>20.)
            centres.push_back(part.c);
        if(centres.size()!=2 || std::abs(std::abs(centres[0].Y-centres[1].Y)-58.)>1.e-5 ||
           std::abs(centres[0].Z-centres[1].Z)>1.e-5 || std::abs(centres[0].X-centres[1].X)>1.e-5)
            throw std::runtime_error("MS-A2 must use two side-by-side cabinets");
    }else for(int k=1;k<=c.packs;++k) if(!bounds.contains("pack"+std::to_string(k)))
        throw std::runtime_error("Missing installed expansion module");
    for(auto& [key,p]:pairs)results.push_back(p);
    coverage<<"checked,"<<anchor.u<<','<<anchor.v<<','<<subjects.size()<<','<<others.size()<<','<<pairs.size()<<','<<b.count<<"\n";
    return true;
}
void controls(){
    Shape a{"A",0,0,{0.,0.,0.},{1.,1.,1.},{}},b=a;
    for(int k=0;k<3;++k){
        b.type=k;
        b.c.X=1.5;
        if(penetration(a,b).depth>0.)throw std::runtime_error("5 mm threshold equality");
        b.c.X=1.4;
        const auto hit=penetration(a,b);
        if(hit.depth<.599 || hit.upper>.601)throw std::runtime_error("6 mm reference failed");
    }
    b.type=0;b.c={2.2,2.2,0.};b.q=FQuat(FVector::UpVector,.25*UE_PI);
    if(penetration(a,b).depth>0.)throw std::runtime_error("disjoint oriented solids");
    const auto pitch=solarpaint::Tilt(34.);
    a.q=b.q=pitch;b.number=1;b.tone=1;b.c=pitch.i;
    if(faceConflicts({a,b},2,pitch)!=4)throw std::runtime_error("coincident paint control");
    b.c=pitch.RotateVector({1.,.1,.1});
    if(faceConflicts({a,b},2,pitch))throw std::runtime_error("offset paint control");
}
void maxDockClearance(solar::Game& g)
{
    using namespace solar;
    for(auto face:{Face::Ground,Face::Facade,Face::Roof,Face::Rear})
    for(double side:{-1.,1.})
    {
        auto& b=g.cfg;
        b=Build{Site::Tile,1,4,4};
        b.resetPose();
        b.peer=solarbankMaxUnit;
        b.dock=0;
        if(face==Face::Ground)b.mount={face,-250.,side*96.};
        else if(face==Face::Facade)b.mount={face,298.,side*425.};
        else {
            const auto range=b.limits(face);
            b.mount={face,(range.lo+range.hi)*.5,side*379.};
        }
        Recorder r;
        r.Equipment(g,true);
        // All three enclosures must be present. Their widths include
        // the collars, covers and any other lateral projections.
        std::map<std::string,std::pair<double,double>> width;
        for(const auto& part:r.solids) {
            if(part.group!="unit0" && part.group!="unit1" && part.group!="power-dock") continue;
            auto& [lo,hi]=width.try_emplace(part.group,part.c.Y,part.c.Y).first->second;
            const auto half=part.extents().Y;
            lo=std::min(lo,part.c.Y-half);
            hi=std::max(hi,part.c.Y+half);
        }
        if(width.size()!=3) throw std::runtime_error("missing 4 Pro, Power Dock or AE111 geometry");
        const auto& hub=width.at("power-dock");
        for(const auto key:{"unit0","unit1"}) {
            const auto& body=width.at(key);
            if(std::max(hub.first-body.second,body.first-hub.second)<4.2)
                throw std::runtime_error("Power Dock too close to cabinet outlet");
        }
    }
    std::cout<<"4 Pro + Power Dock + MAX: 8 mounted assemblies clear"<<std::endl;
}
#include "ProductServiceChecks.inl"
int main() try {
    controls();
    {
        Recorder loose;
        loose.UpgradeModule({},FQuat::Identity,solar::venusDPack,false,true);
        FVector hi(-1.e9),lo(1.e9);
        for(const auto& part:loose.solids){
            const auto e=part.extents();
            lo={std::min(lo.X,part.c.X-e.X),std::min(lo.Y,part.c.Y-e.Y),std::min(lo.Z,part.c.Z-e.Z)};
            hi={std::max(hi.X,part.c.X+e.X),std::max(hi.Y,part.c.Y+e.Y),std::max(hi.Z,part.c.Z+e.Z)};
        }
        const auto size=hi-lo;
        if(std::abs(size.X-32.)>.01 || size.Y<48. || size.Y>49. ||
           size.Z<=solar::packPitch(solar::venusDPack) || size.Z>21. ||
           faceConflicts(loose.solids,loose.solids.size(),FQuat::Identity))
            throw std::runtime_error("Unexpected loose MST-E2.5ST-D geometry");
        std::cout<<"MST-E2.5ST-D loose envelope cm incl. handles and connector "<<size<<std::endl;
    }
    auto g=std::make_unique<solar::Game>();
    maxDockClearance(*g);
    const bool servicePassed=serviceChecks(*g);
    constexpr auto head="product,unit,map0,lab,ac,pack,packs,house,mount,";
    faces<<head<<"first,second,part_a,part_b,signed_axis,area_cm2,x_cm,y_cm,z_cm\n";
    footClearance<<head<<"arm_part,obstacle,aabb_gap_lower_mm,status\n"<<std::fixed<<std::setprecision(5);
    trialClearance<<head<<"subject,obstacle,aabb_gap_lower_mm,separation_lower_mm,status,cab_lo_x_cm,cab_lo_y_cm,cab_lo_z_cm,"
                         "cab_hi_x_cm,cab_hi_y_cm,cab_hi_z_cm,host_lo_x_cm,host_lo_y_cm,host_lo_z_cm,"
                         "host_hi_x_cm,host_hi_y_cm,host_hi_z_cm\n"<<std::fixed<<std::setprecision(5);
    coverage<<head<<"status,anchor_u_cm,anchor_v_cm,device_parts,context_parts,pairs,panel_count\n";
    int missing=0,checked=0;
    auto variants=[&](int unit,int lab=-1,int ac=-1){
        for(int map=solar::mapSeries::has(unit)?0:-1;map<(solar::mapSeries::has(unit)?solar::mapSeries::models:0);++map)
            for(int p=-1;p<solar::storagePackCount;++p){
                const int limit=lab==solar::labIndex("venusd") && p==solar::venusDPack?5:
                    lab==solar::labIndex("msa2") && p==solar::msa2Peer?1:
                    lab>=0?0:ac<0?solar::stackLimit(unit,p):solar::acStackLimit(ac,p);
                for(int n=p<0?0:1;n<=limit;++n)for(int h=0;h<2;++h){
                    int count=0;
                    for(int m=0;m<3;++m){
                        Case c{unit,lab,p,n,ac,h,m,map};
                        if(scan(*g,c))++count;
                    }
                    if(!count){
                        ++missing;
                        std::cerr<<"Missing placements for unit "<<unit<<" lab "<<lab<<" ac "<<ac
                                 <<" pack "<<p<<" x "<<n<<" house "<<h<<std::endl;
                    }
                    checked+=count;
                }
            }
    };
    for(int u=0;u<solar::deviceCount;++u)variants(u);
    for(int t=0;t<solar::labModelCount;++t)variants(0,t);
    for(int ac=0;ac<solar::acStoreCount;++ac)variants(0,-1,ac);
    std::stable_sort(results.begin(),results.end(),[](auto& a,auto& b){
        return std::round(a.hit.depth*1000.)>std::round(b.hit.depth*1000.);
    });
    {
        std::ofstream kinds("overlap-kinds.csv");
        kinds<<head<<"subject,obstacle,upper_mm,kind\n"<<std::fixed<<std::setprecision(5);
        int open=0;
        for(const auto& p:results){
            kinds<<p.fixture<<','<<p.subject<<','<<p.obstacle<<','<<p.hit.upper*10.<<','<<p.kind<<'\n';
            open+=p.kind=="review";
        }
        std::cout<<"seated "<<results.size()-open<<" review "<<open<<std::endl;
    }
    std::cout<<"checked "<<checked<<" missing "<<missing<<" pairs "<<results.size()<<std::endl;
    std::ofstream shots("overlap-close.csv"),out("ueberschneidung.csv");
    shots<<"unit,lab,pack,packs,ac,house,mount,aim_x,aim_y,aim_z,eye_x,eye_y,eye_z,depth_mm,map0,product,subject,obstacle,contact_x,contact_y,contact_z\n"<<std::fixed<<std::setprecision(5);
    out<<head<<"subject,obstacle,lower_mm,upper_mm,x_cm,y_cm,z_cm,device_part,obstacle_part,part_pairs,capture,all_part_pairs\n"<<std::fixed<<std::setprecision(5);
    std::set<std::string> used;
    std::vector<FVector> contacts;
    for(auto& p:results){
        auto c=p.fixture;
        // Deduplicate repeated physical installations across wattages,
        // identical assemblies and stack heights before assigning cameras.
        auto key=c.name();
        if(p.subject.starts_with("LUNA")) key=p.subject=="LUNA-C1"?"LUNA-C1":"LUNA-E1";
        else if(c.map>=0) key="MAP0";
        else if(c.unit>=12 && c.unit<=15)key="HIT-store";
        else if(c.unit>=8 && c.unit<=11)key="HIT";
        else if(c.ac>=0 && p.subject=="unit0")key="hms800";
        else if(c.unit==18 || c.unit==19)key="hms2000";
        else if(c.unit==22 || c.unit==24)key="sxt500";
        // For equal-depth candidates prefer the opposite terminal and
        // pitched-roof views where they show the other side of a housing.
        const bool sameSpot=std::any_of(contacts.begin(),contacts.end(),
            [&](const FVector& v){return (v-p.hit.position).Size()<1.;});
        const bool preferred=(key!="solmate3" || (c.house && p.obstacle=="cable-pv2")) &&
            (key!="sxt500" || c.house) && (key!="sf2400acplus" || c.house);
        if(used.size()<10 && c.mount!=2 && !sameSpot && preferred && used.insert(key).second){
            contacts.push_back(p.hit.position);
            p.preview=int(used.size());
            shots<<c.unit<<','<<c.lab<<','<<c.pack<<','<<c.packs<<','<<c.ac<<','<<c.house<<','<<c.mount<<','
                 <<p.aim<<','<<p.eye<<','<<p.hit.depth*10.<<','<<c.map<<','<<c.name()<<','<<p.subject<<','<<p.obstacle<<','<<p.hit.position<<'\n';
        }
        out<<c<<','<<p.subject<<','<<p.obstacle<<','<<p.hit.depth*10.<<','<<p.hit.upper*10.<<','<<p.hit.position<<','
           <<p.hit.a<<','<<p.hit.b<<','<<p.total<<',';
        if(p.preview)out<<"ueberschneidung-"<<std::setw(2)<<std::setfill('0')<<p.preview<<".png";
        out<<','<<p.matches<<'\n';
    }
    std::cout<<"exposed contrasting faces "<<visibleFaces<<" MAX PV conflicts "<<maxLeadConflicts<<std::endl;
    return used.size()==10 && missing==0 && !visibleFaces && !maxLeadConflicts && servicePassed?0:1;
} catch(const std::exception& e) {
    std::cerr<<"Geometry check failed: "<<e.what()<<std::endl;
    return 1;
}
