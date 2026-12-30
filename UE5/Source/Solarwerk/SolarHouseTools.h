#pragma once

#include "SolarRooms.h"
#include "SolarHouseControls.h"
#include <string>
#include <vector>

namespace solar
{
// Camera-only state, independent of the 3D orbit and edit history.
struct FloorView
{
    double zoom=1., offsetU=0., offsetV=0.;
};

// The front door faces down, so positive house X goes up the drawing.
// Coordinates are centimetres. Keep all picking, rulers and clips on the
// same transform, including the original fit at 100%.
struct FloorDrawing
{
    static constexpr float L=562.f,T=176.f,R=1075.f,D=644.f;
    static constexpr double midU=(L+R)*.5,midV=(T+D)*.5;
    double half,rear,scale,du,dv;
    float left,top;
    static double bounded(double offset,double length,double frame)
    {
        const double extra=std::max(0.,(length-frame)*.5);
        return std::clamp(offset,-extra,extra);
    }
    explicit FloorDrawing(const HouseDesign& plan,FloorView view={})
        :half(plan.half()),rear(plan.rear()),scale(view.zoom*std::min(513./plan.roomWidth,468./plan.roomDepth)),
         du(bounded(view.offsetU,scale*plan.roomWidth,R-L)),dv(bounded(view.offsetV,scale*plan.roomDepth,D-T)),
         left(float(midU+du-.5*scale*plan.roomWidth)),top(float(midV+dv-.5*scale*plan.roomDepth)) {}
    float px(double y) const { return left+float((half+y)*scale); }
    float py(double x) const { return top+float((rear-x)*scale); }
    double x(float v) const { return rear-(v-top)/scale; }
    double y(float u) const { return (u-left)/scale-half; }
    static bool inFrame(float u,float v) { return u>=L && u<=R && v>=T && v<=D; }
    bool inside(float u,float v) const
    {
        return inFrame(u,v) && u>=left && u<=px(half) && v>=top && v<=py(apartment::front);
    }
    // Zoom around the pointer and clamp at the floor boundary. When a
    // dimension still fits the page it remains centred along that axis.
    void magnify(FloorView& view,int direction,double u=midU,double v=midV) const
    {
        if(!direction) { view={}; return; }
        const double next=std::clamp(view.zoom*(direction>0?1.25:.8),1.,5.);
        const double factor=next/view.zoom;
        view={next,(midU+du-u)*factor+u-midU,(midV+dv-v)*factor+v-midV};
    }
    void pan(FloorView& view,double u,double v) const
    {
        view.offsetU=du+u; view.offsetV=dv+v;
    }
    // Intersect a drawing primitive with the plan. The surrounding rulers
    // and the properties panel are separate interactive areas.
    static bool crop(float& u,float& v,float& w,float& h,float leftEdge=L,float topEdge=T,float rightEdge=R,float bottomEdge=D)
    {
        const float right=std::min(rightEdge+7,u+w),bottom=std::min(bottomEdge+7,v+h);
        u=std::max(leftEdge-7,u); v=std::max(topEdge-7,v);
        w=right-u; h=bottom-v;
        return w>.1f && h>.1f;
    }
    static bool clip(float& u,float& v,float& p,float& q,float leftEdge=L,float topEdge=T,float rightEdge=R,float bottomEdge=D)
    {
        auto visible=[&](float x1,float y1){return x1>=leftEdge && x1<=rightEdge && y1>=topEdge && y1<=bottomEdge;};
        if(visible(u,v) && visible(p,q)) return true;
        const float a=p-u,b=q-v;
        float start=0,end=1;
        auto trim=[&](float origin,float delta,float low,float high)
        {
            if(std::abs(delta)<1.e-5f) return origin>=low && origin<=high;
            const float m=(low-origin)/delta,n=(high-origin)/delta;
            start=std::max(start,std::min(m,n)); end=std::min(end,std::max(m,n));
            return end>start;
        };
        if(!trim(u,a,leftEdge,rightEdge) || !trim(v,b,topEdge,bottomEdge)) return false;
        p=u+a*end; q=v+b*end; u+=a*start; v+=b*start;
        return true;
    }
};

// Top-down live view and comparison thumbnails. The front door is at
// the bottom, as in FloorDrawing. Margins reserve the dimension line
// on all sides and never participate in picking.
struct FloorViewport
{
    double half,rear,scale;
    float L,T,R,D;
    FloorViewport(const HouseDesign& plan,float u,float v,float width,float height)
        : half(plan.half()),rear(plan.rear())
    {
        const double margin=std::min(32.,.14*std::min(width,height));
        scale=std::min((width-2.*margin)/plan.roomWidth,(height-2.*margin)/plan.roomDepth);
        L=u+.5f*(width-float(scale*plan.roomWidth));
        T=v+.5f*(height-float(scale*plan.roomDepth));
        R=px(half); D=py(apartment::front);
    }
    float px(double y) const { return L+float((half+y)*scale); }
    float py(double x) const { return T+float((rear-x)*scale); }
    double x(float v) const { return rear-(v-T)/scale; }
    double y(float u) const { return (u-L)/scale-half; }
    bool inside(float u,float v) const { return u>=L && u<=R && v>=T && v<=D; }
};

// Ruler read-outs share their hit targets with direct dimension entry.
// Coordinates refer to the centre, matching the inspector and drag handles.
struct FloorMarker
{
    bool shown=false;
    float u=0,v=0;
    double fromFront=0,fromLeft=0;
    houseui::Button horizontal{},vertical{},length{};
    FloorMarker(const FloorDrawing& map,const Partition* w,const RoomDevice* a)
    {
        if(!w && !a) return;
        const double x=w?w->x:a->x,y=w?w->y:a->y;
        u=map.px(y); v=map.py(x);
        if(!map.inside(u,v)) return;
        shown=true;
        fromFront=x-apartment::front; fromLeft=y+map.half;
        const float left=std::max(map.left,map.L),top=std::max(map.top,map.T);
        horizontal={std::clamp(u-38.f,left,map.R-76),top-30,76,22};
        vertical={left-49,std::clamp(v-11.f,top,map.D-22),44,22};
        if(!w) return;
        const float dx=w->alongX?(u>975.f?-58.f:58.f):0.f;
        const float dy=w->alongX?0.f:v<top+44.f?31.f:-31.f;
        length={std::clamp(u+dx-40.f,left,map.R-80),std::clamp(v+dy-12.f,top,map.D-24),80,24};
    }
};

// Ray picking for the 3D cutaway. Partition heights match SolarPartitions.
// Test both tabs together so a visible sofa can also be selected from Rooms.
struct FloorHit
{
    int page=0,index=-1;
    static FloorHit pick(const Build& b,Face floor,V origin,V ray,bool lowWalls)
    {
        FloorHit hit;
        if(!b.design.custom || ray.dot(ray)<1.e-12) return hit;
        double nearest=1.e8;
        for(int i=0;i<int(b.design.apps.size());++i)
        {
            const auto& a=b.design.apps[i];
            if(a.floor==floor && a.pickBody(b,origin,ray,nearest)) hit={3,i};
        }
        const V at=origin-b.surface({floor,b.house().front,0.});
        for(int i=0;i<int(b.design.walls.size());++i)
        {
            const auto& w=b.design.walls[i];
            if(w.floor!=floor) continue;
            const double height=lowWalls?(w.alongX?35.:38.):w.alongX?68.:81.;
            auto part=[&](double first,double last)
            {
                double enter=0.,leave=nearest;
                auto slab=[&](double start,double direction,double a,double z)
                {
                    if(std::abs(direction)<1.e-8) return start>=a && start<=z;
                    const double u=(a-start)/direction,v=(z-start)/direction;
                    enter=std::max(enter,std::min(u,v)); leave=std::min(leave,std::max(u,v));
                    return enter<=leave;
                };
                if(!slab(at.z,ray.z,0.,height+2.) ||
                   !slab(at.x,ray.x,w.alongX?first:w.x-w.dx(),w.alongX?last:w.x+w.dx()) ||
                   !slab(at.y,ray.y,w.alongX?w.y-w.dy():first,w.alongX?w.y+w.dy():last)) return;
                nearest=enter; hit={2,i};
            };
            if(w.door>0.)
            {
                const double centre=w.start()+w.door;
                part(w.start(),centre-Partition::opening*.5);
                part(centre+Partition::opening*.5,w.end());
            }
            else part(w.start(),w.end());
        }
        return hit;
    }
};

// One draft shared by the room editor and the equipment/cable planner.
// The in-game connection changes only on Apply, never on hover or cancel.
struct OutletPicker
{
    bool active=false,dragging=false;
    Face floor=Face::EG;
    Anchor draft{},before{};
    void begin(const Build& b)
    {
        active=!b.park();
        dragging=false;
        draft=b.outletAnchor();
        floor=b.outletFloor();
    }
    Anchor marker(const Build& b) const
    {
        if(draft.face!=Face::Auto) return draft;
        return {floor,apartment::front,std::max(-b.design.half(),b.homeOutlet({}).y)};
    }
    bool valid(const Build& b) const
    {
        return b.design.outletOK(b,draft.face,draft.u,draft.v) && b.acLeadsFit(draft);
    }
    bool changed(const Build& b) const
    {
        const auto was=b.outletAnchor();
        return draft.face!=was.face || draft.u!=was.u || draft.v!=was.v;
    }
    bool drag(const Build& b,float u,float v,bool fine)
    {
        const auto& d=b.design;
        const FloorDrawing map(d);
        const float left=map.left,top=map.top,right=map.px(d.half()),bottom=map.py(apartment::front);
        if(u<left-10 || u>right+10 || v<top-10 || v>bottom+10) return false;
        if(!dragging) before=draft;
        dragging=true;
        const auto at=[&](double value,double a,double z)
        {
            const double tolerance=fine?1.:std::max(12.,7./map.scale);
            return value<a+tolerance?a:value>z-tolerance?z:std::round(value);
        };
        draft={floor,at(map.x(v),apartment::front,d.rear()),at(map.y(u),-d.half(),d.half())};
        return true;
    }
    enum class Result { Editing, Apply, Cancel };
    Result input(const Build& b,float u,float v,bool cursor,bool click,bool held,
                 bool fine,int vertical,int across,bool cycle,bool reset,bool accept,bool cancel)
    {
        using namespace houseui;
        if(cancel) {active=dragging=false; return Result::Cancel;}
        if(dragging || click)
        {
            const bool moving=dragging;
            if((cursor && drag(b,u,v,fine)) || moving)
            {
                if(!held)
                {
                    if(!cursor || !drag(b,u,v,fine)) draft=before;
                    dragging=false;
                }
                return Result::Editing;
            }
        }
        auto tap=[&](Button button){return click && button.hit(u,v);};
        if(tap(outletCancel)) {active=false; return Result::Cancel;}
        if(reset || tap(outletReset))
        {
            floor=b.has(Face::EG)?Face::EG:Face::OG;
            draft={};
        }
        else if(cycle || tap(outletFloor(0)) || tap(outletFloor(1)))
        {
            const bool upper=cycle?floor==Face::EG:tap(outletFloor(1));
            const auto next=upper?Face::OG:Face::EG;
            if(b.has(next))
            {
                draft=marker(b);
                draft.face=floor=next;
            }
        }
        else if(vertical || across)
        {
            draft=marker(b);
            const double step=fine?1.:10.;
            draft.u=std::clamp(draft.u-step*vertical,apartment::front,b.design.rear());
            draft.v=std::clamp(draft.v+step*across,-b.design.half(),b.design.half());
        }
        else if((accept || tap(outletApply)) && valid(b))
        {
            active=false;
            return changed(b)?Result::Apply:Result::Cancel;
        }
        return Result::Editing;
    }
};

// Editor-only state. No selection, undo data or cursor state is persisted.
struct HouseTools
{
    OutletPicker outlet{};
    FloorView view{};
    FloorHit hit{};
    bool dimensions=true,showGrid=true;
    bool preview=false, technical=false, snap=true, furniture=true, drawing=false;
    int selected=-1, category=0, furniturePage=0;
    double yaw=0., zoom=1.;
    int number=-1;
    std::string digits;
    bool replaceDigits=false, numberError=false;
    bool wattsField(bool rooms) const { return !rooms && number==0; }
    // Catalogue placement, Tab and numeric entry can select an object
    // outside a magnified view. Do not disturb an already visible pick.
    void reveal(const HouseDesign& plan,int page)
    {
        if(view.zoom<=1. || selected<0 || page<2) return;
        const bool rooms=page==2;
        if(selected>=(rooms?int(plan.walls.size()):int(plan.apps.size()))) return;
        const FloorDrawing map(plan,view);
        const float u=map.px(rooms?plan.walls[selected].y:plan.apps[selected].y);
        const float v=map.py(rooms?plan.walls[selected].x:plan.apps[selected].x);
        if(!map.inside(u,v)) map.pan(view,map.midU-u,map.midV-v);
    }
    void startNumber(int field,bool rooms,const HouseDesign& plan)
    {
        number=field;
        const auto initial=[&](const auto& object,double primary,double door)
        {
            const double n=field==0?primary:field==1?object.x-apartment::front:
                field==2?object.y+plan.half():door;
            return int(std::round(n));
        };
        const int value=rooms && selected<0?(field==0?plan.roomWidth:plan.roomDepth):
            rooms?initial(plan.walls[selected],plan.walls[selected].length,plan.walls[selected].door):
            initial(plan.apps[selected],plan.apps[selected].watts,0.);
        digits=wattsField(rooms)?std::to_string(value):std::to_string(value/100)+","+
            (value%100<10?"0":"")+std::to_string(value%100);
        numberError=false;
        replaceDigits=true;
    }
    void character(char key)
    {
        if(replaceDigits) digits.clear();
        replaceDigits=numberError=false;
        if(key==',' && digits.empty()) digits="0";
        if(digits.size()<9) digits.push_back(key);
        else numberError=true;
    }
    // Decimal metres are parsed as integer centimetres, independent of the
    // Windows locale. Never truncate a third decimal or round a bad entry.
    int exactValue(bool rooms) const
    {
        if(digits.empty() || digits.size()>5) return -1;
        int value=0, places=-1;
        for(char key:digits)
        {
            if(key==',' && places<0 && !wattsField(rooms)) places=0;
            else if(key>='0' && key<='9')
            {
                value=value*10+key-'0';
                if(places>=0) ++places;
            }
            else return -1;
        }
        if(wattsField(rooms)) return value>0 && value<=maxDeviceWatts?value:-1;
        if(places==0 || places>2) return -1;
        return places<0?value*100:places==1?value*10:value;
    }
    bool writeNumber(Build& b,bool rooms)
    {
        const int value=exactValue(rooms);
        if(value<0) return false;
        auto& d=b.design;
        if(selected<0)
        {
            if(!rooms || (number!=0 && number!=1) ||
               !d.resize(b,number==0?value:d.roomWidth,number==1?value:d.roomDepth)) return false;
            b.independentRooms=true;
            return true;
        }
        if(rooms)
        {
            auto w=d.walls[selected];
            if(number==0) w.length=value;
            if(number==1) w.x=apartment::front+value;
            if(number==2) w.y=value-d.half();
            if(number==3)
            {
                if(!w.door || value<60 || value>w.length-60.) return false;
                w.door=value;
            }
            return d.setWall(b,selected,w);
        }
        auto a=d.apps[selected];
        if(number==0) a.watts=value;
        if(number==1) a.x=apartment::front+value;
        if(number==2) a.y=value-d.half();
        return d.put(b,selected,a);
    }
    struct Snapshot
    {
        Build build;
        int page, floor;
        Face face;
        int selected;
    };
    std::vector<Snapshot> past,future,roofDrag;
    bool heldStepRecorded=false; // one undo record per press, including its repeats

