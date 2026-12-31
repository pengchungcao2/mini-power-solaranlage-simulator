#pragma once

#include "SolarReview.h"
#include "SolarOrder.h"
#include "SolarCableBench.h"
#include "SolarLife.h"
#include "SolarHousePlan.h"
#include "SolarACMate.h"
#include "SolarPark.h"

namespace solar
{
struct Meter
{
    double pv = 0., load = 0., gridIn = 0., gridOut = 0., charge = 0., discharge = 0.;
    double stored = 0., hour = 11., total = 0., used = 0., exported = 0.;
    Policy policy = Policy::Self;
    // A compressed June day. Annual settlement uses the twelve-month model,
    // independent of play duration, clock speed and the temporary fault.
    void advance(const Build& b, double hours, bool faulted, Fault fault)
    {
        const int time=std::clamp(int(hour),0,23);
        const double k = !faulted ? 1. : fault == Fault::Shade ? .55 : fault == Fault::Trip ? 0. : fault == Fault::Heat ? .7 : 1.;
        const auto& forecast=b.forecast();
        const double ac=forecast.juneW[time]*k;
        const double extra=forecast.juneCaptureW[time]*k;
        const double cap = b.storage();
        load = energy::homeW(time);
        const bool active = cap > 0. && policy != Policy::Direct && hours>0. && !(faulted && fault==Fault::Trip);
        const auto& spec=forecast.spec;
        const double limit=std::min(spec.busLimitW(),spec.batteryLimitW>0.?spec.batteryLimitW:cap*.5);
        const double chargeLimit=spec.acChargeW>0.?spec.acChargeW:spec.dcChargeW>0.?spec.dcChargeW:limit;
        const auto cycle=storagecycle::dispatch(spec.storage,forecast.juneCelsius[time],spec.batteryLeg,
            chargeLimit,limit,std::max(0.,ac-load)+extra,extra<=0.?std::max(0.,std::min(load-ac,b.acLimitW()-ac)):0.);
        const double floorWh=cap*std::max(policy==Policy::Reserve?.8:spec.storage.reserveShare,cycle.floor);
        charge=active?std::max(0.,std::min(cycle.chargeW,(cap-stored)/(cycle.inLeg*hours))):0.;
        discharge=active?std::max(0.,std::min(cycle.dischargeW,cycle.outLeg*(stored-floorWh)/hours)):0.;
        stored=std::clamp(stored+(charge*cycle.inLeg-discharge/cycle.outLeg)*hours,0.,cap);
        pv = ac-std::max(0.,charge-extra);
        const double net = pv+discharge-load;
        gridIn = std::max(0.,-net);
        gridOut = std::max(0.,net);
        total += (pv+charge)*hours;
        used += (load-gridIn)*hours;
        exported += gridOut*hours;
        hour = std::fmod(hour+hours,24.);
    }
};

// Preview the tutorial fault at the same clock time and battery state.
// A model day with/without this fault is not an adjustment to the annual bill.
struct ShadeReadout
{
    bool visible=false;
    Meter restored{};
    double beforeW=0., beforeKWh=0., afterKWh=0.;
    double afterW() const { return restored.pv+restored.charge; }
    void show(const Build& b,const Meter& source)
    {
        auto prior=source;
        restored=source;
        prior.advance(b,1./60.,true,Fault::Shade);
        restored.advance(b,1./60.,false,Fault::Shade);
        beforeW=prior.pv+prior.charge;
        auto daily=[&](bool shaded)
        {
            auto day=source;
            day.hour=day.total=0.;
            for(int h=0;h<24;++h) day.advance(b,1.,shaded,Fault::Shade);
            return day.total*.001;
        };
        beforeKWh=daily(true);
        afterKWh=daily(false);
        visible=true;
    }
};

constexpr double euroPerKWh = .3797;
constexpr double kgPerKWh = .344;
constexpr double creditPerKWh = .08;
constexpr int levelCount=7;
constexpr int maxLevelCoins=int(energy::annualDemandKWh*euroPerKWh);

inline int wholeEuros(double usedKWh)
{
    return int(std::floor(std::clamp(usedKWh,0.,energy::annualDemandKWh)*euroPerKWh));
}

struct Career
{
    // Bits 1 and 2 represent the former ratchet and equipment bundle.
    // Preserve them on load and honour both without charging a second time.
    // Bits 5–8 are retired battery purchases. Reserve them permanently
    // so old profiles never exchange a battery for a project or a tool.
    static constexpr int parkPass=9;
    // Either old pass grants the combined brand catalogue. Keep bit 11
    // reserved for old saves and never reuse it for the Hall of Fame.
    static constexpr int parkIndex=3,inverterPass=10,storagePass=11;
    static constexpr int brandPass=inverterPass,hallPass=12;
    static constexpr int catalogue[]={0,3,4,parkPass,brandPass,hallPass};
    static constexpr int goods=int(sizeof(catalogue)/sizeof(catalogue[0]));
    static constexpr int bonus=1000;
    static constexpr int walletMax=(2*maxLevelCoins+3*bonus)*levelCount;
    static_assert(catalogue[parkIndex]==parkPass);
    int best[levelCount] = {};
    int credited[levelCount] = {};
    int studio[levelCount] = {};
    int coins = 0, tools = 0;
    int milestones=0;
    // Records only improve. Count earned milestones separately from the
    // euro ledger so legacy saves receive exactly one catch-up payment.
    int claimMilestones()
    {
        int earned=0;
        for(int i=0;i<levelCount;++i)
            earned+=int(best[i]>=70)+int(best[i]==100)+int(studio[i]>0);
        const int due=std::max(0,earned-milestones);
        milestones+=due;
        coins=std::min(walletMax,coins+bonus*due);
        return bonus*due;
    }
    void restoreCredits(int saved,int paid)
    {
        milestones=std::clamp(paid,0,3*levelCount);
        coins=std::clamp(saved,0,walletMax);
        claimMilestones();
    }
    int unlocked() const
    {
        int n=0;
        while(n<levelCount-1 && best[n]>0) ++n;
        return n;
    }
    bool owns(int i) const
    {
        if(i==brandPass || i==storagePass) return (tools&((1<<brandPass)|(1<<storagePass)))!=0;
        return i>=0 && i<=hallPass && ((tools&(1<<i))!=0 ||
             (i==3 && (tools&2)!=0) || (i==8 && (tools&4)!=0));
    }
    bool parkReady() const { return owns(parkPass); }
    void restoreEquipment(int saved,int parkMonth)
    {
        tools=saved<0?0:saved&((1<<(hallPass+1))-1);
        // Only a park record or a live management season counts as legacy
        // access. Progress on the six house jobs remains independent.
        const int park=int(Site::Park);
        if((parkMonth>=0 && parkMonth<12) || best[park]>0 || credited[park]>0 || studio[park]>0)
            tools|=1<<parkPass;
    }
    bool preparePark(Build& b) const
    {
        if(!parkReady()) return false;
        const auto city=b.city;
        const auto local=b.localWeather;
        b=Build{Site::Park};
        b.localWeather=local;
        b.city=city;
        b.count=4;
        b.unit=1;
        b.panel=2;
        b.compactRows=false;
        b.resetPose();
        return true;
    }
    bool deviceReady(int unit) const
    {
        return unit>=0 && unit<deviceCount;
    }
    int cost(int i) const
    {
        constexpr int rates[]={38,120,0,65,90,0,0,0,0,250,10000,0,10000};
        static_assert(sizeof(rates)/sizeof(rates[0])==hallPass+1);
        return i>=0 && i<=hallPass?rates[i]:0;
    }
    bool purchase(int i)
    {
        if(!cost(i) || owns(i) || coins<cost(i)) return false;
        coins-=cost(i);
        tools|=1<<i;
        return true;
    }
    int award(Site site, int score, double annualUsedKWh, bool isFree=false)
    {
        if(score<70) return 0;
        const int i=static_cast<int>(site);
        if(!isFree) best[i]=std::max(best[i],score);
        auto& already=isFree?studio[i]:credited[i];
        const int delta=std::max(0,wholeEuros(annualUsedKWh)-already);
        already+=delta;
        coins+=delta;
        return delta;
    }
};

struct ReplacementPlan
{
    bool active=false,confirmed=false,valid=false;
    int offer=-1;
    Build draft{};
    UpgradeOffer quote{};
};

struct Game
{
    Build cfg;
    HouseEditor houseEdit;
    Step step = Step::Select;
    Stage stage=Stage::Work;
    Order receipt;
    Upgrade upgrade;
    ReplacementPlan replacement;
    // Draft only. Archive writes just the accepted pose and the ordinary
    // mounting order; leave the live household untouched until payment.
    struct PanelMove
    {
        Pose pose{};
        UpgradeOffer offer{};
        // Only the adjustable degrees of freedom may be applied for free.
        // The physical relocation quote stays a separate transaction.
        int slot=-1,tiltDelta=0,headingDelta=0,city=-1,yawDelta=0;
        bool toggleRear=false;
        double annualKWh[2]{};
        weather::LocalClimate localWeather{};
        bool adjusted() const { return slot>=0; }
    } panelMove;
    bool setInstalledLocation(int slot,int city,const weather::LocalClimate& local);
    bool adjustInstalled(int slot,int field,int by,bool fine=false);
    double adjustmentEnergy(const Life& household,bool after) const;
    bool moveInstalled(int i,double u,double v);
    bool rotateInstalled(int i);
    bool switchInstalled(int i,Site destination);
    bool commitInstalled(Life& household);
    Build movePreview() const;
    struct Environment
    {
        Build draft{};
        int selected=-1;
        bool active=false;
        mutable double preview=-1., hour=-1.;
        mutable int month=-1;
        mutable bool capturing=false;
        mutable energy::Irradiance sky=energy::Irradiance::Typical;
        bool editable() const
        {
            return active && selected>=0 && selected<draft.items && !draft.decor[selected].rooftop();
        }
    } environment;
    bool initializeEnvironment();
    bool beginEnvironment(const Life& household);
    bool addEnvironment(Item kind);
    bool removeEnvironment();
    bool moveEnvironment(double du,double dv);
    bool placeEnvironment(double u,double v,bool dragging=false);
    bool resizeEnvironment(int sizeSteps,int heightSteps);
    bool kindEnvironment(int turn);
    bool environmentOK() const;
    double environmentPreview(const Life& household) const;
    bool applyEnvironment(Life& household);
    void cancelEnvironment() { environment={}; }
    TigoOffer tigoQuote(const Life& household,int i) const;
    bool installTigo(Life& household,int i);
    bool beginUpgrade();
    bool beginUpgrade(const Career& profile);
    void refreshPanelOffer();
    int panelLimit() const { return int(upgrade.panelOptions.size()); }
    int panelQuantity() const { return upgrade.selectedQuantity; }
    UpgradeOffer panelOffer(int quantity) const
    {
        return quantity>=1 && quantity<=panelLimit()?upgrade.panelOptions[quantity-1]:UpgradeOffer{};
    }
    bool setPanelQuantity(int quantity);
    Site panelSite() const { return panelLimit()?upgrade.panelOptions.front().site:cfg.site; }
    bool panelSiteAvailable(Site site) const
    {
        return site>=Site::Fence && site<Site::Park && (upgrade.panelSites&(1u<<int(site)))!=0;
    }
    bool setPanelSite(Site site);
    bool movePanel(int j,double du,double dv);
    bool placePanel(int j,double u,double v);
    bool turnPanel(int j,int by);
    bool resetPanelPlan();
    bool editPanelPlan();
    bool confirmPanelPlan();
    bool panelPlanConfirmed() const
    {
        return upgrade.confirmedPanel.valid() && upgrade.confirmedPanel==panelOffer(panelQuantity());
    }
    int upgradeCount() const;
    UpgradeOffer upgradeOffer(int indexOfOffer) const;
    bool switchUpgradeMeter(int indexOfOffer,int direction=1);
    bool acStoreFits(int indexOfOffer,const Life* household=nullptr) const;
    int upgradePackLimit(int indexOfOffer,int pack) const;
    bool setUpgradePacks(int indexOfOffer,int pack,int count);
    void clearUpgradePacks();
    bool previewUpgrade(const UpgradeOffer& q,Build& next) const;
    bool previewTigo(const TigoOffer& q,Build& next) const;
    bool beginReplacement(int indexOfOffer,const Life* household=nullptr);
    bool replacementFits(int indexOfOffer,const Life* household=nullptr) const;
    bool moveReplacement(Anchor point,const Life* household=nullptr);
    bool replacementFloor(Face floor,const Life* household=nullptr);
    bool resetReplacement(const Life* household=nullptr);
    bool confirmReplacement(const Life* household=nullptr);
    void cancelReplacement() { replacement={}; }
    UpgradeOffer replacementQuote() const { return replacement.quote; }
    bool orderUpgrade(int indexOfOffer,const Life* household=nullptr);
    bool nextUpgrade(Life& household);
    int budgetCents=baseBudget, balanceCents=baseBudget, boxes=0;
    double freightT=0., opening=0., celebration=0.;
    bool paid=false, fastLift=false;
    bool holdingLadder=false, ladderSet=false;
    CableBench bench;
    bool cablePending() const { return stage==Stage::Work && step==Step::Unit && bench.open(); }
    int smartPage=0;
    bool wrongReading=false;
    bool meterPending() const
    {
        return paid && stage==Stage::Work && step==Step::Check && !editing && cfg.needsMeter() && smartPage<4;
    }
    bool meterAction(int action)
    {
        if(!meterPending()) return false;
        if(action<0 && smartPage>0) { --smartPage; wrongReading=false; return true; }
        if(smartPage==3 && action==2) { wrongReading=true; return false; }
        if(action!=1) return false;
        wrongReading=false;
        ++smartPage;
        return true;
    }
    bool selectMeter(meterchoice::Id id)
    {
        if(paid || !cfg.needsMeter() || cfg.hasACStore() || id==cfg.meterId ||
           (stage!=Stage::BuildPlan && stage!=Stage::Order) ||
           !meterchoice::allowed(cfg.unit,cfg.dock,id)) return false;
        const auto prior=cfg.meterId;
        const bool previousLan=cfg.meterLan;
        cfg.chooseMeter(id);
        if(stage==Stage::Order)
        {
            const auto update=quote(cfg,budgetCents);
            if(!update.valid()) { cfg.meterId=prior; cfg.meterLan=previousLan; return false; }
            receipt=update;
            original.chooseMeter(id);
        }
        return true;
    }
    bool switchMeter(int direction=1)
    {
        return selectMeter(meterchoice::next(cfg.unit,cfg.dock,cfg.meterId,direction));
    }
    V feet;
    int index = 0, fastener = 0, links = 0, deductions = 0;
    double rung = 0., lift = 0., torque = 0., elapsed = 0.;
    double shiftU = 0., shiftV = 0., skew = 0.;
    bool driver = false, phone = false, holdingStone=false;
    Meter meter;
    Review review;
    Rig rig;
    Policy settledPolicy=Policy::Self;
    Farm farm;
    bool fastTool=false, guide=false, freePlay=false;
    bool editing=false, wiring=false, detail=false, landscaping=false;
    // A what-if study never changes connectors, orders or archive fields.
    int inputStudy=0;
    bool canStudy() const
    {
        return editing && wiring && !paid && stage==Stage::BuildPlan && cfg.unit==22 &&
            cfg.stationCount()==1 && cfg.count==4 && !cfg.park() && !cfg.labModel();
    }
    int studyMode() const { return canStudy()?inputStudy:0; }
    pvplan::Plan inputPlan() const
    {
        auto p=pvplan::plan(cfg);
        const int mode=studyMode();
        if(mode && p.count==4 && p.groups==4)
        {
            // Pair modules 1 and 2 only. Preserve the pins of modules 3 and 4.
            p.channel[1]=0;
            p.channel[2]=1;
            p.channel[3]=2;
            p.groups=3;
            p.routes[1]=p.routes[2];
            p.routes[2]=p.routes[3];
            p.routes[0].series=mode==1?2:1;
            p.routes[0].parallel=mode==2?2:1;
        }
        return p;
    }
    Item brush=Item::Maple;
    int prop=-1;
    int selected=0, handle=0, lead=0;
    unsigned long long linkedMask=0;
    // Transient contact at the selected Y branch. A module only counts
    // after the matching connector on the other moulding has seated.
    int branchPole=0;
    // Module runs and the physical sockets on the device are separate.
    // A long string has only one plug at the inverter end.
    unsigned seatedPorts=0;
    double plugTime=0.;
    double wallTravel=0., placement=0.;
    double crewLeft=0.; // One second, no saved progress until the parts have landed.
    // Presentation only. None of these flags belong to an archive or a bill.
    unsigned crewShots=0;
    bool arrayShown=false, skippedInstallation=false;
    int movingHooks=1; // Transient only. The rig cursor is the saved state.
    Build original{}, undoPose{};
    bool undoReady=false;
    Fault fault = Fault::Shade;

