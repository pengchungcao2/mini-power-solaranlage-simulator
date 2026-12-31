// Included in the report translation unit. All lengths in the simulation
// are centimetres. The planner measures along the inclined roof, whereas
// cable lengths follow the folded 3D polyline and must not be re-projected.
constexpr const char* rust="0.655 0.226 0.113";
constexpr const char* glass="0.03 0.43 0.56";
constexpr const char* sand="0.995 0.929 0.847";
Text metres(double cm) { return num(cm*.01)+" m"; }
Text spanText(double w,double h) { return num(w*.01)+" × "+metres(h); }
struct Obstruction
{
    NoPanelZone area;
    Text kind;
    const char* shade;
    bool reserved=false;
};
std::vector<Obstruction> obstructions(const Build& b,Face f)
{
    std::vector<Obstruction> result;
    for(int k=0;k<b.zones;++k) if(b.zone[k].at.face==f)
        result.push_back({b.zone[k],"Sperrfläche",rust,true});
    auto add=[&](Anchor pos,double du,double dv,bool window)
    {
        result.push_back({{pos,du,dv},window?"Dachfenster":"Schornstein",window?glass:"0.41 0.254 0.16"});
    };
    // These built-in footprints are part of hitsRoofObject(), even on
    // older lots without user-added scenery. Do not use mesh extents.
    if(f==Face::Roof && !b.emptyLot && !b.large())
    {
        if(b.tile()) add({f,494.,524.},51.,52.,false);
        if(b.site==Site::Flat)
        {
            add({f,926.,237.},47.,53.,false);
            add({f,860.,-284.},108.,79.,true);
        }
    }
    for(int k=0;k<b.items;++k)
    {
        const auto& d=b.decor[k];
        if(d.rooftop() && d.at.face==f) add(d.at,b.depthOf(d),d.width(),d.item==Item::Skylight);
    }
    return result;
}

void northArrow(Page& p,const Build& b,double x,double y)
{
    const double a=b.headingDeg*rad;
    const PlanPoint hub{x,y},n{-std::sin(a),-std::cos(a)},side{-n.y,n.x};
    shape(p,ink,{hub+n*10.,hub-side*4.-n*4.,hub,hub+side*4.-n*4.});
    p.text(x+12,y+4,"N",9,14,ink,true);
}
struct Drawing
{
    Bounds area;
    double cosine,scale,left,top,width,height;
    explicit Drawing(const Build& b,Face f,Site site)
    {
        // Same coordinates as HouseMap. The width and length of the
        // physical roof (incl. eaves) are given separately below the map.
        area=b.zoneBounds(f);
        if(b.fence() && site==Site::Garden) area=b.limits(Face::Ground);
        cosine=std::cos(b.inclination(f)*rad);
        const double w=area.side*2.,h=(area.hi-area.lo)/cosine;
        scale=std::min(456./w,304./h);
        width=scale*w;
        height=scale*h;
        left=311.-width*.5;
        top=317.-height*.5;
    }
    double x(double v) const { return left+(v+area.side)*scale; }
    double y(double u) const { return top+(area.hi-u)*scale/cosine; }
    void frame(Page& p) const
    {
        const double right=left+width,bottom=top+height;
        p.box(left-1.,top-1.,width+2.,height+2.,slate);
        p.box(left,top,width,height,fog);
        for(double i=100.*scale;i<width-.2;i+=100.*scale) p.box(left+i,top,.4,height,edge);
        for(double i=100.*scale;i<height-.2;i+=100.*scale) p.box(left,bottom-i,width,.4,edge);
        p.box(left,bottom+11.,width,.6,slate);
        for(double v:{left,right}) p.box(v,bottom+7.,.7,9.,slate);
        p.caption(left+width*.5,bottom+25.,metres(2.*area.side),10,ink);
        p.box(left-12.,top,.6,height,slate);
        for(double u:{top,bottom}) p.box(left-16.,u,9.,.7,slate);
        p.caption(left-19.,top+height*.5,metres((area.hi-area.lo)/cosine),10,ink,true);
    }
    void block(Page& p,const Obstruction& obstacle) const
    {
        const auto& z=obstacle.area;
        const double a=x(z.at.v-z.halfV),c=y(z.at.u+z.halfU);
        const double w=2.*z.halfV*scale,h=2.*z.halfU*scale/cosine;
        p.box(a,c,w,h,obstacle.shade);
        if(obstacle.reserved)
        {
            p.box(a+1.,c+1.,w-2.,h-2.,sand);
            for(double d=0.;d<w+h;d+=7.)
            {
                const double i=std::max(0.,d-h),j=std::min(w,d);
                p.stroke(a+i,c+d-i,a+j,c+d-j,.45,rust);
            }
        }
    }
    void blockLabels(Page& p,const std::vector<Obstruction>& objects) const
    {
        std::vector<PlanPoint> spots;
        // The editor permits overlapping reserved patches. Prioritise
        // physical objects, then place the other IDs on still-free spots.
        for(int k=int(objects.size())-1;k>=0;--k)
        {
            const auto& z=objects[k].area;
            const double dx=z.halfV*scale-9.,dy=z.halfU*scale/cosine-6.;
            if(dx<0. || dy<0.) continue;
            const PlanPoint positions[]={{0.,0.},{dx,dy},{-dx,-dy},{dx,-dy},{-dx,dy}};
            for(auto delta:positions)
            {
                const auto c=PlanPoint{x(z.at.v),y(z.at.u)}+delta;
                if(std::any_of(spots.begin(),spots.end(),[&](PlanPoint q){
                    return std::abs(c.x-q.x)<19. && std::abs(c.y-q.y)<13.; })) continue;
                spots.push_back(c);
                p.box(c.x-9.,c.y-5.8,18.,11.6,objects[k].shade);
                p.caption(c.x,c.y+3.,"H"+to_string(k+1),8.5,white);
                break;
            }
        }
    }
};
Text material(const Build& b,Site site)
{
    int clamps=0,ends=0,rails=0,hooks=0,joins=0;
    const auto count=b.panelCountOn(site);
    if(!count) return {};
    Text result=Text(kits[int(site)])+"   /   ";
    if(site==Site::Fence) return result+to_string(12*count)+" Stück";
    result+=to_string(count)+(count==1?" Set    ·    ":" Sets    ·    ");
    if(site==Site::Tile)
    {
        for(int i=0;i<b.count;++i) if(b.panelSite(i)==site)
        {
            hooks+=b.joints(i,Step::Bolts);
            if(b.railStart(i)) rails+=2;
            if(b.sleeve(i)) joins+=2;
            for(int j=0;j<b.clampCount(i);++j)
            {
                const auto type=b.fixed(i,j,Step::Clamp).type;
                clamps+=int(type==Hardware::MidClamp);
                ends+=int(type==Hardware::EndClamp);
            }
        }
        return result+to_string(hooks)+" Haken, "+to_string(rails)+" Schienen, "+to_string(joins)+
            " Verbinder, "+to_string(clamps)+" Mittel- und "+to_string(ends)+" Endklemmen";
    }
    if(site==Site::Balcony)
        return result+to_string(count*2)+" J-Haken, "+to_string(count*2)+" Kurzschienen"+
            (b.wallAngle==90?"":", "+to_string(count*2)+" Arme");
    if(site==Site::Wall) return result+to_string(count*4)+" Wandanker, "+to_string(count*2)+" Teleskoparme";
    return result+to_string(count*2)+" Ballastträger, "+to_string(count*4)+" Ballastplatten";
}

