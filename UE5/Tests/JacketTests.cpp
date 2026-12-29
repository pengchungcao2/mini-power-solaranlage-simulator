// Centimetres. Exercise the same support clearance and polar offsets as
// the game, using the installation coordinates before the cabinet tail.
#include "../Source/Solarwerk/SolarModel.h"
#include "../Source/Solarwerk/SolarRoofHook.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <string_view>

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
// Match the individual bars, lips and laminate in SolarArt. The space
// behind the glass and between the shoes of the rack stays usable.
std::vector<Fixture> fixtures(const Build& b,const Upgrade* history=nullptr){
    std::vector<Fixture> solids;
    for(int i=0;i<b.count;i++){
        if(b.panelBallast(i)){
            for(int side:{-1,1}){
                const auto run=b.run(i),lat=b.sideAxis(i),heel=b.foot(i,1,side);
                solids.push_back({heel+run*.47+V{0.,0.,4.65},run,lat,{0.,0.,1.},{.29,3.95,4.65},i,7});
                for(int end:{-1,1}){
                    const auto f=b.foot(i,end,side);
                    const auto top=b.local(i,end*b.holeU(),side*70.,-1.89);
                    const auto axis=unit(top-f);
                    const auto normal=unit(run*axis.z-V{0.,0.,axis.dot(run)});
                    solids.push_back({(f+top)*.5,axis,lat,normal,{(f-top).size()*.5,3.95,.305},i,8+(end+1)/2});
                }
            }
            const auto u=b.upAxis(i),v=b.sideAxis(i),n=b.normal(i);
            const double h=b.panelHeight(i)*.5,w=b.panelWidth(i)*.5,lip=b.flange();
            solids.push_back({b.local(i,0.,0.,1.02),u,v,n,{h-.55,w-.55,.305},i,10});
            for(double s:{-1.,1.}){
                solids.push_back({b.local(i,s*(h-.19),0.,0.),u,v,n,{.19,w,1.5},i,11});
                solids.push_back({b.local(i,0.,s*(w-.19),0.),u,v,n,{h-.38,.19,1.5},i,11});
                solids.push_back({b.local(i,s*(h-.5*lip),0.,-1.39),u,v,n,{.5*lip,w,.11},i,12});
                solids.push_back({b.local(i,0.,s*(w-.5*lip),-1.39),u,v,n,{h-lip,.5*lip,.11},i,12});
            }
            for(int j=0;j<4;j++)solids.push_back({b.ballastBlock(i,j)+V{0.,0.,3.85},b.run(i),b.sideAxis(i),{0,0,1},{13.325,11.075,.21},i,13});
            for(int j=0;j<4;j++)solids.push_back({b.ballastBlock(i,j),b.run(i),b.sideAxis(i),{0,0,1},{13.75,11.50,3.70},i,j});
        } else if(b.panelSite(i)==Site::Tile){
            double L=b.neighbor(i,-1)<0 ? 4. : 1.1,H=b.neighbor(i,1)<0?4.:1.1;
            const int before=history?retrofit::hookBatch(*history,i,b.count):b.count;
            for(double row:{-1.,1.}){
                const double U=row*.25*b.panelHeight(i);
                solids.push_back({b.local(i,U,(H-L)*.5,-3.65),b.upAxis(i),b.sideAxis(i),b.normal(i),{2.05,(b.panelWidth(i)+L+H)*.5,1.985},i,4});
                for(int sign:{-1,1}){
                    if(sign>0&&b.joints(i,Step::Bolts,before)==2)continue;
                    const double h=b.hookPosition(i,sign,before);
                    const auto seat=roofhook::locate(b,i,U,h);
                    const auto X=seat.seam,Y=seat.trough,A=U+4.1-X,C=h-Y;
                    auto steel=[&](double x,double y,double z,double l,double w,double t,int id){
                        solids.push_back({b.local(i,X+x,Y+y,z-roofhook::railPlane),
                            b.upAxis(i),b.sideAxis(i),b.normal(i),{l*.5,w*.5,t*.5},i,id});
                    };
                    steel(0.,0.,1.04,.64,3.4,6.92,5);
                    steel(-3.25,0.,4.81,7.14,3.4,.62,6);
                    steel(-6.5,0.,6.67,.64,3.4,3.1,14);
                    steel(.5*(A-6.5),0.,8.51,std::abs(A+6.5)+1.4,3.4,.58,15);
                    steel(A,.5*C,8.52,3.2,std::abs(C)+3.4,.58,16);
                    steel(A-1.75,C,8.98,7.7,4.7,.35,17);
                    steel(A,C,9.34,2.77,4.7,.38,18);
                    steel(A-1.68,C,9.73,.61,4.7,1.15,19);
                }
            }
        }
    }
    return solids;
}
int touch(V a,V z,double margin,const std::vector<Fixture>& solids){
    for(const auto& f:solids){
        const auto h=f.half+V{margin,margin,margin};
        if(hits(f.local(a),f.local(z),h*(-1.),h))return 1+f.id;
    }
    return 0;
}
// SolarArt::Harness rounds the paid polyline except at the fixed seat.
template<class Emit> void trace(const Wire& w,Emit emit){
    auto radius=[&](int k){
        if(k<=0||k+1>=w.size||k==w.rail||k+1==w.rail)return 0.;
        auto a=w.points[k]-w.points[k-1],z=w.points[k+1]-w.points[k];
        if(unit(a).dot(unit(z))>.999)return 0.;
        return std::min(3.1,.32*std::min(a.size(),z.size()));
    };
    for(int k=1;k<w.size;++k){
        if(k==w.rail)continue;
        const auto a=w.points[k-1],b=w.points[k],t=unit(b-a);
        const double r=radius(k);
        const auto z=b-t*r;
        emit(a+t*radius(k-1),z);
        if(!r)continue;
        const auto out=b+unit(w.points[k+1]-b)*r;
        auto prev=z;
        for(int j=1;j<=4;++j){
            const auto v=j*.25,u=1.-v;
            auto next=z*(u*u)+b*(2.*v*u)+out*(v*v);
            auto extra=unit(next-prev)*.22;
            emit(prev-extra,next+extra);
            prev=next;
        }
    }
}