    bool finished() const { return step == Step::Finish; }
    ACMate ac;
    bool acUpgrade() const
    {
        return finished() && upgrade.phase==UpgradePhase::Test && upgrade.offer.commissionsMeter();
    }
    bool acView() const
    {
        return !editing && stage==Stage::Work && ((step==Step::Check && !meterPending()) || acUpgrade());
    }
    bool acProfessional() const
    {
        return cfg.stringInverter() || cfg.park() || cfg.dualHMS() || cfg.paired();
    }
    // Both interactive entry points use this gate. The existing deterministic
    // model transitions remain usable by the offline reports and captures.
    bool operateAC(double dt,const ACInput& input,Life* household=nullptr)
    {
        if(!acView()) return false;
        const bool trade=acUpgrade();
        if(trade)
        {
            if(!household || !household->isolated || upgrade.links!=upgrade.offer.connections()) return false;
        }
        else
        {
            if(links!=routeCount() || socketLead()>=0 || driver || wallTravel>0.) return false;
            for(int i=0;i<cfg.count;++i) if(!linked(i)) return false;
        }
        ac.advance(dt,input);
        if(!ac.tested()) return false;
        const bool complete=trade?nextUpgrade(*household):use(true,0.,true)==Result::Ok;
        if(!complete) { ac={}; ac.failed=true; }
        return complete;
    }
    bool linkView() const { return stage==Stage::Work && step==Step::Link && !editing; }
    bool plugging() const { return linkView() && plugTime>0.; }
    bool portSeated(int port) const { return port>=0 && port<maxDCRuns && (seatedPorts&(1u<<port))!=0; }
    int leadPort(int i) const { return routing::channel(cfg,cfg.lines[i].port); }
    int socketLead() const
    {
        if(links<cfg.count) return lead;
        // Use the physical order even if the player reassigned the cables.
        int next=-1;
        for(int i=0;i<cfg.count;++i)
            if(routing::tail(cfg,cfg.lines[i].port) && !portSeated(leadPort(i)) &&
                (next<0 || leadPort(i)<leadPort(next))) next=i;
        return next;
    }
    bool socketVisible(int i) const
    {
        return linkView() && routing::tail(cfg,cfg.lines[i].port) &&
            (linked(i) || links>=cfg.count || leadPort(i)==leadPort(lead));
    }
    bool branchView() const
    {
        return linkView() && links<cfg.count && lead>=0 && lead<cfg.count && cfg.branchCount(leadPort(lead))>1;
    }
    V socketAt(int i,double rise=0.) const
    {
        if(linkView() && links<cfg.count && cfg.branchCount(leadPort(i))>1)
            return routing::branchPoint(cfg,cfg.lines[i].port,rise);
        if(cfg.microPV())return routing::hmsTail(cfg,cfg.lines[i].port).at(cfg,0,rise);
        if(routing::solix(cfg))return routing::solixPort(cfg,i).seat(cfg,0,rise);
        return cfg.unitAt(-3.,routing::socketY(cfg,cfg.lines[i].port),68.+rise);
    }
    bool beginPlug()
    {
        if(!linkView() || links!=cfg.count || plugging() || socketLead()<0) return false;
        plugTime=.0001;
        return true;
    }
    double plugTravel() const
    {
        const double t=std::clamp((plugTime-.12)/.51,0.,1.);
        return t*t*(3.-2.*t);
    }
    void advancePlug(double dt)
    {
        if(!plugging() || dt<=0.) return;
        plugTime+=dt;
        if(plugTime<.92) return;
        const int i=socketLead();
        plugTime=0.;
        if(i<0) return;
        const int port=leadPort(i);
        if(port<0 || port>=maxDCRuns) return;
        seatedPorts|=1u<<port;
        if(socketLead()<0) { ++links; step=Step::Check; ac={}; }
    }
    bool live() const { return step >= Step::Monitor; }
    bool delivering() const { return stage==Stage::Delivery || stage==Stage::Unpack; }
    // A planned mount may be on another floor or on a different pitch.
    // Confirm it in a dedicated view without teleporting the player off the roof.
    bool mountView() const
    {
        return (freePlay || paid) && !editing && (cfg.mount.face!=Face::Auto || cfg.large()) &&
            (step==Step::Battery || step==Step::Unit || step==Step::Check ||
             (step==Step::Link && links>=cfg.count));
    }
    bool carrying() const { return step == Step::Carry || step == Step::Align || holdingStone || holdingLadder; }
    static V ladderStore() { return {-329.,-536.,31.}; }
    bool fetchingStone() const { return step==Step::Assembly && rig.active().type==Part::Stone && !holdingStone; }
    bool rigging() const { return step==Step::Assembly || step==Step::Bolts; }
    bool placingRoofHook() const
    {
        return rigging() && placement>0. && rig.cursor>0 &&
            rig.pieces[rig.cursor-1].type==Part::RoofHook;
    }
    bool balconyPrep() const { return cfg.balcony() && (rigging() || step==Step::Receive); }
    void nextPiece()
    {
        if(cfg.balcony() && (rig.finished() || rig.active().panel!=index))
        {
            step=Step::Receive;
            fastener=0;
            feet={146.,cfg.across(index),cfg.platform()};
            return;
        }
        if(rig.finished())
        {
            index=fastener=0;
            lift=cfg.roof()?0.:1.;
            step=cfg.roof()?Step::Call:Step::Receive;
            return;
        }
        const auto& item=rig.active();
        step=item.type==Part::Bolt?Step::Bolts:Step::Assembly;
        index=item.panel;
        fastener=item.slot;
        if(cfg.balcony())
        {
            const bool atFrame=item.type==Part::HandrailHook || item.type==Part::Arm;
            feet={atFrame?146.:53.,cfg.across(index),cfg.platform()};
        }
    }
    void prepare()
    {
        rig.plan(cfg);
        if(cfg.balcony()) index=0;
        if(cfg.wall()) step=Step::Frame;
        else nextPiece();
    }
    bool fastening() const { return step==Step::Bolts || step==Step::Clamp || step==Step::WallAnchor || step==Step::Brace; }
    // A standard drill driver seats the rack bolts. The unlock is the faster tool.
    // Frame clamps still use the hand ratchet. The bit only bores the wall anchor.
    bool poweredBit() const { return fastTool || step==Step::Bolts; }
    double fasteningSeconds() const
    {
        if(cfg.fence()) return .72;
        if(step==Step::WallAnchor) return fastTool?1.67:2.12;
        return fastTool?.78:1.10;
    }
    bool upper() const { return !cfg.roof() || step>Step::Climb; }
    bool framed() const { return step>Step::Frame && step<=Step::Brace; }
    bool seated() const { return step>=Step::Clamp && step<=Step::Brace; }
    int jointCount() const { return cfg.joints(index,step); }
    Build working(int i) const
    {
        auto b=cfg;
        if(i==index && balconyPrep()) b.staged=true;
        if(i==index && b.wall() && (step==Step::Frame || framed()))
        {
            b.staged=step<Step::WallAnchor;
            b.standOffset=124.*(b.staged?1.:wallTravel);
        }
        return b;
    }
    Joint currentJoint() const { return working(index).fixed(index,fastener,step); }
    bool linked(int i) const { return (i>=0 && i<40 && (linkedMask&(1ULL<<i)))!=0; }
    bool chooseLead(int i)
    {
        if(step!=Step::Link || i<0 || i>=cfg.count || linked(i) || (branchPole && i!=lead)) return false;
        lead=i;
        return true;
    }
    // Seats every open lead that ends in a Y pair. Returns how many.
    int seatBranchLeads()
    {
        int n=0;
        for(int i=0;i<cfg.count;++i)
            if(!linked(i) && cfg.branchCount(leadPort(i))>1) { linkedMask|=1ULL<<i; ++n; }
        return n;
    }
    bool canMateBranch(int i,int pole) const
    {
        return branchView() && (pole==-1 || pole==1) && i>=0 && i<cfg.count && !linked(i) &&
            leadPort(i)==leadPort(lead) && (!branchPole || (i==lead && pole==-branchPole));
    }
    void beginLayout()
    {
        if(stage!=Stage::Work || environment.active || upgrade.phase!=UpgradePhase::Idle || (paid && !finished()) || !freePlay || !upper() ||
           step==Step::Rising || plugging() || carrying() || step==Step::Select || phone || editing || wallTravel>0.) return;
        original=cfg;
        const bool atUnit=mountView() || step==Step::Battery || step==Step::Unit;
        editing=true; wiring=landscaping=false; undoReady=false;
        selected=atUnit?cfg.count:std::min(index,cfg.count-1); handle=0;
        prop=-1;
        driver=false; detail=false; torque=0.; wallTravel=0.; placement=0.;
    }
    void snapshot() { undoPose=cfg; undoReady=true; }
    void undo()
    {
        if(!editing || !undoReady) return;
        const bool atDevice=selected==cfg.count;
        const auto previous=cfg;
        cfg=undoPose;
        selected=atDevice?cfg.count:std::min(selected,cfg.count-1);
        undoPose=previous;
        handle=0;
        if(prop>=cfg.items) prop=cfg.items-1;
        if(prop>=0) brush=cfg.decor[prop].item;
    }
    bool installationChanged() const
    {
        if(cfg.widthStep!=original.widthStep || cfg.depthStep!=original.depthStep ||
           cfg.headingDeg!=original.headingDeg || cfg.city!=original.city || cfg.localWeather!=original.localWeather || cfg.platform()!=original.platform() ||
           cfg.unitAnchor().face!=original.unitAnchor().face ||
           (cfg.homeOutlet()-original.homeOutlet()).size()>.001 ||
           (cfg.unitPos()-original.unitPos()).size()>.001) return true;
        for(int i=0;i<cfg.count;++i)
        {
            if((cfg.center(i)-original.center(i)).size()>.001 || cfg.angle(i)!=original.angle(i) ||
               cfg.transposed(i)!=original.transposed(i) ||
               cfg.lines[i].port!=original.lines[i].port) return true;
            auto changed=[](const Wire& prior,const Wire& next)
            {
                if(prior.valid!=next.valid || prior.size!=next.size) return true;
                for(int j=0;j<prior.size;++j)
                    if((prior.points[j]-next.points[j]).size()>.001) return true;
                return false;
            };
            if(changed(original.route(i),cfg.route(i))) return true;
            const int c=cfg.lines[i].port;
            if(cfg.branchCount(c)>1 && changed(original.trunk(c),cfg.trunk(c))) return true;
        }
        return false;
    }
    // Never force an untouched historic connection through a new purchase.
    bool editedAC() const
    {
        if(!editing || cfg.park()) return false;
        return (cfg.homeOutlet()-original.homeOutlet()).size()>.001 ||
               (cfg.acOrigin()-original.acOrigin()).size()>.001 ||
               (cfg.hasACStore() && (!original.hasACStore() ||
                (cfg.acStoreOrigin()-original.acStoreOrigin()).size()>.001));
    }
    bool confirmEditedAC();
    bool commit(bool keep)
    {
        if(stage!=Stage::Work || !editing) return false;
        if(!keep) cfg=original;
        else
        {
            const bool previous=cfg.legacyEquipment;
            cfg.legacyEquipment=false;
            if(!cfg.layoutOK() || cfg.wireLength()<0. || inputConflict() || (editedAC() && !confirmEditedAC()))
            {
                cfg.legacyEquipment=previous;
                return false;
            }
            cfg.equipmentAdjusted=false;
        }
        editing=false; wiring=landscaping=false; undoReady=false;
        if(keep)
        {
            if(upgrade.ready) refreshPanelOffer();
            // Trees and neighbouring houses alone must not restart a
            // completed installation or reset an ongoing park simulation.
            if(step>=Step::Link && (!live() || installationChanged()))
            {
                step=Step::Link;
                lead=links=branchPole=0; linkedMask=0; seatedPorts=0; plugTime=0.;
                meter=Meter{};
                farm=Farm{};
            }
            if(rigging())
            {
                bool moved=false;
                for(int i=0;i<cfg.count;++i)
                    if((cfg.center(i)-original.center(i)).size()>.001 || cfg.angle(i)!=original.angle(i)) moved=true;
                if(moved) prepare();
            }
            if(step==Step::Clamp &&
                (fastener>=jointCount() || cfg.neighbor(index,-1)!=original.neighbor(index,-1) ||
                 cfg.neighbor(index,1)!=original.neighbor(index,1)))
            {
                fastener=0;
                if(jointCount()==0) advancePanel();
            }
            if(!cfg.canWalk(feet.x,feet.y,true,true))
            {
                const double x=cfg.roof() || cfg.balcony()?55.:-55.;
                for(double y:{cfg.ladderSide(),0.,-202.,215.,-338.,343.,537.})
                    if(cfg.canWalk(x,y,true,true)) { feet={x,y,cfg.deck(x)}; break; }
            }
            feet.z=cfg.deck(feet.x);
        }
        return true;
    }
    void advancePanel()
    {
        if(++index<cfg.count)
        {
            if(cfg.balcony()) { nextPiece(); return; }
            lift=cfg.roof()?0.:1.;
            step=cfg.wall()?Step::Frame:cfg.roof()?Step::Call:Step::Receive;
        }
        else step=cfg.storage()>0.?Step::Battery:Step::Unit;
    }
    int score() const
    {
        const int management=cfg.park() && finished() ? (farm.budget>=500. ? 0 : farm.budget>=300. ? 5 : 12) : 0;
        return std::max(1,100-deductions-management);
    }
    // A replay advances one domestic job, even if later jobs are unlocked.
    // The solar park has its own admission and year-end flow.
    int nextJob(const Career& career) const
    {
        const int next=int(cfg.site)+1;
        return finished() && !freePlay && score()>=70 && next>0 && next<int(Site::Park) &&
               next<=career.unlocked()?next:-1;
    }
    int requiredReply() const { return fault==Fault::Shade ? 1 : fault==Fault::Offline ? 2 : 3; }
    bool aligned() const { return std::abs(shiftU)<=2. && std::abs(shiftV)<=2. && std::abs(skew)<=1.; }
    bool siteAvailable() const { return cfg.count>=1 && cfg.count<=cfg.maxCount() && cfg.systemOK() && cfg.count<=cfg.inputs() && (!cfg.fence() || cfg.count<=2); }
    int routeCount() const { return cfg.count+1; }