#include "SolarReportCad.inl"

void Book::planning()
{
    const auto h=b.house();
    const int initial=originalCount(g.receipt);
    // Include blocked areas even on a face which was left entirely empty.
    std::vector<std::pair<Face,Site>> targets;
    for(int i=0;i<b.count;++i)
    {
        const auto pair=std::make_pair(b.panelFace(i),b.panelSite(i));
        if(std::find(targets.begin(),targets.end(),pair)==targets.end()) targets.push_back(pair);
    }
    for(auto f:{Face::Roof,Face::Rear,Face::Ground,Face::Facade,Face::Terrace})
        if(!obstructions(b,f).empty() && std::none_of(targets.begin(),targets.end(),
            [f](auto s){return s.first==f;})) targets.emplace_back(f,Site::Park);
    int cadSheet=0;
    for(const auto& [f,site]:targets)
    {
        const bool front=f==Face::Facade || f==Face::Terrace || site==Site::Fence;
        const bool roof=f==Face::Roof || f==Face::Rear;
        const auto obstacles=obstructions(b,f);
        const Drawing view(b,f,site);
        const auto& a=view.area;
        int first=-1,last=-1;
        for(int i=0;i<b.count;++i) if(b.panelSite(i)==site && b.panelFace(i)==f)
        {
            if(first<0) first=i;
            last=i;
        }
        const int n=first>=0?b.panelCountOn(site):0;
        const Text name=n?locations[int(site)]:surfaces[int(f)];
        const double area=a.side*2.*(a.hi-a.lo)/view.cosine;
        const double coverage=n?b.panelHeight(first)*b.panelWidth(first)*n*(front?
            std::sin(b.panelTilt(first)*rad):std::cos(b.panelTilt(first)*rad)/view.cosine):0.;
        auto& p=page("Modulplan / "+name,"Planungsfläche    /    "+spanText(a.side*2.,(a.hi-a.lo)/view.cosine)+
            "    /    "+num(area*.0001)+" m²    /    "+num(100.*coverage/area,1)+" % belegt    /    Raster 1 m    /    "+
            (front?"Frontansicht":roof && h.slope?"Dachaufsicht in Schräglänge":"Draufsicht"));
        int lx=38;
        auto legend=[&](const char* color,const Text& label,int span)
        {
            p.box(lx,133,8,8,color);
            p.text(lx+13,141,label,9,span-17.,slate);
            lx+=span;
        };
        if(n)
        {
            if(first<initial || !initial) legend(green,"Erstmontage",82);
            if(initial && last>=initial) legend(blue,"Nachrüstung",84);
            if(!front)
            {
                shape(p,amber,{{lx+0.,133.},{lx+9.,133.},{lx+4.5,141.}});
                p.text(lx+13,141,"Richtung",9,53,slate);
                lx+=68;
            }
        }
        if(!obstacles.empty())
        {
            if(std::any_of(obstacles.begin(),obstacles.end(),[](const auto& o){return o.reserved;}))
                legend(rust,"Sperrfläche",77);
            if(std::any_of(obstacles.begin(),obstacles.end(),[](const auto& o){return o.kind=="Schornstein";}))
                legend("0.41 0.254 0.16","Schornstein",78);
            if(std::any_of(obstacles.begin(),obstacles.end(),[](const auto& o){return o.kind=="Dachfenster";}))
                legend(glass,"Dachfenster",78);
        }
        if(!front) northArrow(p,b,528.,137.);
        else p.amount(557,141,"Azimut ab Nord  "+num((b.headingDeg+540)%360,0)+"°",122,ink,true,9.5);
        view.frame(p);
        for(const auto& item:obstacles) view.block(p,item);
        view.blockLabels(p,obstacles);
        double margin=1.e6;
        for(int i=0;i<b.count;++i) if(b.panelSite(i)==site && b.panelFace(i)==f)
        {
            const auto anchor=b.panelAnchor(i);
            const PlanPoint c{view.x(anchor.v),view.y(anchor.u)};
            const auto axis=b.upAxis(i),lateral=b.sideAxis(i);
            const auto factor=view.scale*.5;
            const auto up=PlanPoint{axis.y,-(front?axis.z:axis.x)/view.cosine}*(factor*b.panelHeight(i));
            const auto v=PlanPoint{lateral.y,-lateral.x/view.cosine}*(factor*b.panelWidth(i));
            const double clearX=std::min(c.x-view.left,view.left+view.width-c.x)-std::abs(v.x)-std::abs(up.x);
            const double clearY=std::min(c.y-view.top,view.top+view.height-c.y)-std::abs(up.y)-std::abs(v.y);
            margin=std::min({margin,clearX/view.scale,clearY/view.scale});
            shape(p,initial && i>=initial?blue:green,{c-up-v,c+up-v,c+up+v,c-up+v});
            const double shortEdge=std::min(std::hypot(up.x,up.y),std::hypot(v.x,v.y));
            const double font=std::clamp(.65*shortEdge,8.5,13.);
            p.caption(c.x,c.y+.35*font,pad(i+1),font,white);
            if(!front && shortEdge>9.)
            {
                const auto tip=c-up*.92,base=c-up*.69;
                const auto w=v*(std::min(4.,shortEdge*.22)/std::hypot(v.x,v.y));
                shape(p,amber,{tip,base+w,base-w});
            }
        }
        p.line(506);
        p.text(38,528,n?to_string(n)+(n==1?" Modul   /   ":" Module   /   ")+num(n*b.watts()*.001,2)+" kWp":"Keine Module auf dieser Fläche",12,250,ink,true);
        p.amount(557,528,Text("Gebäude    ")+(b.park()?"k. A.":spanText(2.*h.halfWidth,h.back-h.front)),240,slate,false,10);
        Text roofInfo;
        if(!b.park())
        {
            const auto run=h.slope?h.ridge()-h.left:h.right-h.left;
            roofInfo="Dachbreite  "+metres(2.*h.halfWidth)+(h.slope?"    /    Schräglänge je Seite  ":"    /    Tiefe  ")+
                metres(run/std::cos(h.slope*rad))+"    /    Neigung  "+num(h.slope,1)+"°    /    Traufhöhe  "+metres(h.edgeZ);
        }
        p.text(38,548,site==Site::Balcony?"Balkonbreite  "+metres(2.*a.side)+"    /    Balkontiefe  "+
            metres(h.front)+"    /    Höhe des Bodens  "+metres(b.platform()):roofInfo,9.5,519,slate);
        if(n)
        {
            p.text(38,565,"Modulmaß  "+num(b.panelWidth(first)*10.,0)+" × "+num(b.panelHeight(first)*10.,0)+
                " mm    /    Neigung  "+num(b.panelTilt(first),1)+"°    /    Planfuge  "+num(b.panelGap(first)*10.,0)+
                " mm    /    Kleinster Rand  "+metres(std::max(0.,margin)),9.5,519,slate);
            p.text(38,582,material(b,site),9.5,519,ink,true);
        }
        p.text(38,605,"Sperrflächen und Dachaufbauten",12,300,ink,true);
        p.amount(557,605,"Maße in Metern",180,slate,false,9.5);
        int y=616;
        if(obstacles.empty()) p.text(38,635,"Keine Sperrflächen oder Dachaufbauten auf dieser Planungsfläche erfasst.",9.5,519,slate);
        for(int k=0;k<int(obstacles.size());++k)
        {
            if(y+18>740 || (y!=616 && y+18*int(obstacles.size()-k)>740 && k==(int(obstacles.size())+1)/2))
            {
                pages.back().text(38,756,"Weitere Objekte und Maßbezüge auf der folgenden Seite.",9.5,519,slate);
                page("Sperrflächen und Dachaufbauten",name+"    /    Fortsetzung    /    Maße in Metern");
                y=131;
            }
            auto& out=pages.back();
            if(y==616 || y==131)
            {
                out.box(38,y,519,21,ink);
                out.text(45,y+14,"Nr.",9,23,white,true);
                out.text(76,y+14,"Typ",9,117,white,true);
                out.amount(289,y+14,"Breite",80,white,true,9);
                out.amount(375,y+14,front?"Höhe":roof && h.slope?"Schräglänge":"Tiefe",80,white,true,9);
                out.amount(461,y+14,"Von links",80,white,true,9);
                out.amount(550,y+14,"Von oben",80,white,true,9);
                y+=21;
            }
            const auto& obj=obstacles[k];
            const auto& z=obj.area;
            if(k%2==0) out.box(38,y,519,18,fog);
            out.text(45,y+13,"H"+to_string(k+1),9,23,obj.shade,true);
            out.text(76,y+13,obj.kind,9.5,117,ink,true);
            out.amount(289,y+13,num(z.halfV*.02));
            out.amount(375,y+13,num(z.halfU*.02/view.cosine));
            out.amount(461,y+13,num((a.side+z.at.v-z.halfV)*.01));
            out.amount(550,y+13,num((a.hi-z.at.u-z.halfU)*.01/view.cosine));
            y+=18;
        }
        auto& end=pages.back();
        end.text(38,755,"Die Maße beziehen sich auf die Planungsfläche. Objektpositionen ab deren linker oberer Ecke. Kein Maßstab für den Ausdruck.",9,519,slate);
        end.text(38,772,"Die Fuge ist ein Planwert. Die Belegung zählt die projizierte Modulfläche. Statik und Abstände vor Ort prüfen lassen.",9,519,slate);
        if(n) cad::pv(*this,view,f,site,"BP-PV-"+pad(++cadSheet),obstacles);
    }
    cad::rooms(*this);
}

