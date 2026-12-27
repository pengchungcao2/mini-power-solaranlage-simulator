// Centimetres. Exercise the same support clearance and polar offsets as
// the game, using the installation coordinates before the cabinet tail.
#include "../Source/Solarwerk/SolarModel.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace solar;
namespace {
V unit(V a) { return a*(1./std::max(a.size(),.00001)); }
bool hits(V a,V b,V low,V high){
    double t0=0.,t1=1.;
    auto slab=[&](double p,double q,double lo,double hi){
        if(std::abs(q-p)<1.e-7)return p>lo&&p<hi;
        double s=(lo-p)/(q-p),t=(hi-p)/(q-p);
        if(s>t)std::swap(s,t);
        t0=std::max(t0,s);
        t1=std::min(t1,t);return t0<t1;
    };
    return slab(a.x,b.x,low.x,high.x)&&slab(a.y,b.y,low.y,high.y)&&slab(a.z,b.z,low.z,high.z);
}
struct Fixture{
  V origin,u,v,n,half;
  int panel,id;
  V local(V a) const {
      auto d=a-origin;return {d.dot(u),d.dot(v),d.dot(n)};
  }
};
struct Totals {
    int accepted=0,tried=0,legs=0,trunks=0,legHits=0,mainHits=0,withHits=0;
};
void examine(Totals& totals,const Build& b){
    totals.tried++;
    if(!b.layoutOK()||!b.unitOK()||!quote(b,baseBudget).valid())return;
    totals.accepted++;
    std::vector<Fixture> solids;
    for(int i=0;i<b.count;i++){
        if(b.panelBallast(i)){
            for(int j=0;j<4;j++)solids.push_back({b.ballastBlock(i,j),b.run(i),b.sideAxis(i),{0,0,1},{13.75,11.50,3.70},i,j});
        } else if(b.panelSite(i)==Site::Tile){
            double L=b.neighbor(i,-1)<0 ? 4. : 1.1,H=b.neighbor(i,1)<0?4.:1.1;
            for(double row:{-1.,1.}){
                const double U=row*.25*b.panelHeight(i);
                solids.push_back({b.local(i,U,(H-L)*.5,-3.65),b.upAxis(i),b.sideAxis(i),b.normal(i),{2.05,(b.panelWidth(i)+L+H)*.5,1.985},i,4});
                for(int sign:{-1,1}){
                    if(sign>0&&b.rowSize(i)>1)continue;
                    const double h=b.hookPosition(i,sign);
                    solids.push_back({b.local(i,U,h,-11.2),b.upAxis(i),b.sideAxis(i),b.normal(i),{5.7,1.7,.31},i,5});
                    solids.push_back({b.local(i,U+5.33,h,-8.66),b.upAxis(i),b.sideAxis(i),b.normal(i),{.34,1.7,2.625},i,6});
                }
            }
        }
    }
    const routing::JacketClearance clearance(b);
    bool any=false;
    for(int c=0;c<4;c++){
        if(b.branchCount(c)<2)continue;
        int lead=b.branchLead(c);
        auto pair=routing::branchPair(b,c);
        auto rawTouch=[&](V a,V z,int i,int pole,bool leg){
            for(const auto& f:solids){
                V p=f.local(a),q=f.local(z);
                const V extent=f.half+V{.39,.39,.39};
                if(hits(p,q,extent*(-1.),extent)){
                    if((leg?totals.legHits:totals.mainHits)<1){
                        std::printf("%s panel %d ch %d pole %+d unit %d site %d support %d/%d\n",
                            leg?"leg":"trunk",i,c,pole,b.unit,int(b.site),f.panel,f.id);
                    }
                    any=true;return true;
                }
            }
            return false;
        };
        auto touch=[&](V a,V z,int i,int pole,bool leg) {
            bool penetrates=false;
            auto run=[&](V from,V to){clearance.span(from,to,[&](V p,V q){
                if(rawTouch(p,q,i,pole,leg))penetrates=true;
            });};
            if(leg)run(a,z);
            else clearance.pair(a,z,{.37,.45,.17},pole,[&](V p,V q){
                if(rawTouch(p,q,i,pole,leg))penetrates=true;
            });
            return penetrates;
        };
        for(int i=0;i<b.count;i++){
            int slot=b.lines[i].port;
            if(slot%4!=c)continue;
            const auto leg=b.route(i);
            for(int pole:{-1,1}){
                totals.legs++;
                auto prev=leg.points[0]+pair.jacket(slot,pole);
                bool hit=false;
                for(int k=1;k+1<leg.size;k++){
                    auto now=leg.points[k]+pair.jacket(slot,pole);
                    if(k!=leg.rail)hit=hit||touch(prev,now,i,pole,true);
                    prev=now;
                }
                auto approach=pair.approach(leg.points[leg.size-2],slot,pole,0.,pole>0?3.35:4.34);
                approach.trace([&](V now){
                    if((now-prev).size()>.01)hit=hit||touch(prev,now,i,pole,true);
                    prev=now;
                });
                totals.legHits+=hit;
            }
        }
        auto w=b.trunk(c);
        assert(w.valid && w.size>=2);
        w.points[0]=pair.center-pair.axis*13.7;
        auto radius=[&](int k){
            if(k<=0||k+1>=w.size||k==w.rail||k+1==w.rail)return 0.;
            auto a=w.points[k]-w.points[k-1],z=w.points[k+1]-w.points[k];
            if(unit(a).dot(unit(z))>.999)return 0.;
            return std::min(3.1,.32*std::min(a.size(),z.size()));
        };
        for(int pole:{-1,1}){
            totals.trunks++;
            bool hit=false;
            for(int k=1;k<w.size;k++){
                if(k==w.rail)continue;
                auto a=w.points[k-1],z=w.points[k];
                auto t=unit(z-a);
                hit=hit||touch(a+t*radius(k-1),z-t*radius(k),lead,pole,false);
            }
            totals.mainHits+=hit;
        }
    }
    totals.withHits+=any;
}
void checkSpacing() {
    // The old fixed world offset becomes parallel to this paid segment.
    const V d{.37,.45,.17};
    V a{},z{};
    for(int pole:{-1,1}){
        bool checked=false;
        routing::pairSpan({},d*100.,d,pole,[&](V start,V end){
            if((end-start).size()<10.)return;
            if(pole<0){a=start;z=end;}
            else {
                const auto t=unit(z-a),diff=start-a;
                assert((diff-t*diff.dot(t)).size()>.78);
            }
            checked=true;
        });
        assert(checked);
    }
}
}
int main(){
    checkSpacing();
    int accepted=0;
    int failed=0;
    for(Site s:{Site::Garden,Site::Flat,Site::Tile}){
        Totals groups[2]{};
        for(int u:{2,4,16})for(int count:{8,12}){
            if(u==2&&count>8)continue;
            Game g;auto& b=g.cfg;
            b.assignJob(int(s));b.panel=0;b.unit=u;b.count=count;
            if(count>b.maxCount())continue;
            b.configureStations();g.plan(true);
            if(b.unit!=u||b.count!=count||!b.groupedPV()||!b.placeUnit(Face::EG))continue;
            b.optimize(false);
            examine(groups[0],b);
            for(int i=0;i<b.count;i++)for(double delta:{-180.,-75.,-10.,10.,75.,180.}){
                for(bool side:{false,true}){
                    auto a=b;
                    a.move(i,side?0.:delta,side?delta:0.);
                    examine(groups[1],a);
                }
            }
        }
        for(int i=0;i<2;i++){
            auto t=groups[i];failed+=t.withHits;accepted+=t.accepted;
            printf("site=%d group=%d tried=%d accepted=%d layouts hit=%d legs hit=%d/%d main conductors hit=%d/%d\n",int(s),i,t.tried,t.accepted,t.withHits,t.legHits,t.legs,t.mainHits,t.trunks);
        }
    }
    assert(accepted>=338);
    return failed?1:0;
}