    void reset()
    {
        const Build old = cfg;
        *this = Game{};
        cfg = old;
        cfg.commissionedMap0=-1;
        // A retrofit belongs to its purchased plant and its upgrade ledger,
        // never to the next project opened from the same home model.
        cfg.acStore=-1;
        cfg.acStoreOffset=0;
        cfg.pack=cfg.peerPack=cfg.thirdPack=-1;
        cfg.packs=cfg.peerPacks=cfg.thirdPacks=0;
        cfg.configureStations();
    }
    void startWork()
    {
        stage=Stage::Work;
        index=fastener=0;
        if(cfg.roof()) step=Step::Guard;
        else prepare();
        lift=cfg.roof()?0.:1.;
        feet=cfg.roof()?V{-493.,-399.,0.}:cfg.balcony()?V{146.,cfg.center(0).y,cfg.platform()}:V{4.,cfg.center(0).y,0.};
        fault=static_cast<Fault>(static_cast<int>(cfg.site)%4);
        meter.stored=0.;
    }
    // Interactive entry point. Keep the legacy start() for saved park games,
    // model-only sessions and deterministic photography.
    void plan(bool isFree)
    {
        const int chosen=budgetCents;
        reset();
        balanceCents=budgetCents=chosen;
        freePlay=isFree;
        cfg.fitMeter();
        cfg.compactRows=isFree;
        cfg.resetPose();
        if(!siteAvailable()) cfg.count=std::min({cfg.inputs(),cfg.maxCount(),4});
        if(cfg.wall() && cfg.wallAngle==90) cfg.wallAngle=70;
        if(cfg.housePlanned) cfg.placeHousePanels();
        cfg.seedACLead();
        startWork();
        stage=Stage::BuildPlan;
        editing=true;
        original=cfg;
    }
    bool inputConflict() const { return !cfg.park() && pvplan::plan(cfg).unsafe(); }
    energy::InputYear inputYear() const { return energy::inputYear(cfg.spec(),cfg.column(finished()?settledPolicy:meter.policy)); }
    bool reviewOrder()
    {
        if(stage!=Stage::BuildPlan || !editing || paid || studyMode() || inputConflict()) return false;
        const auto estimate=quote(cfg,budgetCents);
        if(!estimate.valid()) return false;
        receipt=estimate;
        original=cfg;
        stage=Stage::Order;
        editing=wiring=landscaping=false;
        undoReady=false;
        return true;
    }
    bool reviseOrder()
    {
        if(stage!=Stage::Order || paid) return false;
        stage=Stage::BuildPlan;
        editing=true;
        receipt=Order{};
        return true;
    }
    bool approveOrder()
    {
        if(stage!=Stage::Order || paid || inputConflict() || !receipt.affordable() || balanceCents!=receipt.start ||
           receipt.start!=budgetCents || receipt.hasMeter()!=cfg.needsMeter() || receipt.meterLan!=cfg.meterLan ||
           receipt.unit!=cfg.unit || receipt.panel!=cfg.panel ||
           cfg.site!=original.site || cfg.count!=original.count || installationChanged()) return false;
        const auto fresh=quote(cfg,budgetCents);
        if(!fresh.affordable() || fresh.total!=receipt.total || fresh.meterNumber()!=receipt.meterNumber() ||
           cfg.meterId!=original.meterId) return false;
        receipt=fresh;
        balanceCents=receipt.remaining();
        paid=true;
        stage=Stage::Delivery;
        return true;
    }
    // Transport only. Use the same handover as a completed drive and leave
    // every carton closed. Unlike skipInstallation(), this cannot award a job.
    bool skipDelivery()
    {
        if(stage!=Stage::Delivery || editing || !paid) return false;
        tick(freightSeconds);
        return stage==Stage::Unpack;
    }
    bool openBox()
    {
        if(stage!=Stage::Unpack || boxes>=4 || opening<boxes) return false;
        ++boxes;
        return true;
    }
    bool beginInstallation()
    {
        if(stage!=Stage::Unpack || boxes!=4 || opening<4.) return false;
        startWork();
        return true;
    }
    void start(bool isFree=false)
    {
        reset();
        freePlay=isFree;
        cfg.resetPose();
        cfg.emptyLot=isFree;
        if(!siteAvailable()) cfg.count=2;
        if(cfg.park()) { cfg.unit=1; cfg.count=4; }
        if(cfg.fence()) { cfg.count=std::min(2,cfg.count); if(cfg.flexUnit()!=cfg.unit) cfg.unit=0; }
        if(cfg.wall() && cfg.wallAngle==90) cfg.wallAngle=70;
        startWork();
        if(freePlay && !cfg.roof()) beginLayout();
    }