struct LeadGroup
{
    int station,port;
    std::vector<int> members;
    double length=0.;
    bool valid=true;
    const char* color=nullptr;
};
std::vector<LeadGroup> groupLeads(const Build& b,const std::vector<Wire>& wires)
{
    std::vector<LeadGroup> groups;
    for(int i=0;i<b.count;++i)
    {
        const int head=b.stationFor(i);
        const int pin=b.stringInverter()?routing::channel(b,b.lines[i].port):b.inputFor(i);
        auto it=std::find_if(groups.begin(),groups.end(),[&](const LeadGroup& row){return row.station==head && row.port==pin;});
        if(it==groups.end()) { groups.push_back({head,pin,{}}); it=groups.end()-1; }
        it->members.push_back(i);
        it->length+=wires[i].cm;
        it->valid&=wires[i].valid;
        const int channel=b.lines[i].port%4;
        if(b.branchCount(channel)>1 && b.branchLead(channel)==i)
        {
            const auto trunk=b.trunk(channel);
            it->length+=trunk.cm;
            it->valid&=trunk.valid;
        }
    }
    std::sort(groups.begin(),groups.end(),[](const LeadGroup& a,const LeadGroup& z){
        return std::tie(a.station,a.port)<std::tie(z.station,z.port); });
    constexpr const char* colors[]={blue,green,"0.69 0.307 0.078","0.465 0.252 0.546"};
    for(auto& row:groups)
    {
        row.color=colors[row.port%4];
        std::sort(row.members.begin(),row.members.end(),[&](int i,int j){return b.lines[i].port<b.lines[j].port;});
    }
    return groups;
}
void wireMap(Page& p,const Build& b,const std::vector<Wire>& wires,const std::vector<LeadGroup>& groups,int endY)
{
    const bool front=!b.balcony() && std::all_of(groups.begin(),groups.end(),[&](const LeadGroup& row) {
        return std::all_of(row.members.begin(),row.members.end(),[&](int i){return b.panelVertical(i);});});
    auto projection=[front](V q)->PlanPoint { return {q.y,front?-q.z:-q.x}; };
    double x0=1.e9,y0=1.e9,x1=-1.e9,y1=-1.e9;
    auto include=[&](V v)
    {
        const auto q=projection(v);
        x0=std::min(q.x,x0); x1=std::max(q.x,x1);
        y0=std::min(q.y,y0); y1=std::max(q.y,y1);
    };
    for(int i=0;i<b.count;++i)
    {
        for(double u:{-.5,.5}) for(double v:{-.5,.5}) include(b.local(i,b.panelHeight(i)*u,b.panelWidth(i)*v,0.));
        if(wires[i].valid) for(int j=0;j<wires[i].size;++j) include(wires[i].points[j]);
    }
    if(b.groupedPV()) for(const auto& row:groups) if(row.members.size()>1)
    {
        const auto trunk=b.trunk(b.lines[row.members.front()].port%4);
        if(trunk.valid) for(int j=0;j<trunk.size;++j) include(trunk.points[j]);
    }
    for(int i=0;i<b.stationCount();++i) include(b.unitAt(0.,b.stationOffset(i),0.));
    if(b.balcony()) for(double s:{-1.,1.})
    {
        const double y=s*b.zoneBounds(Face::Terrace).side;
        include({b.house().front,y,0.});
        include({0.,y,0.});
    }
    const auto scale=std::min(476./std::max(1.,x1-x0),(endY-196.)/std::max(1.,y1-y0));
    const PlanPoint center{297.5,.5*(175.+endY)},middle{.5*(x0+x1),.5*(y0+y1)};
    auto pointOnMap=[&](V v){ return center+(projection(v)-middle)*scale; };
    p.box(38,150,519,endY-150,fog);
    p.text(47,166,front?"Frontansicht":"Draufsicht",9,83,slate,true);
    p.box(139,159,7,7,amber);
    p.text(151,166,"Geräteposition",9,81,slate);
    p.text(246,166,"Linienfarben nach Eingang oder String",9,256,slate);
    if(!front) northArrow(p,b,528.,162.);
    if(b.balcony())
    {
        const double half=b.zoneBounds(Face::Terrace).side;
        const auto corner=pointOnMap({b.house().front,-half,0.});
        const auto opposite=pointOnMap({0.,half,0.});
        p.box(corner.x,corner.y,opposite.x-corner.x,opposite.y-corner.y,white);
        p.box(corner.x,corner.y-1.,opposite.x-corner.x,2.,slate);
        p.box(corner.x,opposite.y-.5,opposite.x-corner.x,1.,slate);
        p.caption(.5*(corner.x+opposite.x),corner.y-5.,"Hauswand",9,slate);
    }
    for(int i=0;i<b.count;++i)
    {
        const auto c=pointOnMap(b.center(i)),u=projection(b.upAxis(i))*(b.panelHeight(i)*.49*scale);
        const auto v=projection(b.sideAxis(i))*(b.panelWidth(i)*.49*scale);
        shape(p,edge,{c-u-v,c+u-v,c+u+v,c-u+v});
    }
    for(const auto& row:groups) for(int i:row.members)
    {
        const auto& w=wires[i];
        if(!w.valid) continue;
        for(int k=1;k<w.size;++k)
        {
            const auto v=pointOnMap(w.points[k-1]),q=pointOnMap(w.points[k]);
            p.stroke(v.x,v.y,q.x,q.y,1.15,row.color);
        }
    }
    if(b.groupedPV()) for(const auto& row:groups) if(row.members.size()>1)
    {
        const auto trunk=b.trunk(b.lines[row.members.front()].port%4);
        if(!trunk.valid || !trunk.size) continue;
        for(int k=1;k<trunk.size;++k)
        {
            const auto a=pointOnMap(trunk.points[k-1]),z=pointOnMap(trunk.points[k]);
            p.stroke(a.x,a.y,z.x,z.y,1.8,row.color);
        }
        const auto at=pointOnMap(trunk.points[0]);
        p.box(at.x-4.,at.y-4.,8.,8.,ink);
        p.box(at.x-2.,at.y-2.,4.,4.,white);
    }
    // Multiple levels can overlap in projection. Draw a numbered plate
    // only where it neither covers another plate nor hides a device pin.
    std::vector<PlanPoint> labels;
    for(int i=0;i<b.stationCount();++i)
    {
        const auto v=pointOnMap(b.unitAt(0.,b.stationOffset(i),0.));
        p.box(v.x-4.5,v.y-4.5,9.,9.,ink);
        p.box(v.x-3.5,v.y-3.5,7.,7.,amber);
        labels.push_back(v);
    }
    for(const auto& row:groups) for(int i:row.members)
    {
        const auto v=pointOnMap(b.wireStart(i));
        if(std::any_of(labels.begin(),labels.end(),[&](PlanPoint q){return std::abs(q.x-v.x)<15. && std::abs(q.y-v.y)<12.;})) continue;
        labels.push_back(v);
        p.box(v.x-7.,v.y-5.8,14.,11.6,row.color);
        p.caption(v.x,v.y+3.,pad(i+1),8.5,white);
    }
}

