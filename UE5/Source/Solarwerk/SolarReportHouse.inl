// The live inventory can diverge from the original plan after moving in.
// Keep the device numbers shared with the household ledger on later pages.
namespace
{
    constexpr const char* finishNames[][6]={
        {"Bestand","Feinputz","Klinker","Holzschalung","Faserzement","Fachwerk"},
        {"Natur","Kalkweiß","Sand","Rot","Salbei","Schiefergrau"},
        {"Bestand","Tonrot","Rotbraun","Anthrazit","Schieferblau","Naturbraun"},
        {"Bestand","Weiß","Anthrazit","Eiche","Tannengrün","Bordeaux"},
        {"Eiche","Esche","Nussbaum","Kalkstein","Schiefer","Terrakotta"},
        {"Leinen","Kreide","Sand","Salbei","Rauchblau","Ton"}
    };
}
Text Book::exteriorDetails() const
{
    const auto& d=b.design;
    return Text("Fassade   ")+finishNames[0][d.material]+" / "+finishNames[1][d.facade]+
        "      Dach   "+finishNames[2][d.roof]+"      Rahmen   "+finishNames[3][d.frame];
}

void Book::interiors()
{
    const auto& d=b.design;
    if(!d.custom || !d.valid(b)) return;
    const auto skin=exteriorDetails();
    for(const auto level:{Face::EG,Face::OG}) if(roomAvailable(b,level))
    {
        const int f=level==Face::OG;
        auto& p=page(f?"Grundriss im Obergeschoss":"Grundriss im Erdgeschoss",skin);
        p.box(38,128,519,32,fog);
        p.text(47,148,Text("Boden   ")+finishNames[4][d.floorStyle[f]]+"      Wände   "+finishNames[5][d.wallStyle[f]],10,249,ink,true);
        p.amount(548,148,"Haushalt gesamt   "+num(l.scheduledKWh(),0)+" kWh/Jahr*",242,green,true,10);
        const double scale=std::min(456./d.roomWidth,327./d.roomDepth);
        const double w=d.roomWidth*scale,h=d.roomDepth*scale;
        const double left=(595.-w)/2.,top=344.-h*.5;
        auto px=[&](double y){ return 297.5+y*scale; };
        auto py=[&](double x){ return top+(d.rear()-x)*scale; };
        auto block=[&](double x,double y,double dx,double dy,const char* tint)
        {
            p.box(px(y-dy),py(x+dx),2.*dy*scale,2.*dx*scale,tint);
        };
        p.box(left-3,top-3,w+6,h+6,ink);
        p.box(left,top,w,h,"0.989 0.984 0.967");
        const auto& door=living[9];
        p.box(px(door.lo),top+h,(door.hi-door.lo)*scale,3.2,white);
        if(twoStoreys(b))
        {
            const auto stair=apartment::stairs(d);
            const double sx=px(stair.lo),sy=py(stair.right);
            const double sw=(stair.hi-stair.lo)*scale,step=(stair.right-stair.left)*scale/11.;
            for(int i=0;i<11;++i) p.box(sx,sy+i*step,sw,step-.9,edge);
            p.box(sx,sy+4.*step,sw,2.*step,slate);
            p.text(sx+4.,sy+5.*step+2.7,"Treppe",8.,sw-7.,white,true);
        }
        const auto unit=b.unitAnchor();
        if(unit.face==level) for(int j=0;j<(b.luna()?2:b.stationCount());++j)
        {
            const double x=unit.u-b.house().front,y=unit.v+b.stationOffset(j);
            block(x,y,30.,49.,gold);
            p.text(px(y)-std::min(6.,scale*40.),py(x)+std::min(2.8,scale*15.),"G"+to_string(j+1),std::min(8.5,scale*44.),98.*scale,ink,true);
        }
        if(unit.face==level && b.hasACStore())
        {
            const double x=unit.u-b.house().front,y=b.acStoreAnchor().v;
            block(x,y,30.,49.,gold);
            p.text(px(y)-std::min(6.,scale*40.),py(x)+std::min(2.8,scale*15.),"AC",std::min(8.5,scale*44.),98.*scale,ink,true);
        }
        for(const auto& wall:d.walls) if(wall.floor==level)
        {
            block(wall.x,wall.y,wall.dx(),wall.dy(),slate);
            if(wall.door<=0.) continue;
            const double at=wall.start()+wall.door;
            const double gap=Partition::opening*.5;
            if(wall.alongX) block(at,wall.y,gap,wall.dy()+.5,white);
            else block(wall.x,at,wall.dx()+.5,gap,white);
        }
        std::vector<int> keys;
        for(int i=0;i<l.items();++i)
        {
            const auto& a=l.apps[i];
            if(a.floor!=level) continue;
            keys.push_back(i);
            block(a.x,a.y,a.dx(),a.dy(),a.furniture()?"0.88 0.84 0.77":mint);
            const int axis=a.turn%2,side=a.turn>=2?1:-1;
            block(a.x+(!axis?side*(a.dx()-2.):0.),a.y+(axis?side*(a.dy()-2.):0.),
                axis?a.dx():2.,axis?2.:a.dy(),a.furniture()?slate:green);
        }
        // Move tiny labels, never their objects, if two small appliances sit side by side.
        std::vector<std::pair<double,double>> labels;
        const int columns=keys.size()>48?4:3;
        const double pitch=columns==4?131.:175.;
        int n=0;
        for(const int i:keys)
        {
            const auto& a=l.apps[i];
            const double x=px(a.y),y=py(a.x);
            double best=1.e10,bx=x,by=y;
            for(int j=-12;j<=12;++j) for(int k=-10;k<=10;++k)
            {
                const double xx=std::clamp(x+14*j,left+7.,left+w-7.);
                const double yy=std::clamp(y+11*k,top+6.,top+h-6.);
                const double distance=(xx-x)*(xx-x)+(yy-y)*(yy-y);
                if(distance>=best || std::any_of(labels.begin(),labels.end(),[&](const auto& pair)
                    {return std::abs(pair.first-xx)<13. && std::abs(pair.second-yy)<10.;})) continue;
                best=distance; bx=xx; by=yy;
            }
            labels.emplace_back(bx,by);
            const char* hue=a.furniture()?slate:green;
            if(best>1.) p.stroke(x,y,bx,by,.75,hue);
            p.box(bx-6.,by-4.5,12.,9.,hue);
            p.amount(bx+4.,by+2.55,pad(i+1),9.,white,true,7.);
            const int col=n%columns,row=n/columns;
            const double tx=38.+pitch*col,ty=556.+row*(columns==4?11.8:13.);
            p.text(tx,ty,pad(i+1),8.8,14,hue,true);
            p.text(tx+17.,ty,appliances[a.kind],8.8,pitch-24.,ink);
            ++n;
        }
        p.box(38,527,8,8,green);
        p.text(51,534,"Elektrogerät",9.,87,slate);
        p.box(143,527,8,8,slate);
        p.text(156,534,"Möbel",9.,68,slate);
        p.amount(557,534,num(d.roomWidth*.01)+" × "+num(d.roomDepth*.01)+" m   /   Einrichtung am Berichtstag   /   Schema",339,slate,false,9.);
        if(n<=33)
        {
            int count=0;
            const double yearly=l.scheduledKWh(level);
            double power=0.;
            for(int i:keys) if(i<l.installed && !(l.ev.cfg.enabled && l.wallbox(i)))
            {
                ++count;
                if(l.on(i) && l.powered(i)) power+=l.apps[i].watts;
            }
            p.box(38,701,519,54,fog);
            p.text(47,718,"Geräte je Etage",9.,148,slate);
            p.text(217,718,"Leistung jetzt",9.,154,slate);
            p.text(382,718,"Bedarf ohne Grundlast*",9.,161,slate);
            p.text(47,742,to_string(count),14.,154,ink,true);
            p.text(217,742,num(power,0)+" W",14.,154,ink,true);
            p.text(382,742,num(yearly,1)+" kWh/Jahr",14.,161,green,true);
        }
        p.line(765);
        p.text(38,781,"* 365 Tage bei heutiger Nutzung, ohne Fahrstrom. Die Grundlast ist nur im Hauswert enthalten.",9.,519,slate);
    }
}