    V target() const
    {
        switch (step)
        {
            case Step::Guard: return {-323.,-436.,57.};
            case Step::Ladder:
                if(ladderSet) return {-74.,cfg.ladderSide(),126.};
                return holdingLadder?V{-104.,cfg.ladderSide(),54.}:ladderStore();
            case Step::Climb: return {-26.,cfg.ladderSide(),feet.z+153.};
            case Step::Assembly: return fetchingStone()?cfg.stoneDepot(index,fastener):
                cfg.balcony()?rig.active().point(working(index)):rig.active().point(cfg);
            case Step::Frame:
            case Step::Carry:
            case Step::Align: return working(index).center(index);
            case Step::Bolts:
            case Step::Clamp:
            case Step::WallAnchor:
            case Step::Brace: return working(index).access(index,fastener,step);
            case Step::Call: return {38.,cfg.liftSide()-36.,cfg.platform()+103.};
            case Step::Rising:
            case Step::Receive: return balconyPrep()?cfg.balconyStand(index):cfg.liftPos(lift);
            case Step::Battery: return cfg.unitAt(-12.,0.,22.);
            case Step::Unit:
            case Step::Check: return cfg.unitAt(-12.,0.,53.);
            case Step::Link: return socketAt(std::max(0,socketLead()),5.);
            default: return cfg.center(0);
        }
    }