    template<class Editor>
    static Snapshot capture(const Build& b,const Editor& e)
    {
        return {b,e.page,e.floor,e.face,e.page==0?e.selected:e.tools.selected};
    }
    void remember(Snapshot state)
    {
        if(past.size()>=24) past.erase(past.begin());
        past.push_back(std::move(state));
        future.clear();
    }
    template<class Editor>
    bool recall(Build& b,Editor& e,bool redo)
    {
        auto& from=redo?future:past;
        if(from.empty()) return false;
        (redo?past:future).push_back(capture(b,e));
        auto& s=from.back();
        b=std::move(s.build);
        e.page=s.page; e.floor=s.floor; e.face=s.face;
        e.selected=e.page==0?s.selected:-1;
        selected=e.page>=2?s.selected:-1;
        e.dragging=e.drawing=preview=drawing=false;
        number=-1;
        grip=Grip::None;
        roofDrag.clear();
        from.pop_back();
        return true;
    }
    void cancelRoof(Build& b)
    {
        if(!roofDrag.empty()) b=std::move(roofDrag.front().build);
        roofDrag.clear();
    }
    enum class Grip { None, AddWall, MoveWall, Start, End, Door, MoveApp, AddApp };
    Grip grip=Grip::None;
    bool valid=false, moved=false, inside=false;
    double startX=0.,startY=0.;
    Partition wall{};
    RoomDevice app{};
    bool draggingWall() const { return grip>=Grip::AddWall && grip<=Grip::Door; }
    bool draggingApp() const { return grip==Grip::AddApp || grip==Grip::MoveApp; }
    bool cancel()
    {
        if(outlet.active) { outlet={}; return true; }
        if(number>=0) { number=-1; return true; }
        if(grip==Grip::None && !drawing && !preview) return false;
        if(grip==Grip::None && !drawing) preview=false;
        drawing=false;
        grip=Grip::None;
        return true;
    }
    void resetSelection()
    {
        hit={};
        number=-1;
        selected=-1;
        preview=drawing=false;
        grip=Grip::None;
    }
    int wallAt(const Build& b,Face level,double x,double y) const
    {
        const auto& walls=b.design.walls;
        // Keep the selected endpoint reachable even at shared junctions.
        auto match=[&](int i)
        {
            const auto& w=walls[i];
            return w.floor==level && std::abs(x-w.x)<=w.dx()+12. && std::abs(y-w.y)<=w.dy()+12.;
        };
        if(selected>=0 && selected<int(walls.size()) && match(selected)) return selected;
        for(int i=int(walls.size())-1;i>=0;--i) if(match(i)) return i;
        return -1;
    }
    int appAt(const Build& b,Face level,double x,double y) const
    {
        for(int i=int(b.design.apps.size())-1;i>=0;--i)
        {
            const auto& a=b.design.apps[i];
            if(a.floor==level && std::abs(x-a.x)<=a.dx() && std::abs(y-a.y)<=a.dy()) return i;
        }
        return -1;
    }
    double grid(double v) const { return snap?std::round(v/10.)*10.:std::round(v); }
    void start(const Build& b,bool rooms,Face level,float u,float v)
    {
        const FloorDrawing map(b.design,view);
        startX=map.x(v); startY=map.y(u);
        inside=valid=true;
        moved=false;
        if(rooms && drawing)
        {
            selected=-1;
            wall={level,startX,startY,0.,true,0.};
            grip=Grip::AddWall;
            valid=false;
            return;
        }
        selected=rooms?wallAt(b,level,startX,startY):appAt(b,level,startX,startY);
        if(selected<0) return;
        if(!rooms)
        {
            app=b.design.apps[selected];
            grip=Grip::MoveApp;
            return;
        }
        wall=b.design.walls[selected];
        const double pos=(wall.alongX?startX:startY)-wall.start();
        grip=pos<18.?Grip::Start:pos>wall.length-18.?Grip::End:
            wall.door>0. && std::abs(pos-wall.door)<Partition::opening*.5?Grip::Door:Grip::MoveWall;
    }
    void addApp(int kind,Face level,float u,float v)
    {
        app=RoomDevice(kind,level);
        selected=-1;
        grip=Grip::AddApp;
        startX=u; startY=v;
        moved=inside=valid=false;
    }
    // Keep the pivot when possible. An edge may require a small translation,
    // but never move into another room or silently change the requested angle.
    static void fitTurn(const Build& b,int index,RoomDevice& item)
    {
        const auto& d=b.design;
        if(apartment::fits(b,d,d.apps.data(),int(d.apps.size()),index,item)) return;
        apartment::FloorSpace space(b,d,item.floor);
        for(int i=0;i<int(d.apps.size());++i)
            if(i!=index && d.apps[i].floor==item.floor) space.add(d.apps[i]);
        auto candidate=item;
        // The catalogue places on a 10 cm grid. Allow half a grid step
        // beyond the pivot for a narrow side, still less than a partition.
        constexpr double halfStep=5.;
        if(space.place(candidate,false) && std::abs(candidate.x-item.x)<=candidate.dx()+halfStep &&
           std::abs(candidate.y-item.y)<=candidate.dy()+halfStep) item=candidate;
    }
    void drag(const Build& b,float u,float v,bool precise=false,bool rotate=false)
    {
        const FloorDrawing map(b.design,view);
        const double x=map.x(v),y=map.y(u);
        inside=map.inside(u,v);
        if(rotate && draggingApp())
        {
            app.turn=(app.turn+1)%4;
            if(grip==Grip::MoveApp) moved=true;
        }
        if(grip==Grip::AddApp) moved|=std::max(std::abs(u-startX),std::abs(v-startY))>6.;
        else moved|=std::max(std::abs(x-startX),std::abs(y-startY))>(precise?.5:4.);
        if(!moved || !inside) return;
        auto align=[&](double value){return precise?std::round(value):grid(value);};
        auto trial=b.design;
        if(draggingApp())
        {
            const auto& old=selected<0?app:b.design.apps[selected];
            if(selected>=0 && std::max(std::abs(x-startX),std::abs(y-startY))<.5)
            {
                app.x=old.x; app.y=old.y;
                if(app.turn!=old.turn) fitTurn(b,selected,app);
            }
            else
            {
                app.x=std::clamp(align(selected<0?x:x-startX+old.x),apartment::front+app.dx(),map.rear-app.dx());
                app.y=std::clamp(align(selected<0?y:y-startY+old.y),-map.half+app.dy(),map.half-app.dy());
            }
            valid=trial.put(b,selected,app);
            return;
        }
        if(!draggingWall()) return;
        if(selected>=0) wall=b.design.walls[selected];
        if(grip==Grip::AddWall) wall.alongX=std::abs(x-startX)>std::abs(y-startY);
        double& axis=wall.alongX?wall.x:wall.y;
        const double pos=align(wall.alongX?x:y);
        if(grip==Grip::Door)
            wall.door=std::clamp(align(wall.door+(wall.alongX?x-startX:y-startY)),60.,wall.length-60.);
        else if(grip==Grip::MoveWall) { wall.x=align(x-startX+wall.x); wall.y=align(y-startY+wall.y); }
        else
        {
            const bool fresh=grip==Grip::AddWall;
            const double pivot=fresh?align(wall.alongX?startX:startY):grip==Grip::Start?wall.end():wall.start();
            if(fresh) (wall.alongX?wall.y:wall.x)=align(wall.alongX?startY:startX);
            const double opening=wall.start()+wall.door;
            wall.length=std::abs(pivot-pos);
            axis=(pivot+pos)*.5;
            if(wall.door>0.) wall.door=std::max(1.,opening-wall.start());
        }
        // Keep the entire stroke in view even with snapping switched off.
        // A very long wall can otherwise project across the property panel.
        wall.length=std::min(wall.length,wall.alongX?map.rear-apartment::front:2.*map.half);
        wall.x=std::clamp(wall.x,apartment::front+wall.dx(),map.rear-wall.dx());
        wall.y=std::clamp(wall.y,-map.half+wall.dy(),map.half-wall.dy());
        if(snap && !precise && grip!=Grip::Door && wall.length>=Partition::minLength) trial.snap(b,selected,wall);
        valid=trial.setWall(b,selected,wall);
    }
    // Only the release commits. A red preview never changes the house.
    bool drop(Build& b)
    {
        const auto action=grip;
        grip=Grip::None;
        if(action==Grip::AddApp && !moved)
        {
            if(!b.design.findSpot(b,app)) return false;
        }
        else if(!moved || !inside || !valid) return false;
        if(action==Grip::AddApp || action==Grip::MoveApp)
        {
            if(!b.design.put(b,selected,app)) return false;
            if(selected<0) selected=app.furniture()?int(b.design.apps.size())-1:b.design.installed-1;
            return true;
        }
        if(!b.design.setWall(b,selected,wall)) return false;
        if(selected<0) selected=int(b.design.walls.size())-1;
        drawing=false;
        return true;
    }
};
}