void Book::cabling()
{
    std::vector<Wire> wires;
    wires.reserve(b.count);
    double total=0.;
    bool valid=true;
    for(int i=0;i<b.count;++i)
    {
        wires.push_back(b.route(i));
        valid&=wires.back().valid;
        total+=wires.back().cm;
    }
    const auto groups=groupLeads(b,wires);
    if(b.groupedPV()){
        total=0.;
        for(const auto& row:groups){total+=row.length;valid&=row.valid;}
    }
    const auto& schedule=g.receipt.schedule;
    double reels=0.,cuts=0.,extra=0.,ac=0.;
    for(int k=0;k<schedule.rolls;++k) reels+=100.*schedule.rollM[k];
    for(int k=0;k<schedule.runs;++k) cuts+=schedule.cutCm[k];
    for(int k=0;k<g.receipt.size;++k)
    {
        const auto& line=g.receipt.rows[k];
        if(line.kind==Supply::AC)
            ac=line.byLength()?50.*line.amount:100.*aclead::metres(line.number)*line.amount;
    }
    int replaced=0;
    for(const auto& q:g.upgrade.history)
    {
        if(q.addPanel()) extra+=q.cableCm;
        if(q.relocated || q.maxExpansion())
        {
            // The exchange stores the new total route, not the length of
            // the subset that actually needed replacement.
            replaced+=q.newRuns;
            if(q.historicAC() && q.acCents) ac=50.*q.acHalfMetres;
        }
        // An exchange can require a new finished lead without moving the base.
        if(q.acStore<0 && q.bought15()) ac=aclead::longCm;
    }
    auto& p=page("Leitungswege und Belegung","NEUT H1Z2Z2-K 6 mm²    /    Rot und Schwarz    /    Stäubli MC4-Evo 2    /    Längen nach Spielmodell");
    p.text(38,137,"DC je Pol    "+(valid?metres(total):"k. A."),11,175,ink,true);
    p.text(211,137,"Beide Pole    "+(valid?metres(2.*total):"k. A."),11,181,ink,true);
    p.amount(557,137,ac>0.?"AC bestellt    "+metres(ac):"AC-Länge offen",151,green,true,11);
    int y=572-int(groups.size())*21;
    wireMap(p,b,wires,groups,y-11);
    p.box(38,y,519,22,ink);
    p.text(45,y+15,"Anschluss",9,79,white,true);
    p.text(130,y+15,b.groupedPV()?"Module und Wege je Pol (m)":"Modulnummern",9,183,white,true);
    p.text(318,y+15,"Verteilung",9,81,white,true);
    p.amount(468,y+15,"Wp",55,white,true,9);
    p.amount(550,y+15,"Je Pol",70,white,true,9);
    y+=22;
    int index=0;
    for(const auto& row:groups)
    {
        const int n=int(row.members.size());
        Text list;
        for(int i:row.members)
        {
            list+=(list.empty()?"":b.stringInverter()?" - ":" + ")+pad(i+1);
            if(b.groupedPV()) list+=" ("+(wires[i].valid?num(wires[i].cm*.01):"k. A.")+")";
        }
        if(index++%2==0) p.box(38,y,519,21,fog);
        p.box(45,y+7,7,7,row.color);
        p.text(57,y+14,b.stringInverter()?"String "+to_string(row.port+1):
            "G"+to_string(row.station+1)+" / PV "+to_string(row.port+1),9.5,67,ink,true);
        p.text(130,y+14,list,9.5,178,ink);
        p.text(318,y+14,b.stringInverter()?"In Reihe":n==1?"Einzeln":"Y-Paar "+to_string(n)+" auf 1",9.5,87,n==3 && !b.stringInverter()?rust:slate);
        p.amount(468,y+14,num(n*b.watts(),0),55,ink,false,9.5);
        p.amount(550,y+14,row.valid?metres(row.length):"k. A.",78,ink,true,9.5);
        y+=21;
    }
    p.text(38,615,"Leitungsmaterial    /    Mengen je Pol",12,324,ink,true);
    p.amount(557,615,"Anschlusspunkt am Haus    "+point(b.homeOutlet())+" m",211,slate,false,9);
    p.text(38,635,"Erstkauf    "+to_string(schedule.rolls)+(schedule.rolls==1?" Rolle    ·    ":" Rollen    ·    ")+metres(reels)+" bestellt    ·    "+metres(cuts)+
        " zugeschnitten    ·    "+metres(std::max(0.,reels-cuts))+" Rest",9.5,519,ink);
    p.text(38,652,"Modulzubau    "+metres(extra)+" zusätzlich    ·    Gerätetausch    "+to_string(replaced)+
        (replaced==1?" neues Leitungspaar":" neue Leitungspaare")+"    ·    Aktuelle Länge oben",9.5,519,ink);
    p.text(38,671,"Das Bild zeigt die Projektion der gespeicherten Leitungen. Die Längen berücksichtigen auch Höhenwechsel und Umwege.",9,519,slate);
    const auto outlet=b.outletAnchor();
    const auto mainLead=b.acLead(outlet);
    Text acPaths="AC-Weg zum Haus    "+metres(mainLead.cm);
    if(mainLead.state==aclead::State::Unavailable) acPaths+=" (kein fertiges Kabel)";
    if(mainLead.state==aclead::State::Pending) acPaths+=" (Länge zu prüfen)";
    if(b.hasACStore())
    {
        const auto rack=b.acStoreLead(outlet);
        acPaths+="    /    AC-Weg am Speicher    "+metres(rack.cm);
        if(rack.state==aclead::State::Unavailable) acPaths+=" (kein fertiges Kabel)";
        if(rack.state==aclead::State::Pending) acPaths+="    /    Kabellänge zu prüfen";
    }
    else if(ac>0.) acPaths+="    /    Oben steht die zuletzt bestellte Länge.";
    p.text(38,686,b.paired() && !b.separateRacks()?"Die Geräte teilen im Modell den Anschlusspunkt. Die Tabelle zeigt die rechnerische Zuordnung.":
        acPaths,9,519,slate);
    // Match the Solarstudio component check: operating current at MPP,
    // not Isc. This flag does not certify any of the other combinations.
    const bool mpp=b.panel==0 && (b.unit==0 || b.unit==1 || b.unit==6 || b.unit==19);
    const bool warning=b.branchPairs(3)>0 || mpp;
    p.box(38,703,519,71,warning?sand:fog);
    p.box(38,703,3,71,warning?rust:green);
    p.text(49,723,b.solarbankMax()?"Solarbank MAX    /    4,6 kW nur mit Festanschluss durch einen Fachbetrieb":mpp?"Betriebsstrom am Eingang prüfen":warning?"Überstromgefahr bei 3 auf 1. So nicht anschließen.":b.branchPairs(2)?"Y-Verteilung nur zur Simulation":"Hinweise zur Planung",11,496,warning?rust:ink,true);
    p.text(49,742,b.solarbankMax()?"Drei MPPT, nur Reihenschaltung. Max. 10 kWp gesamt, 5 kWp pro Strang. Keine Y-Adapter verwenden.":mpp?(b.unit==0 || b.unit==19?
        "Jolywood 500 Wp bei STC: 14,92 A am MPP. HMS-800-2WB: 14 A je Eingang. Keine Anschlussfreigabe.":
        "Jolywood 500 Wp bei STC: 14,92 A am MPP. HMS-1600-4WB: 14 A je Eingang. Keine Anschlussfreigabe."):
        b.groupedPV()?"Y am Modulfeld. Je Pol zählen alle Abzweige und die gemeinsame Leitung zum Gerät einmal.":
        "Die Spielwerte ersetzen keine elektrische Auslegung. Die Gruppen richten sich nach den gespeicherten Anschlüssen.",9.5,496,slate);
    p.text(49,759,"Spannung, Kurzschlussstrom, Stecksystem, Leitungsquerschnitt und Schutz durch einen Fachbetrieb prüfen lassen.",9.5,496,slate);


}

