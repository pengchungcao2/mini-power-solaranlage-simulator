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

// Resolve the manufactured parts in their actual local axes once per loom.
// Split a span only at the edges of obstacles it encounters. A continuous
// height envelope gives adjacent spans the same point at a shared bend.
class JacketClearance {
    struct Support {
        V origin,u,v,normal;
        double x,y;
        bool stone,hook=false;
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
                   clip(a.z,d.z,stone?6.5:12.);
        }
    };
    Support parts[6*capacity];
    int count=0;
public:
    JacketClearance()=default;
    bool same(const JacketClearance& other) const {
        if(count!=other.count)return false;
        auto eq=[](V a,V b){ return a.x==b.x && a.y==b.y && a.z==b.z; };
        for(int i=0;i<count;++i){
            const auto& a=parts[i]; const auto& b=other.parts[i];
            if(a.stone!=b.stone || a.hook!=b.hook || a.x!=b.x || a.y!=b.y ||
               !eq(a.origin,b.origin) || !eq(a.u,b.u) || !eq(a.v,b.v) || !eq(a.normal,b.normal))return false;
        }
        return true;
    }
    explicit JacketClearance(const Build& b) {
        for(int i=0;i<b.count && i<capacity;++i){
            if(b.panelBallast(i)){
                for(int j=0;j<4;++j)
                    parts[count++]={b.ballastBlock(i,j),b.run(i),b.sideAxis(i),{0.,0.,1.},13.75,11.50,true};
            }else if(b.panelSite(i)==Site::Tile){
                const double left=b.neighbor(i,-1)<0?4.:1.1,right=b.neighbor(i,1)<0?4.:1.1;
                for(double side:{-1.,1.}){
                    const double row=side*.25*b.panelHeight(i);
                    parts[count++]={b.local(i,row,(right-left)*.5,-3.65),
                        b.upAxis(i),b.sideAxis(i),b.normal(i),2.05,(b.panelWidth(i)+left+right)*.5,false};
                    for(int sign:{-1,1}){
                        if(sign>0 && b.rowSize(i)>1)continue;
                        parts[count++]={b.local(i,row,b.hookPosition(i,sign),-11.2),
                            b.upAxis(i),b.sideAxis(i),b.normal(i),5.7,1.7,false,true};
                    }
                }
            }
        }
    }
    bool clear(V a,V b,double margin) const {
        for(int i=0;i<count;++i){
            const auto& r=parts[i];
            const V p=r.local(a);
            double lo=0.,hi=1.;
            if(r.interval(p,r.local(b)-p,margin,lo,hi))return false;
        }
        return true;
    }
    // Detour the common centre once before splitting. Clamping both
    // conductors to the same height over a stone would flatten the pair.
    template<class Emit> void pair(V a,V b,V offset,int pole,Emit emit) const {
        span(a,b,[&](V from,V to){pairSpan(from,to,offset,pole,emit);});
    }
    template<class Emit> void span(V a,V b,Emit emit) const {
        double cuts[2+24*capacity];
        int indices[6*capacity],n=0,k=0;
        const V delta=b-a;
        for(int i=0;i<count;++i){
            const auto& r=parts[i];
            const V p=r.local(a),d=r.local(b)-p;
            double lo=0.,hi=1.;
            if(!r.interval(p,d,9.,lo,hi))continue;
            indices[n++]=i;
            cuts[k++]=lo; cuts[k++]=hi;
            if(r.interval(p,d,1.3,lo,hi)){
                cuts[k++]=lo; cuts[k++]=hi;
            }
        }
        if(!n){emit(a,b);return;}
        auto adjust=[&](V p){
            double best=0.;
            V result=p;
            for(int j=0;j<n;++j){
                const auto& r=parts[indices[j]];
                if(r.hook)continue;
                const V q=r.local(p);
                const double margin=std::max(std::abs(q.x)-r.x,std::abs(q.y)-r.y);
                const double fade=std::clamp((9.-margin)/7.7,0.,1.);
                // Go above a stone and below a tiled-roof rail. Preserve a
                // little of the incoming height difference between jackets.
                if(r.stone?(q.z < -6.5 || q.z>=6.5):(q.z<=-9. || q.z>5.))continue;
                // Lower the fan together instead of flattening every lane
                // against the same face. Blend out near the tiles (z -11.15).
                const double drop=3.3*std::clamp((q.z+9.)/2.3,0.,1.);
                const double lift=fade*(r.stone?std::max(0.,6.0-.82*q.z):std::min(-drop,-2.53-q.z));
                if(std::abs(lift)>best){best=std::abs(lift);result=p+r.normal*lift;}
            }
            // Pass through the gap between the lowered rail and the
            // horizontal flange. A shifted panel can put it under a bend.
            for(int j=0;j<n;++j){
                const auto& r=parts[indices[j]];
                if(!r.hook)continue;
                const V q=r.local(result);
                if(q.z>=4.7 || q.z< -3.)continue;
                const double margin=std::max(std::abs(q.x)-r.x,std::abs(q.y)-r.y);
                const double fade=std::clamp((9.-margin)/7.7,0.,1.);
                // Move the entire bundle together, clear of the 0.62 cm flange.
                result=result+r.normal*(std::min(1.08,4.7-q.z)*fade);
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