    V eye() const { return feet+V{0.,0.,163.}; }
    double distance() const { return (target()-eye()).size(); }
    double range() const
    {
        if(step==Step::Ladder) return holdingLadder?161.:ladderSet?184.:258.;
        return fastening()?252.:296.;
    }
    bool onTarget(V view) const
    {
        const V delta = target()-eye();
        const double d = delta.size();
        return d <= range() && delta.dot(view) >= d*(fastening() ? .994 : .971);
    }
    void walk(V delta)
    {
        if (stage!=Stage::Work || phone || editing || detail || mountView() || linkView() || cablePending() || step == Step::Climb || step == Step::Align || step == Step::Select) return;
        // A reserved work strip prevents walking through the modules, including
        // while a frame is still a preview. Both ends are always accessible.
        // Keep the player on the approach side of the stored ladder and
        // leave a real walk between picking it up and reaching the wall.
        if(step==Step::Guard || (step==Step::Ladder && !holdingLadder && !ladderSet))
            delta.x=std::min(delta.x,-341.-feet.x);
        if (cfg.canWalk(feet.x+delta.x,feet.y,upper(),true)) feet.x += delta.x;
        if (cfg.canWalk(feet.x,feet.y+delta.y,upper(),true)) feet.y += delta.y;
        feet.z = upper() ? cfg.deck(feet.x) : 0.;
    }
    void climb(double amount)
    {
        if (stage!=Stage::Work || step!=Step::Climb || driver || carrying()) return;
        rung = std::clamp(rung+amount,0.,double(cfg.rungs()));
        const double u=rung/cfg.rungs();
        const double t=std::clamp((rung-(cfg.rungs()-2.))/2.,0.,1.);
        const double landing=t*t*(3.-2.*t);
        const double x=-126.+57.*u+136.*landing;
        const double z=cfg.platform()*u+(cfg.deck(67.)-cfg.platform())*landing+27.*std::sin(t*3.141592653589793);
        feet = {x,cfg.ladderSide(),z};
        if (rung >= cfg.rungs())
        {
            prepare();
            feet.z = cfg.deck(feet.x);
            if(freePlay && !paid) beginLayout();
        }
    }
    void adjust(double du, double dv, double da)
    {
        if (step != Step::Align) return;
        shiftU = std::clamp(shiftU+du,-19.,19.);
        shiftV = std::clamp(shiftV+dv,-19.,19.);
        skew = std::clamp(skew+da,-12.,12.);
    }
    void tool()
    {
        if (fastening() && !cfg.fence()) { driver=!driver; torque=0.; }
    }
    void tick(double dt)
    {
        if(editing || stage==Stage::Order || dt<=0.) return;
        if(stage==Stage::Delivery)
        {
            freightT=std::min(1.,freightT+dt/freightSeconds);
            if(freightT>=1.-1.e-9) { freightT=1.; stage=Stage::Unpack; }
            return;
        }
        if(stage==Stage::Unpack)
        {
            const double move=std::min(dt,(boxes-opening)*boxSeconds);
            opening=std::min(double(boxes),opening+move/boxSeconds);
            if(opening>boxes-1.e-9) opening=double(boxes);
            // The player can inspect all four trays until they confirm installation.
            return;
        }
        wallTravel=std::max(0.,wallTravel-dt/.8);
        const bool atHook=placingRoofHook();
        placement=std::max(0.,placement-dt/(atHook?roofhook::seconds:.90));
        advancePlug(dt);
        if (step != Step::Select && !finished()) elapsed += dt;
        if (step==Step::Rising)
        {
            lift = std::min(1.,lift+dt/(fastLift?1.75:3.5));
            if (lift>=1.) step = Step::Receive;
        }
        if(finished())
        {
            celebration=std::max(0.,celebration-dt);
            review.advance(dt);
            review.display(cfg,meter);
        }
        else if(step==Step::Monitor) meter.advance(cfg,dt/7.,true,fault);
    }

