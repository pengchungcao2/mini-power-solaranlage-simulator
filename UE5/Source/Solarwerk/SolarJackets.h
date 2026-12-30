#pragma once
// Included after the layout has defined Build and its fixture coordinates.

namespace solar::routing {
// Short strain reliefs retain their original anchors. On the straight span
// project the pair into its normal plane. A constant world offset collapses
// the two conductors into one when a custom bend follows that diagonal.
template<class Emit>
void pairSpan(V a,V b,V offset,int pole,Emit emit) {
    const V delta=b-a;
    const double length=delta.size();
    if(length<.001)return;
    const V axis=delta*(1./length);
    V lateral=offset-axis*offset.dot(axis);
    const V start=a+offset*pole,end=b+offset*pole;
    if(lateral.size()>=.49 || length<1.6){emit(start,end);return;}
    if(lateral.size()<.01){
        const V reference=std::abs(axis.y)<.8?V{0.,1.,0.}:V{1.,0.,0.};
        lateral=reference-axis*reference.dot(axis);
    }
    const V spacing=lateral*(offset.size()*pole/lateral.size());
    const V ramp=axis*std::min(2.5,length*.32);
    const V first=a+ramp+spacing,last=b-ramp+spacing;
    emit(start,first);
    emit(first,last);
    emit(last,end);
}

// A draft may already include the next order. Only installed hooks have
// a recorded batch end. New modules share the complete preview row.
struct HookBatches {
    int installed[energy::maxPanels]{};
    int end(int panel,int count) const { return installed[panel]?installed[panel]:count; }
};

// Resolve the manufactured parts in their actual local axes once per loom.
// Split a span only at the edges of obstacles it encounters. A continuous
// height envelope gives adjacent spans the same point at a shared bend.
class JacketClearance {
    struct Support {
        V origin,u,v,normal;
        double x,y;
        bool stone,apron=false,rear=false;
        V local(V p) const {
            const V d=p-origin;
            return {d.dot(u),d.dot(v),d.dot(normal)};
        }
        bool interval(V a,V d,double pad,double& first,double& last) const {
            auto clip=[&](double p,double step,double extent){
                if(std::abs(step)<1.e-7)return std::abs(p)<=extent;
                double start=(-extent-p)/step,end=(extent-p)/step;
                if(start>end)std::swap(start,end);
                first=std::max(first,start);
                last=std::min(last,end);
                return first<=last;
            };
            return clip(a.x,d.x,x+pad) && clip(a.y,d.y,y+pad) &&
                   clip(a.z,d.z,stone?16.:12.);
        }
    };
    // Coordinates of the public-side face of the unrolled facade.
    // Deflect only the display jacket. Its anchors, bends and paid length
    // are kept in the same unfolded coordinates as older orders.
    double facadeX=0.,leftBox=-277.,rightBox=279.;
    template<class Emit> void facadeSpan(V a,V b,Emit emit) const {
        const auto d=b-a;
        double cuts[18]={1.};
        int k=1;
        auto cut=[&](double value,double origin,double delta){
            if(std::abs(delta)<1.e-7)return;
            const double t=(value-origin)/delta;
            if(t>0. && t<1.)cuts[k++]=t;
        };
        // At the two flower boxes, drop below the lower L brackets
        // (z=328.5) before crossing their legs at y=centre +/- 53.
        for(double y:{leftBox,rightBox})
            for(double offset:{-76.,-61.,61.,76.})cut(y+offset,a.y,d.y);
        for(double z:{269.,279.,298.,300.,308.,337.,354.,379.})cut(z,a.z,d.z);
        std::sort(cuts,cuts+k);
        auto fit=[this](V point){
            const auto ease=[](double t){return std::clamp(t,0.,1.);};
            const double side=std::min(std::abs(point.y-leftBox),std::abs(point.y-rightBox));
            const double apron=std::min(ease((point.z-300.)/37.),ease((379.-point.z)/25.));
            point.z-=29.*std::min(apron,ease((76.-side)/15.));
            // Belt course on both the rendered and half-timbered facade.
            const double belt=std::min(ease((point.z-269.)/10.),ease((308.-point.z)/10.));
            point.x-=8.*belt;
            return point;
        };
        auto prev=fit(a);
        for(int j=0;j<k;++j){
            const auto next=fit(a+d*cuts[j]);
            if((next-prev).size()>.00001)emit(prev,next);
            prev=next;
        }
    }
    // The thin steel uprights cannot be cleared with a vertical lift.
    // Clip the span against each upright in its own rack frame. A manual
    // bend entirely inside a foot uses the same edge from either direction.
    struct Foot {
        V origin,u,v,n;
        double x,y,arm=0.;
        V local(V p) const {
            auto d=p-origin;
            return {d.dot(u)/x,d.dot(v)/y,d.dot(n)};
        }
        bool clip(V a,V d,double& first,double& last) const {
            auto slab=[&](double p,double step){
                if(std::abs(step)<1.e-7)return std::abs(p)<=1.;
                double start=(-1.-p)/step,end=(1.-p)/step;
                if(start>end)std::swap(start,end);
                first=std::max(first,start);
                last=std::min(last,end);
                return first<last;
            };
            return slab(a.x,d.x) && slab(a.y,d.y);
        }
        // Perimeter distance from the lower left corner, in half-edges.
        static double edge(V p){
            if(std::abs(p.x)>std::abs(p.y))return p.x>0.?3.+p.y:7.-p.y;
            return p.y>0.?5.-p.x:1.+p.x;
        }
        V point(double s,double z) const {
            if(s<0.)s+=8.;
            if(s>=8.)s-=8.;
            const double du=std::clamp(2.-std::abs(s-3.),-1.,1.);
            const double dv=std::clamp(2.-std::abs(s-5.),-1.,1.);
            return origin+u*(du*x)+v*(dv*y)+n*z;
        }
    };
    // Up to four stones, one rim, four supports and two cable clips per panel.
    static constexpr int maxParts=5*energy::maxPanels,maxFeet=4*energy::maxPanels;
    Support parts[maxParts];
    Foot feet[maxFeet];
    struct Seat { V clip,u,v,n; };
    Seat seats[2*energy::maxPanels];
    int count=0,footCount=0,seatCount=0;
    bool ballast=false;
public:
    JacketClearance()=default;
    bool same(const JacketClearance& other) const {
        if(count!=other.count || footCount!=other.footCount || seatCount!=other.seatCount ||
           facadeX!=other.facadeX || leftBox!=other.leftBox || rightBox!=other.rightBox)return false;
        auto eq=[](V a,V b){ return a.x==b.x && a.y==b.y && a.z==b.z; };
        for(int i=0;i<count;++i){
            const auto& a=parts[i]; const auto& b=other.parts[i];
            if(a.stone!=b.stone || a.apron!=b.apron || a.rear!=b.rear || a.x!=b.x || a.y!=b.y ||
               !eq(a.origin,b.origin) || !eq(a.u,b.u) || !eq(a.v,b.v) || !eq(a.normal,b.normal))return false;
        }
        for(int i=0;i<footCount;++i)if(!eq(feet[i].origin,other.feet[i].origin))return false;
        for(int i=0;i<seatCount;++i)if(!eq(seats[i].clip,other.seats[i].clip))return false;
        return true;
    }
    explicit JacketClearance(const Build& b,const HookBatches& batches={}) {
        if(b.upperFloor()){
            const auto h=b.house();
            facadeX=h.front-3.;
            leftBox=h.leftBay();
            rightBox=h.rightBay();
        }
        for(int i=0;i<b.count && i<energy::maxPanels;++i){
            if(b.panelBallast(i)){
                ballast=true;
                const auto u=b.run(i),v=b.sideAxis(i);
                for(int j=0;j<4;++j){
                    const auto block=b.ballastBlock(i,j);
                    parts[count++]={block,u,v,{0.,0.,1.},13.75,11.50,true,false,j>=2};
                    // The front stone is 29 cm and the rear one 20 cm inboard
                    // of its shoe. Cover the angled strip and rear stop,
                    // leaving the heel clip free.
                    const double side=j<2?-1.:1.;
                    feet[footCount++]={block+u*(side*(j<2?32.:24.2)),u,v,{0.,0.,1.},j<2?4.7:5.9,5.5};
                }
                // Centre of the 34 cm low-edge strip, 8 cm above deck.
                const V centre=b.center(i);
                auto at=centre-u*(b.panelHalfRun(i)-17.);
                at.z=b.foot(i,-1,1).z+6.8;
                parts[count++]={at,u,v,{0.,0.,1.},17.,.5*b.panelWidth(i),false,true};
            }else if(b.panelSite(i)==Site::Tile){
                const double left=b.neighbor(i,-1)<0?4.:1.1,right=b.neighbor(i,1)<0?4.:1.1;
                const int before=batches.end(i,b.count);
                const bool shared=b.sharedHooks(i,before);
                for(int sign:{-1,1})
                    seats[seatCount++]={b.cableSeat(i,sign),b.upAxis(i),b.sideAxis(i),b.normal(i)};
                for(double side:{-1.,1.}){
                    const double row=side*.25*b.panelHeight(i);
                    parts[count++]={b.local(i,row,(right-left)*.5,-3.65),
                        b.upAxis(i),b.sideAxis(i),b.normal(i),2.05,(b.panelWidth(i)+left+right)*.5,false};
                    for(int sign:{-1,1}){
                        if(sign>0 && shared)continue;
                        // The folded elbow extends 6.5 cm downslope from
                        // the stem, which follows the seam of the clay pan.
                        const auto seat=roofhook::locate(b,i,row,b.hookPosition(i,sign,before));
                        feet[footCount++]={b.local(i,seat.seam-3.25,seat.trough,-roofhook::railPlane),
                            b.upAxis(i),b.sideAxis(i),b.normal(i),4.8,3.,row+4.1-(seat.seam-3.25)};
                    }
                }
            }
        }
    }
    bool hasBallast() const { return ballast; }
    bool hasTileClips() const { return seatCount>0; }
    // The click target and the camera only have the layout, while the
    // installed loom also has the order history. Reserve every possible
    // seat of a retained hook so all three choose the same rigid fitting.
    static bool freeTileSeat(const Build& b,V p,V axis) {
        for(int i=0;i<b.count;++i){
            if(b.panelSite(i)!=Site::Tile)continue;
            const V d=p-b.center(i);
            if(std::abs(d.y)>.5*b.panelWidth(i)+22.)continue;
            const auto up=b.upAxis(i);
            const double x=d.dot(up),direction=axis.dot(up);
            for(double sign:{-1.,1.}){
                const double row=sign*.25*b.panelHeight(i);
                // The rigid body fits below a rail, but its flexible ends
                // must meet the glands outside the rail's 9 cm cable ramp.
                // Inlet tails travel from 13.47 to 18.11 cm along the axis.
                if(std::abs(x-row-13.7*direction)<11.1 ||
                   std::abs(x-row+15.79*direction)<13.45)return false;
                // Same 20 x 11 cm half-extents as junction(), plus the
                // folded elbow's 4.8 x 3 cm keep-out on the cable plane.
                if(std::abs(d.y)>.5*b.panelWidth(i)+14.)continue;
                const auto seam=roofhook::locate(b,i,row,0.).seam;
                if(std::abs(x-(seam-3.25))>24.8)continue;
                for(int end=i+1;end<=b.count;++end){
                    auto blocked=[&](int side){
                        const auto seat=roofhook::locate(b,i,row,b.hookPosition(i,side,end));
                        return std::abs(d.y-seat.trough)<=14.;
                    };
                    if(blocked(-1) || (!b.sharedHooks(i,end) && blocked(1)))return false;
                }
            }
        }
        return true;
    }
    bool freeSeat(V p,V turn) const {
        // The inlet tails end up to 18 cm from the centre along the body
        // and 8 cm to either side. Keep them out of the bypass around a
        // rack upright, where the drawn jacket would stop short of its plug.
        const V reach=turn-p;
        const double length=reach.size();
        if(length>1.e-6)
            for(int i=0;i<footCount;++i){
                const auto& f=feet[i];
                if(f.n.z!=1. || std::abs(p.z-f.origin.z)>16.)continue;
                const V axis=reach*(1./length);
                V d=f.origin-p;
                d.z=0.;
                const double along=d.dot(axis);
                const double keep=std::max(f.x,f.y);
                if(std::abs(along)<21.+keep && (d-axis*along).size()<11.+keep)return false;
            }
        for(int i=0;i<count;++i){
            const auto& r=parts[i];
            if(std::abs(p.z-r.origin.z)>6.5)continue;
            if(r.apron){
                auto q=r.local(turn);
                if(std::abs(q.x+r.x)<6. && std::abs(q.y)<r.y+10.)return false;
            }
            if(!r.stone)continue;
            const auto q=r.local(p);
            auto extent=[](V d){return 9.+19.*std::abs(d.x)+9.*std::abs(d.y);};
            // Allow 19 x 9 cm for the open plugs, the jacket ramps at
            // the stone and the folded heel beyond the rear ramp.
            if(std::abs(q.x)<r.x+8.+extent(r.u) && std::abs(q.y)<r.y+extent(r.v))return false;
        }
        return true;
    }
    bool clear(V a,V b,double margin) const {
        for(int i=0;i<count;++i){
            const auto& r=parts[i];
            const V p=r.local(a);
            double lo=0.,hi=1.;
            if(r.interval(p,r.local(b)-p,margin,lo,hi))return false;
        }
        // The narrow stems may be a whole tile away from a rail. A
        // fixed metal tie must not straddle one of their bypasses.
        for(int i=0;i<footCount;++i){
            auto f=feet[i];
            f.x+=margin;f.y+=margin;
            const auto start=f.local(a),end=f.local(b);
            if(std::min(start.z,end.z)>16. || std::max(start.z,end.z)<-6.)continue;
            double lo=0.,hi=1.;
            if(f.clip(start,end-start,lo,hi))return false;
        }
        return true;
    }
    // Detour the common centre once before splitting. Clamping both
    // conductors to the same height over a stone would flatten the pair.
    template<class Emit> void pair(V a,V b,V offset,int pole,Emit emit) const {
        span(a,b,[&](V from,V to){pairSpan(from,to,offset,pole,emit);});
    }
    template<class Emit> void span(V a,V b,Emit emit) const {
        // The surveyed strip already crosses the clear lane below a
        // flower box. A second deflection bends that level span into a V.
        if(facadeX && !(std::min(a.z,b.z)>=308. && std::max(a.z,b.z)<=324.) &&
           std::abs(a.x-facadeX)<.01 && std::abs(b.x-facadeX)<.01 &&
           std::max(a.z,b.z)>269. && std::min(a.z,b.z)<379.){
            facadeSpan(a,b,emit);
            return;
        }
        // Match the fixed cable clip on the lower tile rail. Leave the
        // free side of the bracket before descending to the cable plane.
        for(int i=0;i<seatCount;++i){
            const auto& seat=seats[i];
            if((seat.clip-b).dot(seat.clip-b)<1.e-7){emit(a,b);return;}
            if((seat.clip-a).dot(seat.clip-a)>1.e-7)continue;
            const auto rim=a+seat.u*9.;
            const auto bottom=rim-seat.n*(roofhook::railPlane-3.44-3.);
            auto low=bottom;
            for(int j=0;j<footCount;++j){
                const auto& f=feet[j];
                if(f.n.z==1.)continue;
                const auto local=f.local(bottom);
                // The vertical drop also crosses the sliding arm, which
                // can reach well beyond the elbow to the rail bolt.
                const double x=local.x*f.x;
                if(x>=std::min(-f.x,f.arm-2.) && x<=std::max(f.x,f.arm+2.) && std::abs(local.y)<=1.)
                    low=low+seat.v*((local.y<0.?-1.:1.)-local.y)*f.y;
            }
            const auto top=rim+(low-bottom);
            emit(a,top);emit(top,low);a=low;
            break;
        }
        struct Crossing {int id; double start,end;};
        Crossing hits[maxFeet];
        int size=0;
        const auto delta=b-a;
        for(int i=0;i<footCount;++i){
            const auto& f=feet[i];
            const auto start=f.local(a),end=f.local(b);
            if(f.n.z==1.){
                if(std::min(start.z,end.z)>16. || std::max(start.z,end.z)<-5.34)continue;
            // A high branch can still descend 3.3 cm on the rail ramp
            // in shape() and cross the upper fold of the roof hook.
            }else if(std::min(start.z,end.z)>9.+3.3 || std::max(start.z,end.z)<0.)continue;
            double lo=0.,hi=1.;
            if(!f.clip(start,end-start,lo,hi))continue;
            hits[size++]={i,lo,hi};
        }
        if(size==0){ shape(a,b,emit); return; }
        std::sort(hits,hits+size,[](Crossing p,Crossing q){return p.start<q.start;});
        V previous=a;
        for(int i=0;i<size;++i){
            const auto hit=hits[i];
            const auto& f=feet[hit.id];
            const V from=a+delta*hit.start,to=a+delta*hit.end;
            const auto left=f.local(from),right=f.local(to);
            double s=f.edge(left),t=f.edge(right);
            if(t-s>4.)t-=8.;
            if(t-s< -4.)t+=8.;
            auto emitTo=[&](V end){
                if((previous-end).dot(previous-end)>1.e-9)shape(previous,end,emit);
                previous=end;
            };
            const auto first=f.point(s,left.z);
            if(hit.start>0.)emitTo(first);
            else previous=first;
            const double step=t>s?2.:-2.;
            for(double c=(std::floor(s/step)+1.)*step;(t-c)*step>0.;c+=step)
                emitTo(f.point(c,left.z+(right.z-left.z)*(c-s)/(t-s)));
            emitTo(f.point(t,right.z));
        }
        if(hits[size-1].end<1.)shape(previous,b,emit);
    }
private:
    template<class Emit> void shape(V a,V b,Emit emit) const {
        double cuts[2+4*maxParts+6*energy::maxPanels];
        int indices[maxParts],n=0,k=0;
        const V delta=b-a;
        for(int i=0;i<count;++i){
            const auto& r=parts[i];
            const V samplePoint=r.local(a),localDelta=r.local(b)-samplePoint;
            double lo=0.,hi=1.;
            if(!r.interval(samplePoint,localDelta,9.,lo,hi))continue;
            indices[n++]=i;
            cuts[k++]=lo; cuts[k++]=hi;
            if(!r.stone && !r.apron && std::abs(localDelta.x)>1.e-7){
                // The upper sliding pad reaches 4.1 + 1.6 cm past the
                // rail centre. Finish the drop before its exposed lip.
                const double t=(6.8-samplePoint.x)/localDelta.x;
                if(t>lo && t<hi)cuts[k++]=t;
            }
            if(r.rear && std::abs(localDelta.x)>1.e-7){
                const double t=(r.x+2.8-samplePoint.x)/localDelta.x;
                if(t>lo && t<hi)cuts[k++]=t;
            }
            if(r.apron && std::abs(localDelta.x)>1.e-7){
                // Tilted rim and the inner edge of its return flange.
                for(double d:{0.,4.8}){
                    const double t=(d-r.x-samplePoint.x)/localDelta.x;
                    if(t>lo && t<hi)cuts[k++]=t;
                }
            }
            if(r.apron && std::abs(localDelta.y)>1.e-7){
                for(double d:{4.8-r.y,r.y-4.8}){
                    const double t=(d-samplePoint.y)/localDelta.y;
                    if(t>lo && t<hi)cuts[k++]=t;
                }
            }
            if(r.interval(samplePoint,localDelta,1.3,lo,hi)){
                cuts[k++]=lo; cuts[k++]=hi;
            }
        }
        if(!n){emit(a,b);return;}
        auto adjust=[&](V samplePoint){
            double best=0.;
            V result=samplePoint;
            for(int j=0;j<n;++j){
                const auto& r=parts[indices[j]];
                if(r.apron)continue;
                const V q=r.local(samplePoint);
                const double margin=std::max(std::abs(q.x)-r.x,std::abs(q.y)-r.y);
                double fade=std::clamp((9.-margin)/7.7,0.,1.);
                if(!r.stone && q.x>0.)
                    fade=std::clamp(std::min((r.x+9.-q.x)/(r.x+9.-6.8),(r.y+9.-std::abs(q.y))/7.7),0.,1.);
                // The fixed transverse lead sits just 2.9 cm beyond the
                // rear block. Return to its collar before the rail starts.
                if(r.rear)fade=std::min(fade,std::clamp((r.x+2.8-q.x)/1.5,0.,1.));
                // Go above a stone and below a tiled-roof rail. Preserve a
                // little of the incoming height difference between jackets.
                if(r.stone?(q.z < -6.5 || q.z>=6.5):(q.z<=-9. || q.z>5.))continue;
                // Lower the fan together instead of flattening every lane
                // against the same face. Blend out near the tiles (z -11.15).
                const double drop=3.3*std::clamp((q.z+9.)/2.3,0.,1.);
                const double lift=fade*(r.stone?std::max(0.,6.0-.82*q.z):std::min(-drop,-2.53-q.z));
                if(std::abs(lift)>best){best=std::abs(lift);result=samplePoint+r.normal*lift;}
            }
            // Only 5 cm remain under the low rim. Follow the 20 degree
            // slope, then use the recess inside the return flange to pass
            // over the stones. Fan the high lanes sideways as they descend.
            for(int j=0;j<n;++j){
                const auto& r=parts[indices[j]];
                if(!r.apron)continue;
                const auto p=r.local(result);
                if(p.z>12. || p.z< -8.)continue;
                const double d=p.x+r.x;
                const double margin=std::max(std::abs(p.x)-r.x,std::abs(p.y)-r.y);
                const double blend=std::clamp((9.-margin)/7.7,0.,1.);
                // A framed module leaves 1.4 cm for a 12.6 mm jacket between
                // the flange line and its backsheet. A flexible panel has
                // no frame: its sheet lies about as far above that line.
                // With 2.8 cm the pair came up through the flexible sheet
                // where it crossed a neighbour's stone.
                const double limit=3.42+std::max(0.,d)*.364+
                    std::clamp(std::min(r.y-std::abs(p.y)-4.8,(d-4.8)*.35),0.,1.4);
                const double drop=std::max(0.,8.+p.z-limit)*blend;
                result.z-=drop;
                result=result+r.v*(std::min(drop,9.)*std::clamp((52.-std::abs(p.y))/9.,0.,1.));
            }
            return result;
        };
        cuts[k++]=1.;
        std::sort(cuts,cuts+k);
        V start=adjust(a);
        double previous=0.;
        for(int j=0;j<k;++j){
            if(cuts[j]-previous<1.e-7)continue;
            const auto end=adjust(a+delta*cuts[j]);
            emit(start,end);start=end;previous=cuts[j];
        }
    }
};
}
