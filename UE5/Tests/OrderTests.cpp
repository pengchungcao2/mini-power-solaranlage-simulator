#include "../Source/Solarwerk/SolarModel.h"
#include "PVLegacyCases.h"
#include <cassert>
#include <cstdio>
#include <memory>

namespace
{
using namespace solar;
int projects=0, actions=0;

void pricing()
{
    static_assert(delivery::fee(39999)==0 && delivery::fee(40000)==0 && delivery::fee(80000)==0);
    static_assert(delivery::modulesGrams(0,40,Site::Tile)>1000000);
    static_assert(delivery::fee(70000,delivery::Contents::Mounts)==0);
    static_assert(delivery::fee(4300,delivery::Contents::Modules)==9900);
    Build single{Site::Tile,0,0,1};
    single.resetPose();
    const auto onePanel=quote(single,baseBudget);
    assert(onePanel.valid() && delivery::initialGrams(single)+onePanel.schedule.grams()<40000);
    assert(onePanel.freightCents()==9900);
    const int base=delivery::initialGrams(single);
    const double shortRun=900.,longRun=3500.;
    const int light=cablePlan(&shortRun,1).schedule.grams(),heavy=cablePlan(&longRun,1).schedule.grams();
    assert(light==1600 && heavy==6400 && base+light<40000 && base+heavy>40000);
    for(const int coil:{light,heavy}) assert(delivery::fee(base+coil,delivery::Contents::Modules)==9900);
    Build two{Site::Tile,0,0,2};
    two.resetPose();
    const auto invoice=quote(two,baseBudget);
    assert(invoice.valid() && invoice.freightCents()==9900);
    // The two mounting kits travel on the same pallet as the panels
    // and inverter. The freight is separate from all merchandise groups.
    assert(invoice.groups[1]==2*mountingPrices[int(Site::Tile)]);
    assert(invoice.total==invoice.groups[0]+invoice.groups[1]+invoice.groups[2]+invoice.groups[3]+9900);
    assert(!quote(two,invoice.total-1).affordable() && quote(two,invoice.total).affordable());
    assert(quote(two,baseBudget).total==invoice.total && invoice.remaining()==baseBudget-invoice.total);
    auto legacy=invoice;
    legacy.total-=9900;
    assert(legacy.freightCents()==0 && legacy.valid() && legacy.remaining()==invoice.remaining()+9900);
    static_assert(devicePrices[0]==10500 && devicePrices[1]==21900 && devicePrices[2]==76900 &&
        devicePrices[4]==146900 && devicePrices[5]==91900 && devicePrices[6]==89900 && devicePrices[7]==64900);
    static_assert(modulePrices[0]==7800 && modulePrices[2]==7000);
    static_assert(devicePrices[19]==devicePrices[0]+devicePrices[17]);
    const double shared[]={450.,550.}, longCut[]={3000.,2000.};
    const double split[]={1400.,1300.,1200.,1100.};
    const double twoLong[]={11000.,15000.}, tooLong[]={20001.};
    assert(cablePlan(shared,2).cents==3490);
    assert(cablePlan(longCut,2).cents==13990); // cannot splice two 25 m rolls
    const auto plan=cablePlan(split,4);
    assert(plan.cents==12980 && plan.packs[2]==2); // 14 + 11, 13 + 12
    const auto& s=plan.schedule;
    assert(s.rolls==2 && s.runs==4 && s.cutRoll[0]==s.cutRoll[3] && s.cutRoll[1]==s.cutRoll[2]);
    assert(s.cutRoll[0]!=s.cutRoll[1] && s.remaining(2,true)==0. && s.remaining(3,true)==0.);
    assert(cablePlan(twoLong,2).cents==93980);
    assert(cablePlan(tooLong,1).cents<0);
    for(const auto& reel:neut)
    {
        const double cut=reel.metres*100.;
        assert(cablePlan(&cut,1).cents==reel.cents);
    }
}

void checkBill(const Build& b,const Order& q)
{
    const int runs=b.grouped()?b.strings():b.count;
    const auto& s=q.schedule;
    assert(s.runs==runs && s.rolls>0 && s.rolls<=runs);
    double measured=0.;
    for(int i=0;i<runs;++i)
    {
        assert(s.cutRoll[i]>=0 && s.cutRoll[i]<s.rolls && s.cutCm[i]>0.);
        assert(std::abs(s.remaining(i,false)-s.cutCm[i]-s.remaining(i,true))<1.e-6);
        measured+=s.cutCm[i];
    }
    assert(std::abs(measured-q.measured)<1.e-6);
    const int mounting=b.fence()?1500:b.wall()?4200:b.balcony()?2990:4990;
    assert(q.groups[1]==mounting*b.count);
    int metres=0,dc=0,ac=0,connectors=0,mounts=0,stones=0,yPairs[4]{};
    for(int i=0;i<q.size;++i)
    {
        const auto& row=q.rows[i];
        assert(row.amount>0);
        if(row.kind==Supply::Mount)
        {
            mounts+=row.amount;
            assert(row.cents==row.amount*(b.tile()?4990:b.wall()?4200:2990));
        }
        else if(row.kind==Supply::Stone)
        {
            stones+=row.amount;
            assert(row.cents==row.amount*500);
        }
        else if(row.kind>Supply::Strap && row.kind<Supply::Device) assert(row.cents==0);
        if(row.kind==Supply::DC)
        {
            assert(!row.byLength());
            metres+=row.number*row.amount;
            dc+=row.cents;
        }
        if(row.kind==Supply::Connector) connectors+=row.amount;
        if(row.kind==Supply::YBranch)
        {
            assert((row.number==2 || row.number==3) && row.cable() && !row.byLength());
            assert(row.cents==row.amount*yPairCents(row.number));
            yPairs[row.number]+=row.amount;
        }
        if(row.kind==Supply::AC)
        {
            const auto lead=b.acLead(b.outletAnchor());
            if(row.byLength()) assert(lead.state==aclead::State::Fixed && row.cents==50*row.amount);
            else assert(lead.allowed() && row.number==lead.number() && row.amount==1 && row.cents==lead.cents);
            ac+=row.cents;
        }
    }
    assert(mounts==(b.fence()?0:b.count) && stones==(b.ballast()?4*b.count:0));
    int extra=0;
    if(b.groupedPV()) for(int i=0;i<b.count;++i)
        if(b.branchCount(b.lines[i].port%4)>1 && b.route(i).cm>Build::suppliedBranchCm) ++extra;
    assert(metres*100.+1.e-6>=q.measured && connectors==(runs+extra)*2);
    assert(std::abs(q.measured-b.purchasedWireLength())<1.e-6);
    assert(yPairs[2]==b.branchPairs(2) && yPairs[3]==b.branchPairs(3));
    const auto price=b.acLead(b.outletAnchor());
    assert(ac==(price.state==aclead::State::Fixed?50*b.legacyACHalfMetres(b.outletAnchor()):price.cents));
    assert(dc>0 && q.groups[3]==dc+ac+connectors*279+yPairs[2]*990+yPairs[3]*1490);
}

void commission(Game& g)
{
    assert(g.paid && g.smartPage==0 && !g.switchMeter() && !g.meterAction(-1));
    assert(g.use(true,1.,true)==Result::Inactive);
    assert(g.meterAction(1) && g.meterAction(-1) && g.smartPage==0);
    for(int p=0;p<3;++p) assert(g.smartPage==p && g.meterAction(1));
    assert(!g.meterAction(2) && g.meterPending() && g.wrongReading);
    assert(g.meterAction(1) && !g.meterPending() && !g.wrongReading && !g.meterAction(1));
}

void insertAC(Game& g)
{
    assert(!g.meterPending() && g.acView() && !g.ac.seated() && g.links==g.routeCount());
    ACInput input;
    input.direction=1;
    for(int i=0;i<80 && !g.ac.seated();++i) assert(!g.operateAC(1./60.,input));
    assert(g.ac.seated() && !g.live());
    for(int i=0;i<110 && !g.live();++i) g.operateAC(1./60.,{});
    assert(g.ac.tested() && g.step==Step::Monitor && g.phone);
}
void complete(Game& g)
{
    for(int k=0;k<256 && !g.live();++k)
    {
        ++actions;
        if(g.meterPending()) commission(g);
        else if(g.acView()) insertAC(g);
        else if(g.step==Step::Climb)
        {
            g.climb(g.cfg.rungs());
            assert(!g.editing);
        }
        else if(g.step==Step::Rising) g.tick(3.5);
        else
        {
            if(g.wallTravel>0.) g.tick(1.);
            if(g.step==Step::Align) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            if(g.fastening() && !g.driver && !g.cfg.fence()) g.tool();
            assert(g.use(true,1.,true)==Result::Ok);
        }
    }
    assert(g.step==Step::Monitor && g.phone && g.links==g.cfg.count+1);
    assert(g.smartPage==(g.cfg.needsMeter()?4:0) && !g.meterPending() && !g.meterAction(1));
    assert(g.bench.run==g.receipt.schedule.runs && !g.bench.open());
    if(g.cfg.roof()) assert(g.ladderSet && !g.holdingLadder && g.rung==g.cfg.rungs());
    assert(g.reply(g.requiredReply())==Result::Ok);
    if(g.cfg.park()) for(int i=0;i<12;++i) assert(g.manage(1));
    assert(g.finished() && g.celebration>0. && g.review.model==g.cfg.panel);
    assert(g.year()>0. && g.usedYear()<=g.year()+.01);
    const auto& r=g.review;
    const int panel=r.model;
    const auto& end=r.ledger.back();
    // DC-coupled charging above the inverter ceiling is counted separately.
    // Keep the AC-only comparison to the measured curve below.
    assert(end.used>0. && end.captured>=0. && end.used<=end.ac+end.captured+.001);
    assert(end.feed<=end.ac+.001);
    assert(std::abs(r.windowWh[panel]*.001-end.ac)<1.e-7);
    assert(std::abs(r.ledger.front().stored-end.stored)<1.e-7);
    for(int minute=0;minute<=1440;minute+=60)
    {
        const auto& curve=r.curves[panel];
        assert(std::abs(r.ledger[minute].ac-curve.wattHours(curve.ac,0.,minute/60.)*.001)<1.e-7);
    }
    g.tick(4.);
    assert(g.celebration==0.);
}

void project(Site site,int panel,int unit,bool isFree)
{
    Game g;
    g.cfg=Build{site,panel,unit,site==Site::Fence?1:unit?4:2};
    if(g.cfg.balcony()) g.cfg.count=std::min(g.cfg.count,g.cfg.maxCount());
    const bool meter=unit>=2;
    g.cfg.meterLan=!meter; // stale selection must not follow a switch to an HMS
    g.budgetCents=isFree?baseBudget:largeBudget;
    g.plan(isFree);
    assert(g.stage==Stage::BuildPlan && g.editing && g.freePlay==isFree && !g.cfg.emptyLot);
    assert(g.use(true,1.,true)==Result::Inactive && !g.openBox() && !g.approveOrder());
    const int initial=g.budgetCents;
    assert(g.reviewOrder() && g.stage==Stage::Order && !g.editing);
    assert(!g.reviewOrder() && g.balanceCents==initial && !g.paid);
    const auto fullPrice=g.receipt.total;
    const auto originalSensor=meterprice::initial(g.cfg);
    assert(g.cfg.needsMeter()==meter && g.receipt.hasMeter()==meter);
    assert(g.switchMeter()==meter && g.receipt.meterLan==meter);
    assert(g.receipt.total==fullPrice-originalSensor.extra+meterprice::initial(g.cfg).extra);
    if(meter)
    {
        g.cfg.meterLan=false;
        assert(!g.approveOrder());
        g.cfg.meterLan=true;
    }
    else assert(!g.cfg.meterLan);
    assert(g.reviseOrder() && g.editing);
    if(isFree) assert(g.switchMeter(-1)==meter);
    assert(g.cfg.solixMeter()==(isFree && (unit==2 || unit==4)));
    for(int k=0;k<g.cfg.count;++k) g.cfg.move(k,0.,g.cfg.balcony()?-.5:-3.);
    g.cfg.move(g.cfg.count,0.,4.);
    g.cfg.switchPort(0,1);
    const auto at=g.cfg.center(0),device=g.cfg.unitPos();
    const auto length=g.cfg.wireLength();
    assert(g.reviewOrder() && g.receipt.valid() && g.receipt.unit==unit && g.receipt.panel==panel);
    assert(std::abs(g.receipt.measured-length)<1.e-6);
    int total=0;
    for(int sum:g.receipt.groups) { assert(sum>0); total+=sum; }
    const int shipping=panel==3?(g.cfg.count<8?7900:0):(g.cfg.count<10?9900:0);
    assert(total+shipping==g.receipt.total && g.receipt.freightCents()==shipping);
    checkBill(g.cfg,g.receipt);
    int paired=0, acLines=0, meters=0;
    for(int i=0;i<g.receipt.size;++i)
    {
        const auto row=g.receipt.rows[i];
        if(row.kind==Supply::SmartMeter)
        {
            const auto chosen=isFree?meterchoice::next(unit,-1):meterchoice::Id::ShellyPro;
            assert(row.amount==1 && row.cents==meterprice::lookup(unit,chosen).separate() &&
                   row.number==int(chosen) && !row.cable());
            ++meters;
        }
        paired+=int(row.kind==Supply::Inverter);
        acLines+=int(row.kind==Supply::AC);
    }
    const auto quoted=g.cfg.acLead(g.cfg.outletAnchor());
    assert(quoted.allowed() && meters==int(meter) && paired==int(unit==6));
    assert(acLines==int(quoted.state==aclead::State::Fixed || quoted.number()>0));
    assert(!g.skipDelivery() && !g.paid);
    assert(g.approveOrder() && !g.approveOrder() && !g.reviseOrder());
    const int balance=initial-total-g.receipt.freightCents();
    assert(g.stage==Stage::Delivery && g.paid && g.balanceCents==balance);
    for(double progress:{0.,.5,.9999})
    {
        auto copy=std::make_unique<Game>(g);
        auto& delivered=*copy;
        delivered.tick(progress*freightSeconds);
        assert(delivered.skipDelivery() && !delivered.skipDelivery());
        assert(delivered.stage==Stage::Unpack && delivered.freightT==1. && !delivered.skippedInstallation);
        delivered.tick(60.);
        assert(delivered.paid && delivered.balanceCents==balance && delivered.receipt.total==g.receipt.total);
        assert(!delivered.boxes && !delivered.opening && !delivered.beginInstallation() && !delivered.skipInstallation());
        assert(!delivered.approveOrder() && !delivered.finished() && delivered.openBox());
        assert(delivered.boxes==1 && !delivered.skipDelivery());
    }
    g.tick(25.95);
    assert(g.stage==Stage::Delivery && !g.openBox());
    g.tick(.05);
    assert(g.stage==Stage::Unpack && g.freightT==1. && g.opening==0.);
    for(int i=0;i<4;++i)
    {
        assert(g.openBox() && !g.openBox());
        g.tick(.4);
        assert(g.opening==i+.5 && !g.openBox() && !g.beginInstallation());
        g.tick(.4);
        assert(g.opening==i+1. && g.use(true,1.,true)==Result::Inactive);
    }
    assert(!g.openBox());
    g.tick(300.);
    assert(g.stage==Stage::Unpack && g.opening==4. && g.beginInstallation() && !g.beginInstallation());
    assert(g.stage==Stage::Work && !g.editing && g.elapsed==0.);
    assert((g.cfg.center(0)-at).size()==0. && (g.cfg.unitPos()-device).size()==0.);
    assert(g.cfg.lines[0].port==1 && g.cfg.wireLength()==length);
    g.beginLayout();
    assert(!g.editing);
    complete(g);
    assert(g.balanceCents==balance && !g.approveOrder());
    g.reset();
    assert(!g.delivering() && !g.paid && !g.boxes && !g.opening && g.step==Step::Select);
    ++projects;
}

void homes()
{
    int completed=0;
    for(int h:{0,1,2,4}) for(int step=-2;step<=8;++step)
    {
        Game g;
        auto& b=g.cfg;
        b.dwelling(h);
        b.heightStep=step;
        b.unit=b.roof()?4:0;
        b.count=b.roof()?4:2;
        g.plan(true);
        assert(b.style()==h && b.layoutOK() && b.wireLength()>0.);
        const auto south=g.year();
        const auto length=b.wireLength();
        b.headingDeg=180;
        assert(g.year()>0. && g.year()<south && length==b.wireLength());
        b.headingDeg=(completed%8)*45;
        assert(g.reviewOrder() && g.approveOrder());
        g.tick(26.);
        for(int i=0;i<4;++i){ assert(g.openBox());g.tick(boxSeconds); }
        assert(g.beginInstallation());
        assert(g.stage==Stage::Work);
        complete(g);
        ++completed;
    }
    std::printf("Passed %d dwelling and height combinations including power by orientation.\n",completed);
}

void arrays()
{
    int quoted=0, affordable=0, indoor=0;
    for(int site=0;site<int(Site::Park);++site)
    {
        Build b;
        b.assignJob(site);
        for(int panel=0;panel<panelCount;++panel)
        {
            b.panel=panel;
            for(int n=1;n<=b.maxCount();++n)
                for(bool pack:{false,true})
                {
                    b.count=n;
                    b.unit=b.large()?b.hybrid(pack):pack?2:n>2?1:0;
                    b.resetPose();
                    assert(b.seedACLead());
                    const auto order=quote(b,baseBudget);
                    assert(order.valid() && order.size<=int(std::size(order.rows)));
                    checkBill(b,order);
                    int included=0;
                    for(int j=0;j<order.size;++j) if(order.rows[j].kind==Supply::SmartMeter) ++included;
                    assert(included==int(pack || b.large()));
                    assert(std::abs(order.measured-b.wireLength())<1.e-6);
                    ++quoted;
                    affordable+=int(order.affordable());
                    if(b.large())
                    {
                        assert(b.acLimitW()>=b.watts()*n && (b.storage()>0.)==pack);
                        double cuts[maxDCRuns]{};
                        int dc=0, tails=0;
                        for(int i=0;i<n;++i)
                        {
                            const auto w=b.route(i);
                            assert(w.valid && (b.wireFinish(i)-w.points[w.size-1]).size()<1.e-6);
                            cuts[i*b.strings()/n]+=w.cm;
                            if((i+1)*b.strings()/n!=i*b.strings()/n) ++tails;
                            else assert((b.wireFinish(i)-b.wireStart(i+1)).size()<1.e-6);
                        }
                        assert(tails==b.strings());
                        for(int i=0;i<order.size;++i)
                            if(order.rows[i].kind==Supply::DC) dc+=order.rows[i].cents;
                        assert(dc==cablePlan(cuts,b.strings()).cents);
                    }
                    for(auto face:{Face::EG,Face::OG}) if(b.has(face))
                    {
                        b.mount={face,b.house().front+250.,287.};
                        assert(!b.unitOK()); // the coffee table
                        b.mount={face,b.house().front+415.,287.};
                        assert(b.layoutOK() && b.wireLength()>0.);
                        const auto wire=b.route(n-1);
                        assert(wire.valid && wire.indoorFrom>0 && wire.indoorFrom<wire.size-1);
                        const auto house=b.house();
                        const auto a=wire.points[wire.indoorFrom-1],z=wire.points[wire.indoorFrom];
                        assert(std::abs(a.z-b.surface(b.mount).z-3.)<1.e-6 && std::abs(z.z-a.z)<1.e-6);
                        assert(std::abs((z-a).size()-6.)<1.e-6);
                        assert((a.x==house.front-3. && z.x==house.front+3.) ||
                               (a.x==house.back+3. && z.x==house.back-3.) ||
                               (std::abs(a.y)==house.halfWidth+3. && std::abs(z.y)==house.halfWidth-3.));
                        ++indoor;
                    }
                }
            b.count=b.maxCount()+1;
            assert(!quote(b,baseBudget).valid());
        }
    }
    std::printf("PASS: %d layouts and quotes, %d within budget, %d indoor cable routes\n",quoted,affordable,indoor);
}

void multiOrders()
{
    int total=0;
    for(auto site:{Site::Tile,Site::Flat,Site::Garden})
    for(int id:{2,4,16})
    for(int n=4;n<=13;++n)
    {
        Game g;
        auto& b=g.cfg;
        b.assignJob(int(site));
        if(n>b.maxCount()) continue;
        b.panel=0;
        b.count=n;
        b.unit=id;
        b.configureStations();
        if(n>(id==2?8:12)) { assert(!quote(b,baseBudget).valid()); continue; }
        g.plan(true);
        assert(b.count==n && b.stationCount()==1 && b.groupedPV()==(n>4));
        assert(b.dock==-1 && b.storage()==batteryWh[id] && b.acLimitW()==800.);
        assert(b.strings()==4 && b.layoutOK() && b.bestChannels());
        b.switchPort(0,1);
        const bool oldOrder=id!=2 && n>8;
        if(oldOrder) pvlegacy::reviewOld(g);
        else assert(g.reviewOrder());
        const auto& bill=g.receipt;
        checkBill(b,bill);
        assert(bill.groups[2]==devicePrices[id]+(id==2?7390:id==4?2990:0));
        int units=0,hubs=0;
        for(int i=0;i<bill.size;++i)
        {
            const auto& line=bill.rows[i];
            if(line.kind==Supply::Device) units+=line.amount;
            if(line.kind==Supply::Dock) hubs+=line.amount;
        }
        assert(units==1 && hubs==0);
        int groupSize[4]{};
        unsigned sockets=0;
        for(int i=0;i<n;++i)
        {
            const int s=b.stationFor(i), local=b.inputFor(i);
            assert(s==0 && local>=0 && local<4 && ++groupSize[local]<=(id==2?2:3));
            assert(g.leadPort(i)==local && routing::successor(b,b.lines[i].port)==-1);
            const auto socket=b.unitAt(-3.,(local-1.5)*9.,68.);
            const bool common=routing::tail(b,b.lines[i].port);
            if(common)
            {
                assert(!(sockets&(1u<<local)));
                sockets|=1u<<local;
            }
            const auto wire=b.route(i);
            const bool split=b.branchCount(local)>1;
            const auto expected=split?b.branchPoint(local):socket;
            assert(wire.valid && (wire.points[wire.size-1]-expected).size()<1.e-6);
            if(split)
            {
                const auto trunk=b.trunk(local);
                assert(trunk.valid && (trunk.points[0]-expected).size()<1.e-6);
                assert((trunk.points[trunk.size-1]-socket).size()<1.e-6);
                const auto state=g.stage;
                const auto step=g.step;
                const int links=g.links;
                g.stage=Stage::Work; g.step=Step::Link; g.links=0;
                const auto tip=routing::branchPoint(b,b.lines[i].port);
                assert((tip-g.socketAt(i)).size()<1.e-6);
                g.links=n;
                assert((tip-g.socketAt(i)).size()>15.);
                g.stage=state; g.step=step; g.links=links;
            }
            if(id==2 || id==4){
                // Retain the original cable-length contract above, but
                // commission both poles at the actual side of the battery.
                const double x=id==4?9.72:6.92;
                const double z=id==4?15.65+33.85*(.725-local*.147):19.65+26.25*(.804-local*.192);
                const auto pair=routing::solixPort(b,i);
                assert((g.socketAt(i)-b.unitAt(x,-24.61,z)).size()<1.e-6);
                assert((g.socketAt(i,3.65)-b.unitAt(x,-28.26,z)).size()<1.e-6);
                assert((pair.seat(b,1)-pair.seat(b,-1)).size()>3.);
                assert(pair.ways==int(b.groupedPV()));
                assert((pair.inlet(b)-g.socketAt(i)).size()<1.e-6);
                assert((pair.inlet(b,1)-pair.inlet(b,-1)).size()>2.5);
            }else assert((g.socketAt(i)-socket).size()<1.e-6);
        }
        assert(sockets==15);
        if(oldOrder) pvlegacy::deliverOld(g);
        else assert(g.approveOrder());
        g.tick(freightSeconds);
        for(int i=0;i<4;++i) { assert(g.openBox()); g.tick(boxSeconds); }
        assert(g.beginInstallation());
        for(int k=0;k<256 && !g.live();++k)
        {
            if(g.meterPending()) commission(g);
            else if(g.acView()) insertAC(g);
            else if(g.step==Step::Climb) g.climb(b.rungs());
            else if(g.step==Step::Rising) g.tick(3.5);
            else if(g.step==Step::Align && !g.aligned()) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            else if(g.step==Step::Link && g.links==n) { assert(g.beginPlug()); g.advancePlug(1.); }
            else if(g.batchable()) assert(g.crew()>0);
            else
            {
                if(g.fastening() && !g.driver) g.tool();
                assert(g.use(true,4.,true)==Result::Ok);
            }
        }
        assert(g.live() && g.seatedPorts==sockets && g.bench.run==4 && g.bench.run==bill.schedule.runs);
        assert(g.reply(g.requiredReply())==Result::Ok && g.finished());
        assert(g.beginUpgrade() && g.upgradeCount()>0);
        ++total;
    }
    std::printf("PASS: %d single-head orders, four parallel groups, no forced hub, measured runs, sockets and upgrades\n",total);
}

void microAndHuaweiOrders()
{
    int total=0;
    for(int id:{17,18,19,20,21})
    for(int n:{1,3,4,5,6,7,8,9,12,13,16,24,32,40})
    {
        Game g;
        auto& b=g.cfg;
        b.assignJob(int(Site::Tile));
        b.panel=0; b.count=n; b.unit=id;
        b.configureStations();
        const bool pair=id==18 || id==19, hybrid=id>=20;
        const bool valid=hybrid?n>=12:pair?n>=4 && n<=(id==18?8:6):n<=4;
        if(!valid) { assert(!quote(b,baseBudget).valid()); continue; }
        b.meterLan=true;
        g.plan(true);
        assert(b.count==n && b.dualHMS()==pair && b.needsMeter()==hybrid && b.stationCount()==(pair?2:1));
        assert(b.storage()==(id==21?13800:0) && b.acLimitW()==(hybrid?15000:800));
        assert(b.layoutOK() && b.bestChannels());
        b.switchPort(0,-1);
        assert(g.reviewOrder());
        const auto& bill=g.receipt;
        assert(bill.hasMeter()==hybrid && bill.groups[2]==devicePrices[id]+(id==20?12990:0));
        assert(!bill.meterLan && bill.meterModel()==(hybrid?meterchoice::Id::Dtsu:meterchoice::Id::Legacy));
        assert(b.meterSwitchable()==(id==20));
        checkBill(b,bill);
        int units=0,small=0;
        for(int i=0;i<bill.size;++i)
        {
            const auto& row=bill.rows[i];
            assert(row.kind!=Supply::Dock);
            if(row.kind==Supply::Device)
            {
                units+=row.amount;
                if(pair && row.number==0) small+=row.amount;
                if(pair) assert(row.number==0 || row.number==17);
            }
        }
        assert(units==b.stationCount() && small==int(id==19));
        unsigned sockets=0;
        bool seen[2][4]{};
        for(int i=0;i<n;++i)
        {
            if(!routing::tail(b,b.lines[i].port)) continue;
            const int s=b.stationFor(i), local=hybrid?g.leadPort(i):b.inputFor(i);
            const int ports=b.stationInputs(s);
            assert(local>=0 && local<ports && !seen[s][local]);
            seen[s][local]=true;
            const unsigned socket=1u<<g.leadPort(i);
            assert(!(sockets&socket));
            sockets|=socket;
            auto expected=b.unitAt(-3.,b.stationOffset(s)+(local-.5*(ports-1))*9.,68.);
            if(b.microPV()){
                const auto jack=routing::hmsTail(b,b.lines[i].port);
                assert(jack.pin==local && jack.model==b.stationUnit(s));
                assert(jack.sign()==(local<ports/2?-1.:1.));
                assert((jack.at(b,-1)-jack.at(b,1)).size()>2.5);
                expected=jack.at(b);
                assert((g.socketAt(i,3.7)-jack.at(b,0,3.7)).size()<1.e-6);
            }
            assert((g.socketAt(i)-expected).size()<1.e-6);
            const auto wire=b.route(i);
            assert(wire.valid && (wire.points[wire.size-1]-expected).size()<1.e-6);
        }
        assert(g.approveOrder());
        g.tick(freightSeconds);
        for(int i=0;i<4;++i) { assert(g.openBox()); g.tick(boxSeconds); }
        assert(g.beginInstallation());
        for(int k=0;k<256 && !g.live();++k)
        {
            if(g.meterPending()) commission(g);
            else if(g.acView()) insertAC(g);
            else if(g.step==Step::Climb) g.climb(b.rungs());
            else if(g.step==Step::Rising) g.tick(3.5);
            else if(g.step==Step::Align && !g.aligned()) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
            else if(g.step==Step::Link && g.links==n) { assert(g.beginPlug()); g.advancePlug(1.); }
            else if(g.batchable()) assert(g.crew()>0);
            else
            {
                if(g.fastening() && !g.driver) g.tool();
                assert(g.use(true,4.,true)==Result::Ok);
            }
        }
        assert(g.live() && g.seatedPorts==sockets && g.bench.run==bill.schedule.runs);
        assert(g.reply(g.requiredReply())==Result::Ok && g.finished());
        ++total;
    }
    std::printf("PASS: %d micro and Huawei orders, dual independent MPPT, AC limits and meter contents\n",total);
}

void fullRoof(int count,bool pack)
{
    Game g;
    auto& b=g.cfg;
    b.assignJob(int(Site::Tile));
    b.count=count;
    b.panel=2;
    b.unit=b.hybrid(pack);
    g.plan(true);
    if(pack) b.mount={Face::EG,b.house().front+355.,0.};
    assert(g.reviewOrder() && g.receipt.affordable());
    assert(g.approveOrder() && !g.approveOrder());
    g.tick(freightSeconds);
    for(int i=0;i<4;++i) { assert(g.openBox()); g.tick(boxSeconds); }
    assert(g.beginInstallation());
    for(int k=0;k<256 && !g.live();++k)
    {
        if(g.meterPending()) commission(g);
        else if(g.acView()) insertAC(g);
        else if(g.step==Step::Climb)
        {
            g.climb(b.rungs());
            assert(g.rig.size>64 && g.rig.size==int(g.rig.pieces.size()));
        }
        else if(g.step==Step::Link && !g.links)
        {
            assert(g.chooseLead(count-1) && g.use(true,1.,true)==Result::Ok);
            assert(g.linked(count-1) && !g.linked(0));
        }
        else if(g.step==Step::Rising) g.tick(3.5);
        else if(g.step==Step::Align && !g.aligned()) g.adjust(-g.shiftU,-g.shiftV,-g.skew);
        else if(g.batchable()) assert(g.crew()>0);
        else
        {
            if(g.fastening() && !g.driver) g.tool();
            assert(g.use(true,4.,true)==Result::Ok);
        }
    }
    assert(g.links==count+1 && g.linkedMask==(1ULL<<count)-1);
    assert(g.reply(g.requiredReply())==Result::Ok && g.finished());
    auto& r=g.review;
    for(auto policy:{Policy::Self,Policy::Reserve,Policy::Direct})
    {
        g.meter.policy=policy;
        r.hour=13.;
        r.display(b,g.meter);
        const auto ac=r.now[r.model];
        assert(ac>800. && ac<=b.acLimitW());
        double sum=0.;
        for(int i=0;i<count;++i) { assert(r.moduleWh[i]>0.); sum+=r.module[i]; }
        assert(std::abs(sum-r.limited-ac)<1.e-6);
        assert(std::abs(r.windowWh[r.model]*.001-r.ledger.back().ac)<1.e-7);
        assert(std::abs(r.ledger.front().stored-r.ledger.back().stored)<1.e-6);
        for(const auto& row:r.ledger)
        {
            const double cap=policy==Policy::Direct?0.:b.storage();
            assert(row.stored>=cap*(policy==Policy::Reserve?.8:.1)-1.e-6 && row.stored<=cap+1.e-6);
        }
    }
    if(pack) assert(b.usedYear(Policy::Self)>b.usedYear(Policy::Reserve) && b.usedYear(Policy::Reserve)>b.usedYear(Policy::Direct));
    std::printf("PASS: %d Ulica modules, %.0f W AC, %.0f Wh, %.2f EUR, %.2f m DC, %.1f kWh/year\n",
        count,b.acLimitW(),b.storage(),g.receipt.total*.01,g.receipt.measured*.01,g.year());
}

void accessAndCut()
{
    Game g;
    g.cfg.assignJob(int(Site::Tile));
    g.start();
    assert(g.step==Step::Guard && g.use(true,0.,true)==Result::Ok);
    assert(g.step==Step::Ladder && !g.holdingLadder && !g.ladderSet);
    assert((g.target()-Game::ladderStore()).size()==0. && g.distance()<g.range());
    assert(g.use(true,0.,true)==Result::Ok && g.holdingLadder && g.carrying());
    assert(g.distance()>g.range() && g.use(false,0.,true)==Result::OutOfReach);
    g.climb(2.);
    assert(g.rung==0.);
    g.walk({295.,-116.,0.});
    assert(g.distance()<g.range() && g.use(true,0.,true)==Result::Ok);
    assert(!g.holdingLadder && g.ladderSet && g.step==Step::Ladder);
    assert(g.use(true,0.,false)==Result::Inactive && g.use(true,0.,true)==Result::Ok && g.step==Step::Climb);
    g.climb(1.);
    assert(g.rung==1.);

    CableBench work;
    work.phase=CableBench::Tools;
    work.choose(4);
    assert(work.advance(2,1.,true)==Result::Wrong && work.phase==CableBench::Tools);
    work.choose(6);
    for(int i=0;i<3;++i) assert(work.advance(2,1.,true)==Result::Ok);
    assert(work.crimping() && !work.run);
    assert(work.advance(2,.25,true)==Result::Ok && work.pressure>0. && work.crimping());
    assert(work.advance(2,.32,false)==Result::Ok && work.phase==CableBench::Housing);
    assert(work.advance(2,.6,false)==Result::Inactive);
    assert(work.advance(2,1.,true)==Result::Ok && work.phase==CableBench::Test);
    assert(work.advance(2,1.,true)==Result::Ok && work.run==2 && !work.open());
    assert(work.advance(2,1.,true)==Result::Inactive);
}

void gates()
{
    Game g;
    g.budgetCents=100;
    g.plan(false);
    assert(g.reviewOrder() && !g.receipt.affordable() && !g.approveOrder() && g.balanceCents==100);
    g.budgetCents=baseBudget;
    g.cfg=Build{Site::Garden,0,4,4};
    g.plan(true);
    g.cfg.lines[1].port=0;
    assert(!g.reviewOrder());
    g.cfg.lines[1].port=1;
    assert(g.reviewOrder());
    g.cfg.move(1,1.,0.);
    assert(!g.approveOrder() && !g.paid);
    assert(g.reviseOrder() && g.reviewOrder() && g.approveOrder());
    g.tick(3.);
    g.reset();
    assert(!g.delivering() && !g.paid && !g.freightT);
    Career c;
    c.coins=1000;
    for(int i=0;i<deviceCount;++i) assert(c.deviceReady(i));
    assert(!c.deviceReady(-1) && !c.deviceReady(deviceCount) && !c.parkReady());
    assert(!c.purchase(5) && !c.purchase(6) && !c.purchase(7) && !c.purchase(8));
    for(int i:Career::catalogue)
    {
        if(i>Career::parkPass) assert(!c.purchase(i) && !c.owns(i));
        else assert(c.purchase(i) && !c.purchase(i));
    }
    assert(c.coins==557 && c.parkReady());
    for(int i=0;i<deviceCount;++i) assert(c.deviceReady(i));
    c.tools=6;
    assert(c.owns(3) && c.deviceReady(3) && !c.purchase(8) && !c.parkReady());
    c.tools=511;
    c.coins=249;
    assert(!c.parkReady() && !c.purchase(Career::parkPass) && c.coins==249 && c.tools==511);
    ++c.coins;
    assert(c.purchase(Career::parkPass) && c.parkReady() && !c.coins && c.tools==1023);
    Career rewards;
    assert(rewards.award(Site::Fence,69,1000.,true)==0);
    assert(rewards.award(Site::Fence,70,1000.,true)==379);
    assert(rewards.award(Site::Fence,92,1000.,true)==0);
    assert(rewards.unlocked()==0 && rewards.credited[0]==0 && rewards.studio[0]==379);
    assert(rewards.award(Site::Fence,100,1200.,true)==76);
    assert(rewards.award(Site::Fence,70,1000.)==379 && rewards.unlocked()==1);
    assert(rewards.coins==834 && rewards.credited[0]==379 && rewards.studio[0]==455);
    assert(rewards.purchase(0) && !rewards.purchase(5) && rewards.deviceReady(5) && rewards.coins==796);
    Build home{Site::Garden};
    Career legacy;
    legacy.restoreEquipment(511,-1);
    assert(!legacy.parkReady() && !legacy.preparePark(home) && home.site==Site::Garden);
    legacy.restoreEquipment(2,7);
    assert(legacy.parkReady() && legacy.owns(3) && legacy.preparePark(home) && home.park());
    legacy.best[int(Site::Park)]=85;
    legacy.restoreEquipment(0,-1);
    assert(legacy.parkReady() && !legacy.unlocked());
}

void parkSeason()
{
    Career c;
    Game g;
    c.coins=250;
    assert(c.purchase(Career::parkPass) && c.parkReady() && c.preparePark(g.cfg));
    assert(g.cfg.park() && g.cfg.count==4 && !c.coins);
    g.plan(false);
    assert(g.cfg.layoutOK() && g.reviewOrder() && g.receipt.total>0 && g.approveOrder());
    assert(g.balanceCents==g.budgetCents-g.receipt.total);
    g.tick(26.);
    for(int k=0;k<4;++k){ assert(g.openBox());g.tick(boxSeconds); }
    assert(g.beginInstallation());
    complete(g);
    assert(g.farm.sold>0. && g.farm.month==12);
    const double first=g.farm.sold;
    assert(g.nextParkYear() && !g.nextParkYear());
    assert(g.manage(2,10) && g.farm.month==0 && g.farm.groups==11);
    assert(g.manage(4) && !g.manage(5,1000));
    assert(g.manage(1) && g.farm.month==1);
    auto h=g;
    assert(g.manage(6));
    for(int i=1;i<12;++i) assert(h.manage(1));
    assert(h.farm.stored==g.farm.stored && h.farm.sold==g.farm.sold && h.farm.budget==g.farm.budget);
    assert(g.finished() && g.farm.sold>first);
    for(int y=0;y<8;++y){
        assert(g.nextParkYear() && g.manage(3) && g.manage(6));
    }
    assert(g.nextParkYear() && g.manage(5) && g.manage(2) && g.manage(2));
    assert(g.farm.month==0 && g.farm.groups==13 && g.farm.containers==1 && g.farm.cabinets==2 && g.farm.years==10);
    std::printf("PASS: permanent park pass, paid installation, %.1f kWh first year, %d active panels\n",first,g.farm.groups*600);
}
}