    // A new button press is required to begin the next fastener.
    Result use(bool inFocus, double seconds, bool fresh, int pickedPole=0)
    {
        if (crewLeft>0. || meterPending() || plugging() || stage!=Stage::Work || editing || wallTravel>0. || live() || step==Step::Select || step==Step::Climb || step==Step::Rising) return Result::Inactive;
        if(cablePending())
        {
            const auto response=bench.advance(receipt.schedule.runs,seconds,fresh);
            if(!bench.open()) step=Step::Link;
            return response;
        }
        if (step!=Step::Align && !inFocus) { torque=0.; return Result::OutOfReach; }
        if (fastening())
        {
            if (!driver && !cfg.fence()) return Result::NeedDriver;
            if (!fresh && torque==0.) return Result::Inactive;
            placement=0.;
            detail=true;
            torque += seconds/fasteningSeconds();
            if (torque<1.) return Result::Ok;
            torque=0.;
            detail=false;
            if(step==Step::Bolts)
            {
                ++rig.cursor;
                nextPiece();
                if(step!=Step::Bolts) driver=false;
                return Result::Ok;
            }
            if(++fastener<jointCount()) return Result::Ok;
            fastener=0;
            driver=false;
            if(cfg.wall() && step==Step::Clamp) { step=Step::WallAnchor; wallTravel=1.; }
            else if(step==Step::WallAnchor) step=Step::Brace;
            else advancePanel();
            return Result::Ok;
        }
        if (!fresh) return Result::Inactive;
        if (driver) return Result::HandsFree;
        switch(step)
        {
            case Step::Guard: step=Step::Ladder; break;
            case Step::Ladder:
                if(ladderSet) { step=Step::Climb; climb(0.); }
                else if(holdingLadder) { holdingLadder=false; ladderSet=true; }
                else holdingLadder=true;
                break;
            case Step::Assembly:
                // Visual settling only. Crew actions and subsequent input need
                // not wait for the loose part to land on its exact seats.
                movingHooks=1;
                placement=rig.active().type<=Part::Arm?1.:0.;
                if(fetchingStone()) { holdingStone=true; break; }
                holdingStone=false;
                ++rig.cursor;
                nextPiece();
                break;
            case Step::Frame: step=Step::Receive; break;
            case Step::Call: step=Step::Rising; break;
            case Step::Receive: step=Step::Carry; break;
            case Step::Carry:
                step=Step::Align;
                shiftU = index%2 ? -8. : 10.;
                shiftV = index%2 ? 12. : -7.;
                skew = index%2 ? -6. : 5.;
                break;
            case Step::Align:
                if (!aligned()) return Result::Adjust;
                deductions+=int(std::round((std::abs(shiftU)+std::abs(shiftV)+2.*std::abs(skew))/2.));
                step=Step::Clamp;
                if(jointCount()==0) advancePanel();
                break;
            case Step::Battery: step=Step::Unit; break;
            case Step::Unit:
                if(paid && receipt.schedule.runs>0) bench.phase=CableBench::Tools;
                else step=Step::Link;
                break;
            case Step::Link:
                if(links<cfg.count)
                {
                    const bool branch=branchView();
                    if(branch)
                    {
                        const int pole=pickedPole?pickedPole:branchPole?-branchPole:1;
                        if(!canMateBranch(lead,pole)) return Result::Inactive;
                        if(!branchPole) { branchPole=pole; return Result::Ok; }
                        branchPole=0;
                    }
                    linkedMask|=1ULL<<lead;
                    ++links;
                    // The player seats one complete Y pair by hand, plus and
                    // minus. The crew repeats it on every other branch lead,
                    // so only the leads that go straight to an input remain.
                    if(branch) links+=seatBranchLeads();
                    for(int i=0;i<cfg.count;++i) if(!linked(i)) { lead=i; break; }
                }
                else
                {
                    if(!beginPlug()) return Result::Inactive;
                    advancePlug(seconds);
                }
                break;
            case Step::Check:
                phone=true;
                step=Step::Monitor;
                meter.advance(cfg,0.,true,fault);
                break;
            default: return Result::Inactive;
        }
        return Result::Ok;
    }
    Result reply(int choice)
    {
        if (step != Step::Monitor || !phone) return Result::Inactive;
        if (choice != requiredReply()) { deductions += 5; return Result::Wrong; }
        settledPolicy=meter.policy;
        if(cfg.park()) step=Step::Manage;
        else finish();
        return Result::Ok;
    }
    // Available only on the dispatch card, after the normal quote and payment.
    // Keep the paid routing, meter and balance. No simulated household time or
    // park months pass while the crew completes the physical installation.
    bool skipInstallation()
    {
        if(!paid || stage!=Stage::Delivery || freightT!=0. || !receipt.valid() ||
           cfg.count<1 || cfg.count>energy::maxPanels || cfg.count!=original.count || installationChanged()) return false;
        unsigned sockets=0;
        for(int i=0;i<cfg.count;++i)
        {
            if(!routing::tail(cfg,cfg.lines[i].port)) continue;
            const int port=leadPort(i);
            if(port<0 || port>=maxDCRuns) return false;
            sockets|=1u<<port;
        }
        freightT=1.;
        boxes=4;
        opening=4.;
        startWork();
        if(cfg.roof()) prepare();
        ladderSet=cfg.roof();
        rung=ladderSet?cfg.rungs():0.;
        lift=1.;
        rig.cursor=rig.size;
        index=cfg.count;
        fastener=0;
        bench.run=receipt.schedule.runs;
        linkedMask=(1ULL<<cfg.count)-1;
        seatedPorts=sockets;
        links=routeCount();
        smartPage=cfg.needsMeter()?4:0;
        step=Step::Check;
        // Use the ordinary AC acceptance gate. Advance only the transient
        // plug animation, never the household clock or the simulation year.
        ACInput input;
        input.direction=1;
        for(int frame=0;frame<40 && !live();++frame) operateAC(.10,input);
        if(!ac.tested() || reply(requiredReply())!=Result::Ok) return false;
        skippedInstallation=true;
        celebration=3.6;
        return true;
    }
    bool canFinishPanels() const
    {
        if(stage!=Stage::Work || editing || phone || index<=0 || index>=cfg.count) return false;
        // Outside a balcony, the initial rig walks all panel numbers before
        // the first module is installed. It cannot certify the first lesson.
        if(rigging()) return cfg.balcony();
        return step>=Step::Frame && step<=Step::Brace;
    }
    bool batchable() const
    {
        if(crewLeft>0.) return false;
        if(canFinishPanels()) return true;
        if(!paid || stage!=Stage::Work || editing || phone || live() || wallTravel>0.) return false;
        return rigging() || (fastening() && fastener>0) || (step==Step::Link && links<cfg.count);
    }
    // Rails, joins and bolts share the same empty-rack camera. The roof
    // hook close-up, the finished array and the wiring have distinct shots.
    // Suppress only the repeat footage, never the underlying crew() action.
    bool firstCrewShot()
    {
        if(!batchable()) return false;
        const unsigned shot=canFinishPanels()?1u:linkView()?2u:
            rigging()?(rig.active().type==Part::RoofHook?4u:8u):16u;
        const bool first=(crewShots&shot)==0;
        crewShots|=shot;
        return first;
    }
    bool beginCrewMotion()
    {
        if(!batchable()) return false;
        // Roof hooks have their own longer tile / fitting / replacement sequence.
        if(rigging() && !rig.finished() && rig.active().type==Part::RoofHook) return false;
        driver=detail=holdingStone=false;
        torque=placement=0.;
        crewLeft=1.;
        return true;
    }
    bool advanceCrewMotion(double dt)
    {
        if(crewLeft<=0. || dt<=0.) return false;
        crewLeft=std::max(0.,crewLeft-dt);
        if(crewLeft>1.e-8) return false;
        crewLeft=0.;
        return true;
    }
    double crewProgress(int ordinal,int count) const
    {
        // Start in order, settle every group on the same one-second clock.
        const double offset=count>1?.36*ordinal/(count-1):0.;
        const double t=std::clamp((1.-crewLeft-offset)/(count>1?.60:.95),0.,1.);
        return t*t*(3.-2.*t);
    }
    // Repeat the current task during training. Once the first module is
    // installed, a single request completes all remaining mechanical work.
    int crew()
    {
        if(!batchable()) return 0;
        int n=0;
        placement=0.;
        detail=false;
        torque=0.;
        if(canFinishPanels())
        {
            n=cfg.count-index;
            holdingStone=driver=false;
            wallTravel=shiftU=shiftV=skew=0.;
            lift=1.;
            fastener=0;
            rig.cursor=rig.size;
            index=cfg.count-1;
            advancePanel(); // battery / inverter, then cable bench and wiring
        }
        else if(rigging())
        {
            const Part kind=rig.active().type;
            while(!rig.finished() && rig.active().type==kind) { ++rig.cursor; ++n; }
            holdingStone=false;
            driver=false;
            nextPiece();
        }
        else if(fastening())
        {
            n=jointCount()-fastener;
            fastener=0;
            driver=false;
            if(cfg.wall() && step==Step::Clamp) { step=Step::WallAnchor; wallTravel=1.; }
            else if(step==Step::WallAnchor) step=Step::Brace;
            else advancePanel();
        }
        else if(step==Step::Link)
        {
            n=cfg.count-links;
            links=cfg.count;
            branchPole=0;
            linkedMask=(1ULL<<links)-1;
        }
        return n;
    }