struct Totals {
    int accepted=0,tried=0,legs=0,trunks=0,legHits=0,mainHits=0,withHits=0;
    int ends=0,gaps=0,direct=0,runHits=0,missing=0;
    double paid=0.;
    void report(int site,int group) const {
        printf("site=%d group=%d tried=%d accepted=%d layouts hit=%d legs hit=%d/%d main conductors hit=%d/%d "
               "runs hit=%d/%d disconnected=%d/%d missing fixtures=%d paid=%.3f cm\n",
            site,group,tried,accepted,withHits,legHits,legs,mainHits,trunks,runHits,direct,gaps,ends,missing,paid);
        std::fflush(stdout);
    }
};
void examine(Totals& totals,const Build& b,const Upgrade* history=nullptr){
    ++totals.tried;
    if(!b.layoutOK() || !b.unitOK() || !quote(b,baseBudget).valid())return;
    ++totals.accepted;
    const auto paid=b.purchasedWireLength();
    totals.paid+=paid;
    const auto solids=fixtures(b,history);
    routing::HookBatches batches;
    if(history)for(int i=0;i<b.count;++i)batches.installed[i]=retrofit::hookBatch(*history,i,b.count);
    const routing::JacketClearance clearance(b,batches);
    bool any=false;
    auto contact=[&](V a,V z,double margin){
        const int shape=touch(a,z,margin,solids);
        if(!shape)return false;
        if(!any && totals.withHits<3){
            printf("site %d unit %d count %d intersects part %d (%.3f %.3f %.3f)-(%.3f %.3f %.3f)\n",
                int(b.site),b.unit,b.count,shape-1,a.x,a.y,a.z,z.x,z.y,z.z);
        }
        any=true;return true;
    };
    auto connection=[&](V p,V q,double allowance){
        ++totals.ends;
        if((p-q).size()>allowance){++totals.gaps;any=true;}
    };
    for(int i=0;i<b.count;++i){
        if(b.branchCount(b.lines[i].port%4)>1)continue;
        if(i>=32){
            // Panel capacity exceeds scenery capacity.
            const auto part=b.tile()?b.local(i,.25*b.panelHeight(i),0.,-3.65):b.ballastBlock(i,2);
            if(clearance.clear(part,part,0.)){++totals.missing;any=true;}
        }
        const auto w=b.route(i);
        assert(w.valid && w.size>=2);
        if(w.rail>=2 && w.rail+1<w.size){
            const auto a=w.points[w.rail-1],z=w.points[w.rail];
            V left{},right{};
            bool start=true;
            clearance.span(w.points[w.rail-2],a,[&](V,V q){left=q;});
            clearance.span(z,w.points[w.rail+1],[&](V p,V){if(start)right=p;start=false;});
            connection(left,a,.001);
            connection(right,z,.001);
        }
        ++totals.direct;
        bool hit=false;
        trace(w,[&](V a,V z){
            auto run=[&](int pole){
                bool first=true;
                V previous{};
                auto test=[&](V p,V q){
                    if(!first)connection(previous,p,.001);
                    first=false;
                    previous=q;
                    hit=contact(p,q,pole?.31:.63)||hit;
                };
                if(pole)clearance.pair(a,z,{.18,.39,.27},pole,test);
                else clearance.span(a,z,test);
            };
            if(b.microPV()){run(-1);run(1);}
            else run(0);
        });
        totals.runHits+=hit;
    }
    for(int c=0;c<4;++c){
        if(b.branchCount(c)<2)continue;
        const auto pair=routing::branchPair(b,c,clearance);
        for(int i=0;i<b.count;++i){
            const int slot=b.lines[i].port;
            if(slot%4!=c)continue;
            const auto leg=b.route(i);
            assert(leg.valid && leg.size>=2);
            for(int pole:{-1,1}){
                ++totals.legs;
                bool hit=false;
                const auto offset=pair.jacket(slot,pole);
                auto test=[&](V p,V q){hit=contact(p,q,.39)||hit;};
                for(int k=1;k+1<leg.size;++k)
                    if(k!=leg.rail)clearance.span(leg.points[k-1]+offset,leg.points[k]+offset,test);
                // Both ends of the sliding plug and the slight overlap of
                // the curved segments match YLeg in SolarBranchWiring.inl.
                for(double gap:{0.,pair.travel}){
                    const auto from=leg.points[leg.size-2];
                    const auto path=pair.approach(from,slot,pole,gap,pole>0?3.35:4.34);
                    V prev=from+offset,end{};
                    path.trace([&](V now){
                        const auto d=now-prev;
                        if(d.dot(d)>.00001){
                            const auto extra=unit(d)*.045;
                            clearance.span(prev-extra,now+extra,[&](V p,V q){test(p,q);end=q;});
                        }
                        prev=now;
                    });
                    connection(end,path.tail,.046);
                    hit=contact(pair.inlet(slot,pole),path.tail,.9)||hit;
                }
                totals.legHits+=hit;
            }
        }
        auto w=b.trunk(c);
        assert(w.valid && w.size>=2);
        w.points[0]=pair.center-pair.axis*13.7;
        for(int pole:{-1,1}){
            ++totals.trunks;
            bool hit=false,first=true;
            const V offset{.37,.45,.17};
            const auto root=pair.outlet(pole);
            hit=contact(root-pair.axis*12.2,root,.9)||hit;
            hit=contact(root,root+pair.axis*2.09,pair.ways==2?1.13:1.44)||hit;
            trace(w,[&](V a,V z){
                clearance.pair(a,z,offset,pole,[&](V p,V q){
                    if(first){connection(p,w.points[0]+offset*pole,.001);first=false;}
                    hit=contact(p,q,.39)||hit;
                });
            });
            totals.mainHits+=hit;
        }
    }
    assert(paid==b.purchasedWireLength());
    totals.withHits+=any;
}
void checkExtension(){
    // Same 1 + 1 rail as RoofHookTests. The old module keeps both hooks
    // on each rail. Only the new neighbour uses a single hook per rail.
    Build b;
    b.site=Site::Tile;
    b.count=1;
    retrofit::appendSlot(b,1);
    b.pose[1].up+=(b.center(0).x-b.center(1).x)/std::cos(b.pitch()*rad);
    b.pose[1].across+=b.across(0)+b.panelGap(0)+b.panelWidth(0)-b.across(1);
    assert(b.neighbor(0,1)==1);
    Upgrade history;
    UpgradeOffer order;
    order.panel=0; order.panels=1; order.quantity=1; order.site=Site::Tile;
    routing::HookBatches preview;
    preview.installed[0]=retrofit::hookBatch(history,0,order.panels);
    history.history.push_back(order);
    routing::HookBatches installed;
    for(int i=0;i<b.count;++i)installed.installed[i]=retrofit::hookBatch(history,i,b.count);
    const routing::JacketClearance clearance(b,installed);
    assert(clearance.same(routing::JacketClearance(b,preview)));
    assert(!clearance.same(routing::JacketClearance(b)));
    const auto solids=fixtures(b,&history);
    int elbows[2]{};
    for(const auto& f:solids)if(f.id==6){
        ++elbows[f.panel];
        // A manual transverse run through the folded elbow must detour
        // even when a rail hides its stem from a point-clearance check.
        const V left=f.origin-f.v*10.,right=f.origin+f.v*10.;
        assert(touch(left,right,.63,solids));
        // Anchor outside the rail envelope. The bends beneath the rail
        // are allowed to drop but must join both adjacent spans exactly.
        const V a=left-f.u*20.,z=right+f.u*20.;
        V end=a;
        auto check=[&](V p,V q){
            assert((end-p).size()<.001);
            assert(!touch(p,q,.63,solids));
            end=q;
        };
        clearance.span(a,left,check);
        clearance.span(left,right,check);
        clearance.span(right,z,check);
        assert((end-z).size()<.001);
    }
    assert(elbows[0]==4 && elbows[1]==2);
    Totals t;
    examine(t,b,&history);
    t.report(int(Site::Tile),3);
    assert(t.accepted==1 && t.withHits==0);

    // At 25 degrees the retained hook's sliding arm reaches beyond its
    // stem and crosses the descent from the old module's cable clip.
    Build three{Site::Tile,0,2,3};
    three.roofAngle=25;
    three.resetPose();
    assert(three.placeUnit(Face::EG));
    history.history.back().quantity=2;
    Totals arms;
    for(bool reverse:{false,true}){
        for(int i=0;i<three.count;++i)three.lines[i].reverse=reverse;
        examine(arms,three,&history);
    }
    arms.report(int(Site::Tile),4);
    assert(arms.accepted==2 && arms.withHits==0);
}
void checkTileJunction(){
    Totals t;
    auto check=[&](const Build& b,const Upgrade* history){
        const auto paid=b.purchasedWireLength();
        const auto solids=fixtures(b,history);
        const auto original=routing::branchBody(b,0);
        // The surveyed positive pigtail crosses the stem of panel 2.
        const auto root=original.outlet(1);
        assert(touch(root-original.axis*12.2,root,.9,solids)==1+5);
        routing::HookBatches batches;
        if(history)for(int i=0;i<b.count;++i)batches.installed[i]=retrofit::hookBatch(*history,i,b.count);
        const auto drawn=routing::branchPair(b,0,routing::JacketClearance(b,batches));
        const auto picked=routing::branchPair(b,0);
        assert((drawn.center-original.center).size()>.001);
        assert((drawn.view().eye-picked.view().eye).size()<.001);
        assert((drawn.view().aim-picked.view().aim).size()<.001);
        for(int slot:{0,4})for(double gap:{0.,drawn.travel}){
            for(int pole:{-1,1})
                assert((drawn.inlet(slot,pole,gap)-picked.inlet(slot,pole,gap)).size()<.001);
            assert((drawn.inlet(slot,0,gap)-routing::branchPoint(b,slot,gap)).size()<.001);
        }
        examine(t,b,history);
        assert(b.purchasedWireLength()==paid);
        assert((b.trunk(0).points[0]-original.center).size()<.001);
    };
    Build b{Site::Tile,1,2,5};
    b.roofAngle=40;
    b.resetPose();
    assert(b.placeUnit(Face::EG));
    for(int i=0;i<5;++i){b.lines[i].port=i;b.pose[i].across=2.5;}
    check(b,nullptr);
    Build next{Site::Tile,1,2,4};
    next.roofAngle=40;
    next.resetPose();
    assert(next.placeUnit(Face::EG));
    for(int i=0;i<4;++i)next.pose[i].across=-55.3;
    assert(retrofit::placePanel(next,Site::Tile));
    Upgrade history;
    UpgradeOffer order;
    order.panel=1;order.panels=4;order.quantity=1;order.site=Site::Tile;
    history.history.push_back(order);
    check(next,&history);
    t.report(int(Site::Tile),5);
    assert(t.accepted==2 && !t.withHits);

    // Swapping ports across two rows puts some splitter tails on the
    // rail ramp. Keep glands connected without moving a clear housing.
    Game g;
    auto& array=g.cfg;
    array.assignJob(int(Site::Tile));
    array.panel=0;array.unit=4;array.count=11;
    array.configureStations();
    g.plan(true);
    assert(array.placeUnit(Face::EG));
    array.optimize(false);
    Totals swaps;
    for(int by:{2,3,6,7,10}){
        auto changed=array;
        changed.switchPort(0,by);
        examine(swaps,changed);
    }
    swaps.report(int(Site::Tile),6);
    assert(swaps.accepted==5 && !swaps.withHits);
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
// Upgrade regression matrix from the 1.008 tile survey. Keep unchanged
// destinations too, since they exercise the original seating geometry.
int manualTilePorts(){
    Totals totals;
    for(int count=9;count<=12;++count){
        Game game;
        auto& base=game.cfg;
        base.assignJob(int(Site::Tile));
        base.panel=0;
        base.count=count;
        base.unit=4;
        base.configureStations();
        game.plan(true);
        assert(base.placeUnit(Face::EG));
        base.optimize(false);
        for(int panel=0;panel<count;++panel)for(int by=0;by<count;++by){
            auto b=base;
            b.switchPort(panel,by);
            assert(b.layoutOK() && b.unitOK() && quote(b,baseBudget).valid());
            const int hits=totals.withHits;
            examine(totals,b);
            if(totals.withHits!=hits)
                std::printf("FAIL unit=4 n=%d switchPort(%d,%d)\n",count,panel,by);
        }
        totals.report(int(Site::Tile),count);
        std::fflush(stdout);
    }
    return totals.tried!=446 || totals.accepted!=446 || totals.withHits || totals.gaps || totals.missing;
}

int main(int argc,char** argv){
    if(argc==2 && std::string_view(argv[1])=="--manual-446") return manualTilePorts();
    checkSpacing();
    checkExtension();
    checkTileJunction();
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
            t.report(int(s),i);
        }
    }
    assert(accepted>=338);
    Totals tile{};
    for(int count:{2,8,40})for(int angle:{20,25,30,35,40,45})
        for(int panel:{0,1,2})for(bool reverse:{false,true}){
            Build b{Site::Tile,panel,count==2?0:count==8?8:20,count};
            b.roofAngle=angle;
            b.resetPose();
            assert(b.placeUnit(Face::EG));
            for(int i=0;i<b.count;++i)b.lines[i].reverse=reverse;
            examine(tile,b);
        }
    tile.report(int(Site::Tile),2);
    assert(tile.accepted==108);
    failed+=tile.withHits;
    for(Site s:{Site::Garden,Site::Flat}){
        Totals turns{};
        Build b{s,0,0,2};
        b.resetPose();
        assert(b.placeUnit(Face::EG));
        b.move(0,0.,-80.);
        for(int yaw=0;yaw<24;++yaw){
            for(int t=0;t<4;++t){
                // Place a real user waypoint under each shoe or block.
                auto m=b;
                const auto p=t<2?m.foot(0,t?1:-1,1):m.ballastBlock(0,t);
                assert(m.insertBend(1,{b.panelFace(0),p.x,p.y})==0);
                examine(turns,m);
                assert(m.lines[1].via[0].u==p.x && m.lines[1].via[0].v==p.y);
            }
            b.turn(0,1);
        }
        if(s==Site::Flat){
            Build large{s,0,20,40};
            large.resetPose();
            assert(large.placeUnit(Face::EG));
            examine(turns,large);
        }
        turns.report(int(s),2);
        assert(turns.accepted==(s==Site::Flat?97:96));
        failed+=turns.withHits;
    }
    // Free play closes the side gap between parallel racks, so each rack
    // has a neighbour's stones under its own low rim. No jacket may reach
    // the laminate there, with the inverter on the ground or on the wall.
    Totals compact{};
    for(int unit:{0,1,2,4,6,17})for(int count:{2,3,4})for(Face face:{Face::EG,Face::Facade}){
        Build b{Site::Flat,0,unit,count};
        b.compactRows=true;
        b.resetPose();
        if(b.unit!=unit || b.count!=count || !b.placeUnit(face))continue;
        for(int i=1;i<b.count;++i)assert(b.across(i)-b.across(i-1)<b.panelWidth(i)+3.);
        examine(compact,b);
    }
    compact.report(int(Site::Flat),3);
    assert(compact.accepted>=12);
    failed+=compact.withHits+compact.gaps;
    return failed?1:0;
}