// Use the same calendar days, local hour bins and weather experiment
// as Life. Compare with the same DC input limits and unlimited AC.
struct SunTotals
{
    double horizontal=0.,aboveAC=0.;
    void add(const energy::ArraySpec& spec,const Life& clock,double hours)
    {
        const int month=clock.month-1;
        const int civilDays=Life::monthLength(clock.year,clock.month);
        const energy::MonthShape shape(spec,month,true,civilDays);
        const int chosen=clock.weatherTest()==energy::Irradiance::Sunny?2:0;
        double trial=clock.weatherHours();
        auto unlimited=spec;
        unlimited.acLimitW=1.e6;
        auto capped=std::make_unique<energy::MinuteDay>();
        auto open=std::make_unique<energy::MinuteDay>();
        auto part=[&](int d,bool automatic,double from,double to)
        {
            if(to<=from) return;
            const int date=automatic?d:0;
            const int c=automatic?0:chosen;
            const energy::Sky sky(spec.city,month,d,spec.localWeather);
            const auto mode=automatic?energy::Irradiance::Typical:clock.weatherTest();
            // Local overrides share the selected coordinates and month length.
            // Legacy trial days still use their reference-station geometry.
            const auto* curve=automatic || shape.local?&shape:nullptr;
            energy::production(spec,month,nullptr,mode,d,curve,capped.get());
            energy::production(unlimited,month,nullptr,mode,d,curve,open.get());
            // Only include the sunlit fraction of the minutes covered by the report.
            const double noon=12.+sky.offset,half=sky.halfDay();
            for(int i=0;i<1440;++i)
            {
                const double start=std::max(double(i),(noon-half)*60.),end=std::min(i+1.,(noon+half)*60.);
                if(end<=start) continue;
                const double fraction=std::max(0.,std::min(to*60.,end)-std::max(from*60.,start))/(end-start);
                aboveAC+=((*open)[i].pv-(*capped)[i].pv)*fraction/60000.*(automatic?1.:1.-clock.snowLoss());
            }
            for(int k=0;k<18;++k)
            {
                const double local=k+3.+sky.offset;
                const int first=int(std::floor(local));
                const double split=local-first;
                auto overlap=[from,to](int slot)
                {
                    slot=std::clamp(slot,0,23);
                    return std::max(0.,std::min(to,slot+1.)-std::max(from,double(slot)));
                };
                const double weight=((1.-split)*overlap(first)+split*overlap(first+1))*.001;
                horizontal+=weight*(date?shape.radiation(date,k).ghi:shape.typical(c,k).ghi);
            }
        };
        for(int d=clock.day;hours>1.e-9 && d<=civilDays;++d)
        {
            const double start=d==clock.day?clock.hour:0.;
            const double span=std::min(hours,24.-start),overrideHours=std::min(span,trial);
            part(d,false,start,start+overrideHours);
            part(d,true,start+overrideHours,start+span);
            trial-=overrideHours;
            hours-=span;
        }
    }
};