    void finish()
    {
        step=Step::Finish;
        if(paid) celebration=3.6;
        review=Review{};
        review.hour=meter.hour;
        review.display(cfg,meter);
    }
    bool manage(int option,int batch=1)
    {
        if(step!=Step::Manage || !phone || !cfg.park() || farm.month<0 || farm.month>=12) return false;
        // Buying hardware never consumes a month. Settle a full season using
        // the same month-by-month dispatch, including stored energy and wear.
        if(option!=1 && option!=6) return farm.operate(option,0.,cfg.watts(),batch);
        auto draft=farm;
        do
        {
            if(!draft.operate(1,parkPotential(cfg,draft.month),cfg.watts())) return false;
        } while(option==6 && draft.month<12);
        farm=draft;
        if(farm.month==12) finish();
        return true;
    }
    bool nextParkYear()
    {
        if(!cfg.park() || !finished() || farm.month!=12) return false;
        farm.month=0;
        if(farm.years<1000000000) ++farm.years;
        step=Step::Manage;
        phone=true;
        celebration=0.;
        return true;
    }
    double usedYear() const { return cfg.usedYear(finished() ? settledPolicy : meter.policy); }
    double kWhMonth(int month) const { return cfg.kWhMonth(month,finished()?settledPolicy:meter.policy); }
    double year() const
    {
        double kWh=0.;
        for(int i=0;i<12;++i) kWh+=kWhMonth(i);
        return kWh;
    }
};
}

#include "SolarUpgrade.inl"
#include "SolarEnvironment.inl"
