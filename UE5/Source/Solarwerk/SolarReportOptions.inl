// A consistent extension of the planner's annual device comparison. Each row
// starts from a copy of the running household. Never commission a test option.
void Book::alternatives()
{
    if(!cost.valid) return;
    struct Variant
    {
        Text title,subtitle;
        economics::Delta impact;
    };
    std::vector<Variant> rows;
    auto push=[&](Text name,Text desc,const economics::Delta& impact)
    {
        if(impact.valid && std::abs(impact.before-cost.annual)<.005)
            rows.push_back({std::move(name),std::move(desc),impact});
    };
    // Give the option for one currently shadowed module precedence. The
    // real quote may instead require optimizing its entire mixed string.
    if(b.stringInverter())
    {
        double best=-1.;
        int chosen=-1;
        TigoOffer offer;
        for(int i=0;i<b.count;++i)
        {
            const auto candidate=g.tigoQuote(l,i);
            if(candidate.ready() && candidate.shaded>best)
            {
                best=candidate.shaded;
                chosen=i;
                offer=candidate;
            }
        }
        if(chosen>=0)
            push(to_string(offer.quantity)+" × Tigo TS4-A-O 725 W",
                 Text("Auswahl ab Modul ")+pad(chosen+1)+(offer.quantity>1?"   /   als Gruppe":"   /   Einzelmodul"),
                 cache.tigo(g,g.settledPolicy,l,offer));
    }
    const int count=g.upgradeCount();
    // Keep an explicitly configured batch visible even if its catalogue
    // position is beyond the first three example rows.
    const int selected=g.upgrade.packOffer>=0?g.upgrade.packOffer:
        g.replacement.confirmed?g.replacement.offer:g.panelPlanConfirmed()?count-1:-1;
    for(int pass=selected>=0?-1:0;pass<count && rows.size()<3;++pass)
    {
        if(pass>=0 && pass==selected) continue;
        const int i=pass<0?selected:pass;
        const auto q=g.upgradeOffer(i);
        if(!q.valid() || q.locked || q.dueCents>g.balanceCents) continue;
        if(q.addAC())
        {
            const auto& ac=acStores[q.acStore];
            push(ac.name,"AC-Speicher   /   "+num(q.afterWh*.001,3)+" kWh",cache.upgrade(g,g.settledPolicy,l,q));
            continue;
        }
        if(q.addPanel())
        {
            if(!g.panelPlanConfirmed()) continue;
            Text details=Text(locations[int(q.site)])+"   /   inklusive Montageset und Lieferung";
            if(q.yCents)
            {
                details+="   /   Y-Paare (+/-) ";
                if(q.y2) details+=to_string(q.y2)+" × 2 auf 1";
                if(q.y2 && q.y3) details+=" + ";
                if(q.y3) details+=to_string(q.y3)+" × 3 auf 1";
                details+="   "+cash(q.yCents);
            }
            push(to_string(q.quantity)+" × "+modules[q.panel],details,cache.upgrade(g,g.settledPolicy,l,q));
            continue;
        }
        const Text packs=to_string(q.newPacks())+" × "+q.packName();
        const Text name=q.extendAC()?packs+"   /   Max AC":q.expansion()?packs+"   /   Gerät "+to_string(q.station+1):Text(units[q.unit]);
        Text kind=q.expansion()?(q.quantity>1?"Zusatzakkus":"Zusatzakku"):
            q.pair()?Text(q.dockName())+(q.newDock()?" inklusive":" vorhanden"):"Tausch nach Gutschrift von "+cash(q.creditCents);
        if(q.extraPacks) kind+="   /   "+packs;
        push(name,kind+"   /   gesamt "+num(q.afterWh*.001,3)+" kWh",cache.upgrade(g,g.settledPolicy,l,q));
    }
    economics::Delta appliance;
    int example=-1;
    for(int i=0;i<l.installed;++i)
    {
        const auto& item=l.apps[i];
        if(item.mode==-1 || item.watts<=0 || (l.ev.cfg.enabled && l.wallbox(i))) continue;
        if(example<0 || l.apps[example].watts<item.watts) example=i;
    }
    if(example>=0)
    {
        auto off=l.apps[example]; off.mode=-1;
        appliance=cache.appliance(g,g.settledPolicy,l,off,example);
    }
    if(rows.empty() && !appliance.valid) return;
    auto& p=page("Was bringt die Nachrüstung?", "Jeweils eine Änderung für zwölf Monate ab "+stamp+"    /    Gleiche Last und Witterung");
    auto signedCash=[](double euros){ return (euros>=.005?"+":(euros<=-.005?"-":""))+euro(std::abs(euros)); };
    p.box(38,128,519,68,ink);
    p.text(51,149,"INSTALLIERT    /    "+num(b.storage()*.001,3)+" kWh",9,296,mint,true);
    p.text(51,177,unitName(b.unit,b.map0KW()),14,320,white,true);
    p.amount(544,149,"Ersparnis pro Jahr",157,white,false,10);
    p.amount(544,178,euro(cost.annual),157,mint,true,19);
    int top=209;
    if(rows.empty())
    {
        p.text(38,top+17,"Im aktuellen Budget steht kein passender Gerätewechsel zur Auswahl.",11,519,slate);
        top+=48;
    }
    for(const auto& row:rows)
    {
        const auto& d=row.impact;
        p.box(38,top,519,100,fog);
        p.box(38,top,3,100,d.annual>=.005?green:slate);
        p.text(51,top+21,row.title,12,339,ink,true);
        p.text(51,top+38,row.subtitle,9,349,slate);
        p.amount(544,top+18,"Änderung pro Jahr",137,slate,false,9);
        p.amount(544,top+38,signedCash(d.annual),139,d.annual>=.005?green:ink,true,14);
        p.box(51,top+49,493,.7,edge);
        auto detail=[&](int x,int w,const Text& label,const Text& value)
        {
            p.text(x,top+67,label,9,w,slate);
            p.text(x,top+87,value,11,w,ink,true);
        };
        const double change=cost.invested>0.?100.*(d.after/(cost.invested+d.cost)-d.before/cost.invested):0.;
        detail(51,76,"Zuzahlung",euro(d.cost));
        detail(132,80,"Ersparnis / Jahr",euro(d.after));
        detail(217,85,"Saldo im 1. Jahr",signedCash(d.net));
        detail(307,65,"Rendite",d.cost>0.?num(100.*d.annual/d.cost)+" %":"k. A.");
        detail(377,79,"Gesamtrendite",cost.invested>0.?(change>=.005?"+":"")+num(change)+" Pp.":"k. A.");
        detail(461,83,"Amortisation",d.years<0.?"Kein Rückfluss":num(d.years,1)+" Jahre");
        top+=110;
    }
    if(appliance.valid)
    {
        const auto& a=l.apps[example];
        top+=10;
        p.text(38,top+14,"Was kostet das Gerät im Haushalt?",14,519,ink,true);
        p.text(38,top+35,Text(appliances[a.kind])+"    /    "+to_string(a.watts)+" W    /    "+
               (a.mode==1?"Dauerbetrieb":"Zeitplan")+" im Vergleich zu ausgeschaltet",10,519,slate);
        p.box(38,top+49,519,61,fog);
        const char* labels[]={"Mehrverbrauch","Zusätzliche PV-Ersparnis","Änderung der Stromrechnung"};
        const Text values[]={energyValue(-appliance.loadDelta),signedCash(-appliance.annual),signedCash(-appliance.billDelta)};
        for(int i=0;i<3;++i)
        {
            const int x=51+i*159;
            p.text(x,top+69,labels[i],9,i==2?171:152,slate);
            p.text(x,top+95,values[i],13,152,ink,true);
        }
        p.text(38,top+128,"Ein höherer Eigenverbrauch kann die PV-Ersparnis und zugleich die Stromrechnung erhöhen.",9.5,519,slate);
    }
    p.line(710);
    p.text(38,727,"Vorschau ohne Bestellung. Der Saldo im ersten Jahr ist die zusätzliche Ersparnis abzüglich der Zuzahlung.",9.5,519,slate);
    p.text(38,743,"Rendite = zusätzliche Jahresersparnis / Zuzahlung. Die Amortisationszeit gilt nur für diese Zuzahlung.",9.5,519,slate);
    p.text(38,759,"Gesamtrendite zeigt die Änderung der jährlichen Ersparnis je investiertem Euro in Prozentpunkten (Pp.).",9.5,519,slate);
    p.text(38,775,"Ohne Finanzierung, Alterung und Montagekosten. Vor dem Kauf die elektrische Auslegung prüfen lassen.",9.5,519,slate);
}