// Project forward from this very save. As in economics::Cache, preserve
// load schedules, geography, EV and battery state, normalise faults and
// compare to the next anniversary, including a possible 29 February.
void Book::outlook()
{
    auto sim=std::make_unique<Life>(l);
    sim->autoEvents=sim->faulted=sim->called=sim->isolated=sim->snow=sim->hail=false;
    sim->total={};
    sim->today={};
    const int lastDay=std::min(l.day,Life::monthLength(l.year+1,l.month));
    auto& p=page("Ertragsprognose für ein Jahr","Ab "+stamp+" bis "+date(l.year+1,l.month,lastDay)+", "+
        timeOf(Life::minuteOfDay(l.hour))+" Uhr    /    Energie in kWh, Ersparnis in Euro");
    int y=133;
    p.box(38,y,519,24,ink);
    p.text(45,y+16,"Monat",9,53,white,true);
    const int right[]={146,201,261,321,381,435,491,550};
    const char* labels[]={"Sonne","Ertrag","Verbrauch","Eigenstrom","Netzbezug","Abgabe","Aus Akku","Gespart"};
    for(int k=0;k<8;++k) p.amount(right[k],y+16,labels[k],53,white,true,9);
    y+=24;
    auto period=[&](const Text& title,const Text& from,double radiation,const Life::Totals& a) -> Forecast::Period
    {
        const auto& v=sim->total;
        return {title,from,timestamp(*sim),radiation,v.gridCost()-a.gridCost(),
                {v.pv-a.pv,v.load-a.load,v.used-a.used,v.gridIn-a.gridIn,v.gridOut-a.gridOut,
                 v.charge-a.charge,v.discharge-a.discharge,v.unmet-a.unmet,v.euro()-a.euro()}};
    };
    auto& months=forecast.months;
    const auto spec=b.spec();
    // Keep an identical clock and weather history without DC charging.
    // The increase in PV is the captured excess. Ordinary battery charging
    // below the AC limit is already part of both ledgers.
    auto withoutDC=spec.dcChargeW>0. && g.settledPolicy!=Policy::Direct?std::make_unique<Life>(*sim):nullptr;
    SunTotals sun;
    double peak=0.;
    for(int k=0;k<=12;++k)
    {
        const double hours=k==12?(lastDay-1)*24.+l.hour:
            24.*(Life::monthLength(sim->year,sim->month)-sim->day+1)-sim->hour;
        if(hours<1.e-9) break;
        const auto title=pad(sim->month)+"/"+to_string(sim->year);
        const auto from=timestamp(*sim);
        const auto before=sim->total;
        const double prior=sun.horizontal;
        sun.add(spec,*sim,hours);
        sim->advance(b,g.settledPolicy,hours);
        if(withoutDC) withoutDC->advance(b,Policy::Direct,hours);
        months.push_back(period(title,from,sun.horizontal-prior,before));
        peak=std::max({peak,months.back().energy.pv,months.back().energy.load});
    }
    forecast.annual=period("Jahr",timestamp(l),sun.horizontal,{});
    auto row=[&](const Forecast::Period& span,bool sum)
    {
        const auto& e=span.energy;
        const double values[]={span.sun,e.pv,e.load,e.used,e.gridIn,e.gridOut,e.discharge,e.savings};
        if(sum || (y-157)%44==0) p.box(38,y,519,22,sum?ink:fog);
        p.text(45,y+15,span.title,9.5,53,sum?white:ink,true);
        for(int k=0;k<8;++k) p.amount(right[k],y+15,num(values[k]),51,sum?k==7?gold:white:k==7?green:ink,k==7||sum,9.5);
        y+=22;
    };
    for(const auto& item:months) row(item,false);
    row(forecast.annual,true);
    p.text(38,496,"Ertrag und Verbrauch",13,240,ink,true);
    p.box(342,489,8,8,green); p.text(356,496,"PV-Ertrag",9,81,slate);
    p.box(441,489,8,8,blue); p.text(455,496,"Verbrauch",9,89,slate);
    const double pitch=519./double(months.size());
    p.line(602);
    int index=0;
    for(const auto& item:months)
    {
        const double x=38.+(.5+index++)*pitch;
        for(int j=0;j<2;++j)
        {
            const double h=peak>0.?(j?item.energy.load:item.energy.pv)*89./peak:0.;
            p.box(x+(j?1.:-11.),602.-h,10,h,j?blue:green);
        }
        p.caption(x,618,item.title.substr(0,2),9,ink);
    }
    p.box(38,641,519,49,fog);
    auto bill=[&](int x,const Text& label,double value)
    {
        p.text(x,658,label,9,147,slate);
        p.text(x,678,euro(value),13,147,green,true);
    };
    bill(49,"Stromkosten ohne PV",sim->total.gridCost()+sim->total.euro());
    bill(218,"Stromkosten mit PV",sim->total.gridCost());
    bill(390,"Jährliche Ersparnis",sim->total.euro());
    if(b.localWeather.active(b.city))
    {
        const auto& site=b.localWeather;
        const Text radiationYears=site.year?std::to_string(site.year):"2021-2025";
        // Keep the resolution and year in the PDF, not the house coordinate or cell.
        p.text(38,707,spoken("Globalstrahlung")+" (kWh/m²) / DWD 1 km / "+radiationYears+" / "+
               spoken("Monatssummen am Standort, Tagesverlauf modelliert."),9.5,519,slate);
    }
    else
    {
        const double lat=weather::latitudes[b.city],lon=weather::longitudes[b.city];
        const Text source=l.weatherHours()>0. && b.city<3?" + DWD 2005-2024 (Test)":"";
        p.text(38,707,"Sonne / Horizontale Globalstrahlung in kWh/m² / NASA POWER 2021-2025 Tagesmittel"+source+
            " / "+num(std::abs(lat),4)+(lat<0.?"° S, ":"° N, ")+num(std::abs(lon),4)+(lon<0.?"° W":"° O"),9.5,519,slate);
    }
    // Show losses and delivered kWh on the same yield basis as the web forecast.
    const double captured=withoutDC?std::max(0.,sim->total.pv-withoutDC->total.pv):0.;
    const double clipped=std::max(0.,sun.aboveAC-captured);
    const double adjustedBeforeAC=sim->total.pv+clipped;
    // System loss combines non-inverter field losses with inverter conversion.
    const auto loss=[](double conversion)
    {
        const double pct=100.*(1.-conversion);
        return num(pct,std::abs(pct-std::round(pct))<1.e-9?0:2)+" %";
    };
    Text lossText=loss(spec.conversion);
    if(spec.balcony && spec.balcony->conversion!=spec.conversion)
        lossText+=" / "+loss(spec.balcony->conversion);
    p.text(38,724,"PV-Faktor "+num(energy::yieldFactor,3)+"  /  Basis "+num(efficiency::otherFactor,4)+" × EU  /  Vor AC-Limit "+energyValue(adjustedBeforeAC)+
        "  /  Abgeregelt "+energyValue(clipped)+"  /  Systemverlust    "+lossText,8.5,519,slate);
    p.text(38,741,"Mit Verschattung, Nutzungsplänen und Ladeständen, ohne neue Störungen. Anfangs- und Endmonat ggf. anteilig.",9.5,519,slate);
    p.text(38,758,"Eigenstrom umfasst direkten Verbrauch und Entladung. Abgabe bezeichnet die Einspeisung ohne Vergütung.",9.5,519,slate);
    p.text(38,775,withoutDC?
        "Der PV-Ertrag enthält die direkte DC-Ladung des Akkus. Das AC-Limit gilt nur für den Wechselstromausgang.":
        "Die erwartete Ersparnis fließt in die Amortisationsrechnung ein. Sie ist noch kein Teil der bisherigen Bilanz.",9.5,519,slate);
}