void meterOptions()
{
    using namespace solar;
    using meterchoice::Id;
    using meterchoice::Match;
    for(int unit:{2,4,solarbankMaxUnit})
    {
        assert(meterchoice::next(unit,-1)==Id::Solix2);
        for(int dock:{-1,0})
        {
            for(Id id:{Id::ShellyPro,Id::Shelly})
                assert(meterchoice::compatibility(unit,dock,id)==Match::Conditional && meterchoice::allowed(unit,dock,id));
            for(Id id:{Id::Shelly400,Id::Shelly63})
                assert(meterchoice::compatibility(unit,dock,id)==Match::Incompatible && !meterchoice::allowed(unit,dock,id));
        }
    }
    // Keep the 2400 AC and AC+ cases distinct, including their meter lists.
    for(Id id:{Id::Shelly400,Id::Shelly63})
    {
        assert(meterchoice::compatibility(meterchoice::profile(1,1),-1,id)==Match::Unverified);
        assert(meterchoice::compatibility(meterchoice::profile(1,2),-1,id)==Match::Compatible);
        assert(meterchoice::compatibility(meterchoice::profile(1,0),-1,id)==Match::Unverified);
    }
    assert(meterchoice::compatibility(16,-1,Id::ShellyPro)==Match::Conditional);
    assert(meterchoice::evidence(solarbankMaxUnit,-1,-1,Id::ShellyPro)==Match::Unverified);
    assert(meterchoice::evidence(1,solarbankMaxAC,-1,Id::ShellyPro)==Match::Conditional);
    assert(meterchoice::compatibility(16,-1,Id::EcoShelly)==Match::Compatible);
    assert(meterchoice::compatibility(7,-1,Id::Tibber)==Match::Unverified);
    int options=0;
    for(int unit=0;unit<deviceCount;++unit)
    {
        Build b; b.unit=unit;
        if(unit==hms400) b=Build{Site::Fence,3,hms400,1};
        const auto first=meterchoice::next(unit,-1);
        assert((first!=Id::Legacy)==b.needsMeter());
        if(!b.needsMeter()) continue;
        Game g; g.cfg.unit=unit; g.cfg.fitMeter(); g.stage=Stage::BuildPlan;
        const auto initial=g.cfg.meterId;
        for(const auto& item:meterchoice::choices)
        {
            const auto prior=g.cfg.meterId;
            const bool valid=meterchoice::allowed(unit,-1,item.id);
            assert(g.selectMeter(item.id)==(valid && item.id!=prior));
            assert(g.cfg.meterId==(valid?item.id:prior) && g.cfg.validMeter());
            if(valid) ++options;
        }
        assert(!g.selectMeter(Id::Legacy) && !g.selectMeter(Id(1007)));
        g.selectMeter(initial);
        if(g.cfg.meterSwitchable()) assert(g.switchMeter() && g.switchMeter(-1) && g.cfg.meterId==initial);
    }
    for(int unit:{2,4})
    {
        Game g;
        g.cfg=Build{Site::Garden,0,unit,4}; g.plan(true);
        assert(g.cfg.meterId==Id::Solix2 && g.reviewOrder());
        assert(g.receipt.groups[2]==(unit==4?149890:84290));
        assert(g.selectMeter(Id::Solix) && g.receipt.groups[2]==devicePrices[unit]+6390);
        assert(g.selectMeter(Id::ShellyPro) && g.receipt.meterModel()==Id::ShellyPro);
        assert(g.receipt.groups[2]==devicePrices[unit]+10290);
        const int cost=g.receipt.total;
        assert(g.selectMeter(Id::TrackerIR) && g.receipt.meterModel()==Id::TrackerIR);
        assert(!g.selectMeter(Id::Dtsu) && g.receipt.total==cost-10290+7500);
        g.cfg.chooseMeter(Id::Shelly);
        assert(!g.approveOrder()); // two different models, same legacy LAN bit
        g.cfg.chooseMeter(Id::TrackerIR);
        assert(g.approveOrder() && !g.selectMeter(Id::Solix2));
        assert(meterchoice::compatibility(unit,0,Id::TrackerIR)==(unit==2?Match::Incompatible:Match::Unverified));
        assert(meterchoice::compatibility(unit,-1,Id::Dtsu)==Match::Unverified);
        g.cfg.dock=0;
        assert(!g.cfg.validMeter() && !quote(g.cfg,g.budgetCents).valid());
    }
    std::printf("PASS: %d meter choices, restrictions, meter identity and invoice interlock\n",options);
}

int main()
{
    meterOptions();
    parkSeason();
    pricing();
    multiOrders();
    microAndHuaweiOrders();
    accessAndCut();
    gates();
    arrays();
    fullRoof(30,true);
    fullRoof(40,false);
    homes();
    for(bool freePlay:{false,true})
        for(int site=0;site<solar::levelCount;++site)
            for(int panel=0;panel<solar::panelCount;++panel)
                for(int unit=0;unit<8;++unit)
                    project(solar::Site(site),panel,unit,freePlay);
    std::printf("PASS: %d orders, %d installation actions (simulated aim), meter selection + commissioning, four parcels, budgets, locks and resets\n",projects,actions);
}
