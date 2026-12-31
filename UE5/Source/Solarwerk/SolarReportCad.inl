// A4, PDF points. Projection coordinates remain centimetres until the final
// mapping. A fixed ruler on each drawing also reveals printer fit-to-page.
namespace cad
{
struct Sheet
{
    static constexpr double pointsPerCm=72./2.54;
    int ratio=1;
    double factor,left,top,w,h;
    Sheet(double width,double depth)
    {
        const double needed=pointsPerCm*std::max(width/454.,depth/428.);
        for(int r:{5,10,15,20,25,30,40,50,60,75,100,125,150,200,250,300,400,500,750,1000})
            if(needed<=r) {ratio=r; break;}
        if(ratio<needed) ratio=int(std::ceil(needed/100.))*100;
        factor=pointsPerCm/ratio;
        w=width*factor;
        h=depth*factor;
        left=305.-w*.5;
        top=373.-h*.5;
    }
    void frame(Page& p,const Text& number) const
    {
        p.box(left,top,w,h,white);
        const double step=100.*factor;
        for(double u=step;u<w-.1;u+=step) p.stroke(left+u,top,left+u,top+h,.32,edge);
        for(double u=step;u<h-.1;u+=step) p.stroke(left,top+u,left+w,top+u,.32,edge);
        for(double x:{left,left+w}) p.stroke(x,top,x,top+h,.85,ink);
        for(double y:{top,top+h}) p.stroke(left,y,left+w,y,.85,ink);
        const double bottom=top+h+11.,west=left-11.;
        p.stroke(left,bottom,left+w,bottom,.58,slate);
        p.stroke(west,top,west,top+h,.58,slate);
        for(double x:{left,left+w})
        {
            p.stroke(x,top+h+2.,x,bottom+4.,.42,slate);
            p.stroke(x-2.,bottom+2.,x+2.,bottom-2.,1.,ink);
        }
        for(double y:{top,top+h})
        {
            p.stroke(west-4.,y,left-2.,y,.42,slate);
            p.stroke(west-2.,y+2.,west+2.,y-2.,1.,ink);
        }
        // Plain millimetres avoid confusing a thousands separator with
        // a decimal point when a printout crosses locale boundaries.
        p.caption(left+w*.5,bottom+12.,decimal(10.*w/factor,0)+" mm",9.,ink);
        p.caption(west-4.,top+h*.5,decimal(10.*h/factor,0)+" mm",9.,ink,true);
        p.line(620);
        p.text(38,639,number,11.,75,green,true);
        p.text(118,639,"1 : "+to_string(ratio),11.,73,ink,true);
        // Five equal 10 mm bands. The annotated span is a real-world
        // distance, not a division of an arbitrarily resized diagram.
        for(int n=0;n<5;++n) p.box(201.+pointsPerCm*n,631,pointsPerCm,7,n%2?edge:ink);
        p.text(350,639,metres(5.*ratio),9.5,65.,ink,true);
        p.amount(557,639,"A4   /   100 %   /   50 mm",141.,slate,true,10.);
        p.line(648);
        p.text(38,777,"Maße, Statik und Abstände vor Ort prüfen. Keine Montagefreigabe.",9.,519,slate,true);
    }
};
void pv(Book& book,const Drawing& view,Face face,Site site,const Text& number,const std::vector<Obstruction>& obstacles)
{
    const auto& b=book.b;
    const auto& a=view.area;
    const bool front=face==Face::Facade || face==Face::Terrace || site==Site::Fence;
    const bool slope=!front && std::abs(view.cosine-1.)>1.e-6;
    const int initial=originalCount(book.g.receipt);
    const Sheet sheet(2.*a.side,(a.hi-a.lo)/view.cosine);
    auto& p=book.page("Bauplan PV",Text(locations[int(site)])+"    /    "+modules[b.panel]+"    /    "+
                      (front?"Frontansicht":slope?"Schräglänge":"Draufsicht"));
    p.text(38,136,material(b,site),9.,464,ink,true);
    if(!front) northArrow(p,b,532.,133.);
    sheet.frame(p,number);
    auto projected=view;
    projected.left=sheet.left; projected.top=sheet.top; projected.scale=sheet.factor;
    projected.width=sheet.w; projected.height=sheet.h;
    for(const auto& item:obstacles) projected.block(p,item);
    projected.blockLabels(p,obstacles);
    std::vector<int> ids;
    for(int i=0;i<b.count;++i) if(b.panelFace(i)==face && b.panelSite(i)==site)
    {
        ids.push_back(i);
        const auto anchor=b.panelAnchor(i);
        const PlanPoint c{projected.x(anchor.v),projected.y(anchor.u)};
        const auto project=[&](V axis,double length)
        {
            return PlanPoint{axis.y,-(front?axis.z:axis.x)/view.cosine}*(.5*length*sheet.factor);
        };
        const auto u=project(b.upAxis(i),b.panelHeight(i)),v=project(b.sideAxis(i),b.panelWidth(i));
        const auto tint=initial && i>=initial?blue:green;
        shape(p,tint,{c-u-v,c+u-v,c+u+v,c-u+v});
        const double shorter=std::min(std::hypot(u.x,u.y),std::hypot(v.x,v.y));
        if(shorter>4.) p.caption(c.x,c.y+.32*std::min(shorter,11.),pad(i+1),std::min(shorter,11.),white);
        if(!front && shorter>10.)
        {
            const auto tip=c-u*.94,base=c-u*.69;
            const auto wing=v*(std::min(4.,shorter*.2)/std::hypot(v.x,v.y));
            shape(p,gold,{tip,base+wing,base-wing});
        }
    }
    p.text(38,663,"Modulmitten ab links oben in mm. Breite und Höhe am Modul. Azimut ab Nord.",9.,519,slate);
    int baseline=674;
    for(int i:ids)
    {
        if(baseline>746)
        {
            book.page("Bauplan PV",number+"    /    "+modules[b.panel]+"    /    "+locations[int(site)]);
            book.pages.back().text(38,134,"Modulmitten ab links oben in mm. Breite und Höhe am Modul. Azimut ab Nord.",9.,519,slate);
            baseline=145;
        }
        auto& table=book.pages.back();
        if(baseline==674 || baseline==145)
        {
            table.box(38,baseline,519,18,ink);
            table.text(43,baseline+12,"ID",8.5,23,white,true);
            table.amount(129,baseline+12,"Von links",59,white,true,8.5);
            table.amount(194,baseline+12,"Von oben",59,white,true,8.5);
            table.amount(253,baseline+12,"Breite",53,white,true,8.5);
            table.amount(312,baseline+12,"Höhe",53,white,true,8.5);
            table.amount(378,baseline+12,"Neigung",60,white,true,8.5);
            table.amount(437,baseline+12,"Azimut",53,white,true,8.5);
            table.text(449,baseline+12,"Montage",8.5,104,white,true);
            baseline+=18;
        }
        const auto anchor=b.panelAnchor(i);
        const bool extra=initial && i>=initial;
        if(i%2==0) table.box(38,baseline,519,18,fog);
        table.text(43,baseline+12,pad(i+1),9.,23,extra?blue:green,true);
        table.amount(129,baseline+12,decimal(10.*(a.side+anchor.v),0),59.);
        table.amount(194,baseline+12,decimal(10.*(a.hi-anchor.u)/view.cosine,0),59.);
        table.amount(253,baseline+12,decimal(10.*b.panelWidth(i),0),53.);
        table.amount(312,baseline+12,decimal(10.*b.panelHeight(i),0),53.);
        table.amount(378,baseline+12,num(b.panelTilt(i),1)+"°",60.);
        table.amount(437,baseline+12,num((b.angle(i)+b.headingDeg+540)%360,0)+"°",53.);
        table.text(449,baseline+12,extra?"Nachrüstung":"Erstmontage",9.,104,extra?blue:green,true);
        baseline+=18;
    }
}
void rooms(Book& book)
{
    const auto& b=book.b;
    const auto& d=b.design;
    if(!d.custom || !d.valid(b)) return;
    const Sheet sheet(d.roomWidth,d.roomDepth);
    for(auto level:{Face::EG,Face::OG}) if(roomAvailable(b,level))
    {
        const bool upper=level==Face::OG;
        auto& p=book.page("Bauplan",upper?"Obergeschoss":"Erdgeschoss");
        p.text(38,136,"Grundriss",10.,375,ink,true);
        northArrow(p,b,532.,133.);
        sheet.frame(p,upper?"BP-OG-01":"BP-EG-01");
        const double s=sheet.factor;
        auto block=[&](double x,double y,double dx,double dy,const char* tint)
        {
            p.box(sheet.left+sheet.w*.5+(y-dy)*s,sheet.top+(d.rear()-x-dx)*s,2.*dy*s,2.*dx*s,tint);
        };
        if(!upper)
        {
            const auto& frontDoor=living[9];
            p.box(sheet.left+sheet.w*.5+frontDoor.lo*s,sheet.top+sheet.h,(frontDoor.hi-frontDoor.lo)*s,1.,white);
        }
        if(twoStoreys(b))
        {
            const auto stairs=apartment::stairs(d);
            const double step=(stairs.right-stairs.left)/11.;
            for(int i=0;i<11;++i)
                block(stairs.left+step*(.5+i),.5*(stairs.lo+stairs.hi),.45*step,.5*(stairs.hi-stairs.lo),gold);
        }
        for(const auto& wall:d.walls) if(wall.floor==level)
        {
            block(wall.x,wall.y,wall.dx(),wall.dy(),ink);
            if(wall.door<=0.) continue;
            const double at=wall.start()+wall.door,gap=Partition::opening*.5;
            if(wall.alongX) block(at,wall.y,gap,wall.dy()+.5,white);
            else block(wall.x,at,wall.dx()+.5,gap,white);
        }
        for(int i=0;i<book.l.items();++i)
        {
            const auto& app=book.l.apps[i];
            if(app.floor!=level) continue;
            block(app.x,app.y,app.dx(),app.dy(),app.furniture()?slate:green);
        }
        auto legend=[&](int x,const char* tint,const Text& label)
        {
            p.box(x,666,10,10,tint);
            p.text(x+17,675,label,10,139,ink,true);
        };
        legend(38,green,"Elektrogeräte");
        legend(213,slate,"Möbel");
        if(twoStoreys(b)) legend(388,gold,"Treppe");
        p.text(38,713,"Breite",10,95,slate);
        p.text(147,713,metres(d.roomWidth),11,119,ink,true);
        p.text(315,713,"Tiefe",10,95,slate);
        p.text(424,713,metres(d.roomDepth),11,119,ink,true);
    }
}
}
