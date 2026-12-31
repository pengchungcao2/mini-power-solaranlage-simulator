#pragma once

#include "SolarModel.h"
#include "SolarPhoneControls.h"
#include <memory>
#include "SolarLabSpecs.h"
#include "SolarSelection.h"

namespace solar
{
// A trial owns its equipment and clock. A snapshot of the installed home
// supplies the same weather, EV trip state and start energy to all three.
struct TestBench
{
    // Fixed AC-in / AC-out test points for sensitivity analysis. PV has
    // already been converted to household power. Neither a second PV loss
    // nor a separate standby draw belongs in the comparison.
    struct StorageCycle
    {
        enum Source { Standard, Notebookcheck, Chip, Smartzone, P1Meter, Energienerds, ComputerBildAC, EnergienerdsAC, TechtestAC, LabReference };
        Source source=Standard;
        double roundTrip=Life::efficiency*Life::efficiency;
        const char* reference="";
        bool calibrated=false;
        double oneWay() const { return source==Standard?Life::efficiency:std::sqrt(roundTrip); }
    };
    static StorageCycle measuredCycle(const Build& b)
    {
        using Cycle=StorageCycle;
        const auto profile=storagecycle::forBuild(b);
        if(profile.count) return {Cycle::LabReference,storagecycle::nominalCycle(profile),
                                  profile.path==storagecycle::Path::AC?"AC":"PV",true};
        if(b.hasACStore())
        {
            constexpr Cycle::Source lab[]={Cycle::ComputerBildAC,Cycle::EnergienerdsAC,Cycle::TechtestAC,Cycle::EnergienerdsAC};
            // New AC models have a calibrated profile above. An unknown
            // model must never reuse another device's test attribution.
            if(b.acStore>=int(std::size(lab))) return {};
            return {lab[b.acStore],acStores[b.acStore].roundTrip};
        }
        if(const auto* model=b.labModel())
        {
            if(model->coupling==2)
                return {Cycle::LabReference,efficiency::bufferTrip(model->key).percent*.01,"DC"};
            if(model->wh && model->roundTrip>0. && model->roundTrip<=100. && model->reference[0])
                return {Cycle::LabReference,model->roundTrip*.01,model->reference};
            return {};
        }
        if(b.stationCount()!=1 || b.paired()) return {};
        // Separate setups, not an extrapolation from the stand-alone units.
        // https://www.p1meter.nl/anker-solix/solarbank-3-pro/review/
        if(b.unit==2 && b.pack==1 && b.packs==1) return {Cycle::P1Meter,.833};
        // https://energienerds.de/anker-solix-solarbank-4-e5000-pro-test/
        if(b.unit==4 && b.pack==2 && b.packs==1) return {Cycle::Energienerds,.815};
        if(b.packs || b.pack>=0) return {};
        switch(b.unit)
        {
            // Notebookcheck 1030280, AC charge 2651 Wh and discharge 2127 Wh at 400 W.
            case 2: return {Cycle::Notebookcheck,.8023};
            // CHIP "Hausnetz-Akku-Hausnetz" and SMARTzone, src/lab-evidence.json.
            case 4: return {Cycle::Chip,.735};
            case 5: return {Cycle::Smartzone,.8197};
            case 7: return {Cycle::Chip,.739};
            case 16: return {Cycle::Chip,.651};
            default: return {};
        }
    }
    struct Result
    {
        int unit=0, stations=1, wh=0, ac=0, extraPacks=0;
        StorageCycle cycle{};
        Policy policy=Policy::Self;
        double pv=0., used=0., saved=0., imported=0., exported=0., demand=0.;
        double charge=0., discharge=0., unmet=0., startWh=0., gridCost=0.;
        double local[30]{}, grid[30]{};
        // Ageing over the test: equivalent full cycles, remaining storage
        // capacity (minus one without storage) and module power.
        double cycles=0., health=-1., modules=1.;
        bool aging=true;
        double coverage() const { return demand>0.?used*100./demand:0.; }
    };
    Result columns[3]{};
    // New columns age unless a caller needs the installation's exact trace.
    static inline bool agingDefault=true;
    // Switches in the settings, for this session: either part of the
    // ageing and the saving from charging by price can be left out.
    static inline bool storageAgingOn=true,moduleAgingOn=true,smartTariffOn=true;
    static constexpr int speeds[]={60,600,3600,21600,86400,360000,604800,2592000,10800000};
    static constexpr int speedCount=int(sizeof(speeds)/sizeof(speeds[0]));
    int days=30, previousView=0, speed=3600;
    bool demo=false, paused=false;
    double elapsed=0.; // hours from the captured civil time

    enum class Jump { Day,ThreeDays,FiveDays,Week,Month,Year };
    int slices() const { return (periods*units()+stride-1)/stride; }
    int sliceWidth() const { return days==1 && periods>1?stride/24:stride; }
    bool hourly() const { return days==1 && periods==1; }
    int intervals() const { return periods; }
    // Product portraits need the full eligible catalogue. Interactive trials
    // filter it at the boundary, before either picker sees numeric indices.
    int choices() const { return count; }
    int choice(int col) const { return valid(col) && !upgradeView()?trials[col].choice:-1; }
    int option(int i) const { return i>=0 && i<count?options[i]:-1; }
    int mapOption(int i) const { return i>=0 && i<count?powerIndex[i]-1:-1; }
    bool libraryOnly() const { return !eligible.empty(); }
    bool noMatch() const { return libraryOnly() && count==1 && !homeSelected; }
    bool canChoose(int col) const { return !noMatch() && valid(col) && !upgradeView() && (!libraryOnly() || demo || col!=0); }
    int firstChoice() const { return libraryOnly() && count>1 && !homeSelected?1:0; }
    void filterChoices(const std::vector<std::string>& keys)
    {
        if(!count || upgradeView()) return;
        using Option=std::pair<int,int>; // device or trial, plus one-based MAP0 power class
        auto item=[&](int i) { return Option{options[i],powerIndex[i]}; };
        const bool fresh=eligible.empty();
        if(fresh)
            for(int i=0;i<count;++i) eligible.push_back(item(i));
        const Option previous[]={item(choice(0)),item(choice(1)),item(choice(2))};
        count=1; // the installation is a reference, never a catalogue grant
        homeSelected=false;
        selectedPacks=0;
        const Option originalItem{base.unit,base.map0()?base.map0Index()+1:0};
        for(const auto& token:keys)
        {
            const int index=Selection::index(token);
            if(index<0) continue;
            if(const int pack=Selection::pack(index);pack>=0) selectedPacks|=1u<<pack;
            if(Selection::group(index)==3 || !unlocked(Selection::group(index))) continue;
            const int map=Selection::map(index),lab=Selection::lab(index);
            const int unit=map>=0?mapSeries::first+base.map0Modules():
                lab>=0?deviceCount+lab:Selection::unit(index);
            const Option wanted{unit,map+1};
            if(std::find(eligible.begin()+1,eligible.end(),wanted)==eligible.end())
            {
                if(wanted==originalItem) homeSelected=true;
                continue;
            }
            int i=1;
            while(i<count && item(i)!=wanted) ++i;
            if(i!=count) continue;
            options[count]=unit;
            powerIndex[count++]=map+1;
        }
        // A second load can remove or reorder choices. Never reinterpret
        // a running lane's old index as permission for a different product.
        bool refresh=false;
        for(int col=0;col<3;++col)
        {
            auto& lane=trials[col];
            if(!canChoose(col))
            {
                if(lane.choice) { restoreSetup(col); refresh=true; }
                continue;
            }
            int i=firstChoice();
            while(i<count && item(i)!=previous[col]) ++i;
            if(!fresh && i<count)
            {
                lane.choice=i;
                // A library reload can revoke a trial pack. Restore that
                // trial, never the commissioned hardware in the home.
                for(int s=0;s<lane.system.stationCount();++s)
                    if(lane.system.stationPacks(s)>packLimit(lane.system,s,lane.system.stationPack(s)))
                    { restoreSetup(col,i); refresh=true; break; }
            }
            else
            {
                // Demo A is a trial too. For a live project only the real
                // installation is exempt, and only in the reference lane.
                const int start=firstChoice();
                const int next=start+(col-int(!demo && start))%(count-start);
                if(lane.choice || next) { restoreSetup(col,next); refresh=true; }
            }
        }
        if(refresh) replay();
    }
    bool unlocked(int group) const { return group==0 || (group==1?allowBrands:group==2 && allowHall); }
    static bool fitsLabModel(const Build& system,const LabModel& model)
    {
        if(system.count<1) return false;
        if(std::string_view(model.key)=="sf4000mixpro")
            return system.count*system.watts()<=model.pv && pvplan::mixSeries(system).groups>0;
        // An AC battery has no PV ports. Keep the existing microinverter.
        return model.coupling==1?system.microPV() && system.count<=system.inputs():
            system.count<=model.inputs && system.count*system.watts()<=model.pv;
    }
    // Called before opening a fresh comparison. A new demo panel count
    // rebuilds the menu from the same entitlements, never from a saved rig.
    void setLabPasses(const Career& profile)
    {
        allowBrands=profile.owns(Career::brandPass);
        allowHall=profile.owns(Career::hallPass);
    }
    bool upgradeView() const { return proposalCents>0; }
    int upgradeCents() const { return proposalCents; }
    int city() const { return base.city; }
    const weather::LocalClimate& location() const { return base.localWeather; }
    void setRearSetting(bool enabled)
    {
        if(!count) return;
        bool changed=base.rearEnabled!=enabled;
        base.rearEnabled=enabled;
        for(auto& t:trials)
        {
            changed|=t.system.rearEnabled!=enabled;
            t.system.rearEnabled=enabled;
        }
        if(!changed) return;
        baseline.applyEnvironment(base);
        if(captured)
        {
            auto initial=std::make_shared<Life>(*captured);
            initial->applyEnvironment(base);
            captured=initial;
        }
        replay();
    }
    bool setCity(int index,weather::LocalClimate local={})
    {
        if(!count || upgradeView() || index<0 || index>=weather::cityCount ||
           (index==base.city && local==base.localWeather) || (local.cell>=0 && (!local.active(index) || !local.valid()))) return false;
        // Change only the comparison. Rebuild each column's climate from
        // the captured instant without resetting the equipment or load plan.
        base.city=index;
        base.localWeather=local;
        for(auto& t:trials) { t.system.city=index; t.system.localWeather=local; }
        replay();
        return true;
    }
    int panels() const { return base.count; }
    int watts() const { return base.watts()*base.count; }
    Site site() const { return base.site; }
    int month() const { return baseline.month; }
    int day() const { return baseline.day; }
    int year() const { return baseline.year; }
    double hour() const { return baseline.hour; }
    int sliceMonth(int i) const { return 1+(month()-1+std::clamp(i,0,slices()-1)*stride)%12; }
    double horizon() const { return edges[slices()]; }
    bool finished() const { return count>0 && elapsed>=horizon(); }
    double progress() const { return horizon()>0.?elapsed/horizon():0.; }
    const Build& originalSetup() const { return base; }
    const Build& setup(int col) const { return valid(col)?trials[col].system:base; }
    const Life& live(int col=0) const { return valid(col)?trials[col].home:baseline; }
    // Installed rows keep their slot identity, even for repeated models.
    // Uninstalled types start disabled. The vehicle is always the last row.
    struct Load
    {
        int kind=-1,watts=0,mode=-1,start=0,end=0;
        bool ev=false,wallbox=false,blocked=false,extra=false;
        int duration() const { return (end-start+1439)%1440+1; }
        bool enabled() const { return mode>=0; }
        bool operator==(const Load&) const=default;
    };
    int loadCount() const { return int(loads.size()); }
    Load loadAt(int row) const
    {
        if(row<0 || row>=loadCount()) return {};
        auto item=loads[row];
        item.blocked=item.wallbox && loads.back().enabled();
        return item;
    }
    Load originalLoadAt(int row) const
    {
        if(row<0 || row>=loadCount()) return {};
        auto item=originalLoads[row];
        item.blocked=item.wallbox && originalLoads.back().enabled();
        return item;
    }
    bool loadsChanged() const { return loads!=originalLoads; }
    bool setLoads(const std::vector<Load>& rows)
    {
        if(!count || upgradeView() || rows.size()!=loads.size()) return false;
        auto next=loads;
        for(int i=0;i<loadCount();++i)
        {
            const auto& src=rows[i];
            auto& dst=next[i];
            if(src.kind!=dst.kind || src.ev!=dst.ev || src.mode< -1 || src.mode>1 ||
               src.start<0 || src.start>=1440 || src.end<0 || src.end>=1440) return false;
            dst.mode=src.mode;
            dst.start=src.start;
            dst.end=src.end;
        }
        if(next==loads) return false;
        loads=std::move(next);
        replay();
        return true;
    }
    bool setLoad(int row,int mode,int start,int end)
    {
        if(row<0 || row>=loadCount()) return false;
        auto next=loads;
        next[row].mode=mode;
        next[row].start=start;
        next[row].end=end;
        return setLoads(next);
    }
    bool resetLoads() { return setLoads(originalLoads); }
    static constexpr int acMinimum=100, acStandard=800;
    int acMaximum(int col) const
    {
        if(!valid(col)) return 0;
        const auto& b=setup(col);
        // Comparison rules for the shared house connection. Extra storage
        // does not multiply the number of grid connections.
        if(const int stream=b.streamACPowerW()) return stream;
        if(b.solarbankMaxACStore()) return b.nep()?int(b.installedACW()):maxACDedicatedW;
        if(b.hasACStore()) return acStores[b.acStore].acOut;
        if(const auto* model=b.labModel())
        {
            // The continuous grid rating is independent of retail price,
            // battery charge power and the backup socket. A DC buffer
            // retains the installed microinverter's connection.
            if(model->coupling==2) return std::min(int(b.installedACW()),model->ac);
            if(trials[col].mode==Policy::Self && b.dynamicMSA2Pair()) return Build::msa2DualW;
            return std::string_view(model->key)=="sbmaxac"?maxACDedicatedW:model->ac;
        }
        if(b.singleE2700()) return Build::e2700MaxACW;
        if(b.hiBatteryX() || b.hiBatteryAC()) return Build::hb4020ACW;
        switch(b.unit)
        {
            case 1: return 1600;
            case 4: return 2500;
            case 16:
                for(int s=0;s<b.stationCount();++s)
                    if(extensionWh(16,b.stationPack(s),b.stationPacks(s))>0) return 3000;
                return 2500;
            case 17: return 2000;
            case 18: return 4000;
            case 19: return 2800;
            case 23: case 24: return 2400;
            default: return int(b.installedACW());
        }
    }
    int pendingAC() const { return requestedWatts; }
    int pendingColumn() const { return requestedColumn; }
    void cancelAC() { requestedColumn=-1; requestedWatts=0; }
    bool signedAC(int col) const
    {
        return valid(col) && setup(col).comparisonAC.watts>acStandard && setup(col).acLimitW()>acStandard;
    }
    bool installedAC(int col) const
    {
        return valid(col) && !demo && !setup(col).comparisonAC.watts && setup(col).installedACW()>acStandard;
    }
    // A request above the standard connection is a draft. It changes no
    // power, clock or savings until the matching document has been signed.
    bool requestAC(int col,int watts)
    {
        cancelAC();
        if(!valid(col) || upgradeView() || watts<acMinimum || watts>acMaximum(col) ||
           (watts%100 && watts!=acMaximum(col)) || watts==setup(col).acLimitW()) return false;
        if(watts>acStandard)
        {
            requestedColumn=col;
            requestedWatts=watts;
        }
        else applyAC(col,watts);
        return true;
    }
    bool signAC(int col,int watts)
    {
        if(!valid(col) || upgradeView() || col!=requestedColumn || watts!=requestedWatts ||
           watts<=acStandard || watts>acMaximum(col)) return false;
        cancelAC();
        applyAC(col,watts);
        return true;
    }
    struct PreviewSize { int width,height; };
    // At least 1.5 samples per HUD pixel up to the original 654 x 360 cap.
    // Only grow while the bench remains open. Dragging a window edge back
    // and forth cannot repeatedly reallocate the three targets.
    static constexpr PreviewSize previewSize(int width,int height,int allocated=0)
    {
        if(width<=0 || height<=0)
            return allocated==240?PreviewSize{436,240}:allocated==320?PreviewSize{582,320}:PreviewSize{654,360};
        if(allocated<=240 && (width<=960 || height<=540)) return {436,240};
        if(allocated<=320 && (width<=1280 || height<=720)) return {582,320};
        return {654,360};
    }
    // The orbit, house and module poses are common to all three cameras.
    // Only the equipment selectors can change a column's visible geometry.
    // A different energy policy still has its own meter and playback state.
    int renderSource(int col) const
    {
        if(!valid(col)) return -1;
        // A Tigo-only change can leave every inverter and input identical.
        // The quoted column still needs its own panel and cable geometry.
        if(upgradeView()) return col==1?1:0;
        const auto& b=setup(col);
        for(int i=0;i<col;++i)
        {
            const auto& a=setup(i);
            if(a.labModel()!=b.labModel() || a.unit!=b.unit || a.map0KW()!=b.map0KW() ||
               a.peer!=b.peer || a.third!=b.third || a.dock!=b.dock ||
               a.acStore!=b.acStore || a.acStoreOffset!=b.acStoreOffset ||
               a.directStations!=b.directStations || a.meterLan!=b.meterLan || a.meterId!=b.meterId || a.count!=b.count) continue;
            bool same=true;
            for(int s=0;s<b.stationCount();++s)
                if(a.stationPack(s)!=b.stationPack(s) || a.stationPacks(s)!=b.stationPacks(s)) same=false;
            // Cycling back to the same hybrid via another device can reset
            // its port assignment without moving any of the cable bends.
            for(int j=0;same && j<b.count;++j) same=a.lines[j].port==b.lines[j].port;
            if(same) return i;
        }
        return col;
    }
    double peak() const
    {
        double top=.001;
        for(const auto& row:columns)
            for(int i=0;i<slices();++i) top=std::max(top,row.local[i]+row.grid[i]);
        return top;
    }

    void open(const Build& system,Policy mode,const Life& home,bool example,int returnView,int demoCount=2,int demoCity=0,int duration=30,bool usePractice=false,bool keepLoads=false)
    {
        const auto previous=keepLoads && demo && example?loads:std::vector<Load>{};
        startTrial(system,mode,home,example,returnView,demoCount,demoCity,duration,usePractice,nullptr,0);
        if(!previous.empty()) setLoads(previous);
    }

    void openSession(const Game& game,const Life& home,int returnView)
    {
        if(!home.active && game.finished())
        {
            // Before first use, the phone selection belongs to the coming
            // household. Leave the settled year, award and real clock intact.
            auto preview=std::make_unique<Game>(game);
            Life first;
            preview->initializeEnvironment();
            solarphone::startClock(*preview,first);
            open(preview->cfg,preview->settledPolicy,first,false,returnView);
            return;
        }
        open(game.cfg,game.settledPolicy,home,game.step==Step::Select,returnView);
    }

    // Test a validated quote, even when the project budget is insufficient.
    // Never reserve funds, change the draft, or put the installation offline.
    bool openUpgrade(const Game& game,const Life& home,int returnView,int offerIndex,int tigoPanel=-1)
    {
        if(!home.active || home.isolated || !home.currentBuild(game.cfg) ||
           !retrofit::canPlan(game) || game.replacement.active) return false;
        Build next;
        int cost;
        if(tigoPanel>=0)
        {
            const auto offer=game.tigoQuote(home,tigoPanel);
            if(!game.previewTigo(offer,next)) return false;
            cost=offer.priceCents;
        }
        else
        {
            const auto offer=game.upgradeOffer(offerIndex);
            if(offer.locked || !game.previewUpgrade(offer,next)) return false;
            cost=offer.dueCents;
        }
        if(cost<=0) return false;
        startTrial(game.cfg,game.settledPolicy,home,false,returnView,0,0,365,false,&next,cost);
        finish();
        return true;
    }

private:
    void startTrial(const Build& system,Policy mode,const Life& home,bool example,int returnView,
                    int demoCount,int demoCity,int duration,bool usePractice,const Build* proposal,int cents)
    {
        proposalCents=cents;
        eligible.clear();
        selectedPacks=0;
        homeSelected=false;
        demo=example;
        practiceMode=usePractice;
        previousView=returnView;
        if(demo)
        {
            const int n=std::clamp(demoCount,1,40);
            base=Build{n>=12?Site::Tile:Site::Garden,0,n<=2?0:n<=4?1:n<=8?18:4,n};
            if(n<=2 && system.fence() && system.flex())
                base=Build{Site::Fence,3,n==1?hms400:bdm600x,n};
            base.rearEnabled=system.rearEnabled;
            if(n>=12) { base.unit=mapSeries::first; base.fitMeter(); }
            base.city=std::clamp(demoCity,0,weather::cityCount-1);
            base.configureStations();
        }
        else base=system;
        base.comparisonAC={};
        cancelAC();
        original=demo?Policy::Self:mode;
        if(!demo && home.active) baseline=home;
        else baseline.begin(base,original,2027,6,1,8.);
        if(proposal)
        {
            // Same normal-service assumptions as economics::Cache::capture.
            // A selected weather trial, EV charge, tariff and reserve remain.
            baseline.autoEvents=false;
            baseline.faulted=baseline.called=baseline.isolated=false;
            baseline.snow=baseline.hail=false;
        }
        else baseline.batteryLeg=Life::efficiency;
        // Only the test interval appears on the meters. Preserve civil
        // time, simulation day index, private timers and charge in both stores.
        baseline.total={};
        baseline.ownDrawWh=0.;
        baseline.acceptedWh=baseline.withdrawnWh=0.;
        baseline.today={};
        baseline.recent={};
        std::fill_n(baseline.removedCount,roomKinds,0);
        std::fill_n(baseline.removedKWh,roomKinds,0.);
        std::fill_n(baseline.removedTodayKWh,roomKinds,0.);
        baseline.startMinute=Life::minuteOfDay(baseline.hour);
        baseline.historyComplete=true;
        // The household's break-even date and purchase threshold refer to
        // its original ledger. Trials price their own equipment separately.
        baseline.paybackDay=baseline.paybackMinute=-1;
        baseline.paybackInvestmentCents=0;
        baseline.setInvestment(0,0);
        baseline.ev.total={};
        baseline.ev.today={};
        baseline.ev.total.start=baseline.ev.today.start=baseline.ev.stored;
        captured=std::make_shared<const Life>(baseline);
        originalLoads.clear();
        bool present[roomKinds]{};
        for(int i=0;i<baseline.installed;++i)
        {
            const auto& a=baseline.apps[i];
            present[a.kind]=true;
            originalLoads.push_back({a.kind,a.watts,a.mode,a.start*60+a.startMinute,
                                     a.end*60+a.endMinute,false,baseline.wallbox(i)});
        }
        for(int kind=0;kind<roomKinds;++kind)
        {
            if(present[kind] || catalogue[kind].watts<=0) continue;
            const RoomDevice a(kind);
            originalLoads.push_back({kind,a.watts,-1,a.start*60+a.startMinute,a.end*60+a.endMinute,
                                     false,std::string_view(roomIds[kind])=="wallbox",false,true});
        }
        const auto& car=baseline.ev.cfg;
        originalLoads.push_back({-1,car.maxW(),car.enabled?1:-1,0,0,true});
        loads=originalLoads;
        trials.resize(3);
        for(auto& t:trials)
        {
            t.system=base;
            if(demo) t.system.comparisonAC.watts=std::min(acStandard,int(t.system.installedACW()));
            t.mode=original; t.choice=0; t.clearPacks();
        }
        std::fill_n(powerIndex,maxOptions,0);
        count=1;
        options[0]=base.unit; // the original includes commissioned packs and peers
        auto offer=[&](int unit)
        {
            if(unit!=base.unit || base.paired() || base.packs || base.hasACStore()) options[count++]=unit;
        };
        if(proposal)
        {
            trials[1].system=*proposal;
            // Prevent the fast path for identical systems from copying A
            // onto B after a PV extension or a change to the Tigo mask.
            trials[1].choice=1;
        }
        else if(base.count>4)
        {
            if(base.count<=12 && !base.tigoMask)
            {
                if(base.count<=8) offer(2);
                offer(4); offer(16);
                if(base.count<=8) offer(18);
                if(base.count<=6) offer(19);
            }
            offer(base.hybrid(false));
            offer(base.hybrid(true));
            if(base.solarbankMaxFits()) offer(solarbankMaxUnit);
            if(base.count>=12 && !base.tigoMask)
            {
                for(int i=0;i<mapSeries::models;++i)
                    if(base.map0Fits(i) && (!base.map0() || i!=base.map0Index()))
                    {
                        powerIndex[count]=i+1;
                        options[count++]=mapSeries::first+base.map0Modules();
                    }
                offer(20); offer(21);
            }
        }
        else
        {
            offer(2); offer(4);
            if(base.count<=2) offer(0);
            if(const int flex=base.flexUnit();flex>=0) offer(flex);
            for(int unit:{1,3,5,6,7,16,17}) offer(unit);
            if(base.count==4) { offer(18); offer(19); }
            offer(23);
        }
        if(!proposal && !base.tigoMask && base.count>=4 && base.count<=8) { offer(22); offer(24); }
        if(!proposal && !base.tigoMask)
            for(int i=0;i<labModelCount;++i)
            {
                const auto& model=labModels[i];
                if(i<labShopFirst && !(i<hallFirst?allowBrands:allowHall)) continue;
                if(fitsLabModel(base,model)) options[count++]=deviceCount+i;
            }
        speed=3600;
        days=duration==1 || duration==7 || duration==365?duration:30;
        reset();
    }
public:
    bool restart(int y,int m,int d,double h)
    {
        if(!captured || !std::isfinite(h)) return false;
        y=std::clamp(y,1,9998);
        m=std::clamp(m,1,12);
        d=std::clamp(d,1,Life::monthLength(y,m));
        if(h<0. || h>=24.) h=h<0.?0.:23.+59./60.;
        const auto& source=*captured;
        if(y==source.year && m==source.month && d==source.day && std::abs(h-source.hour)<1.e-9)
            baseline=source;
        else
        {
            // A new civil date uses its own solar calendar and event timers.
            // Reuse the captured household, not a previously completed trial.
            baseline.begin(base,original,y,m,d,h);
            baseline.copyHousehold(source);
            baseline.backup=source.backup;
            baseline.reservePercent=source.reservePercent;
            baseline.autoEvents=source.autoEvents;
            baseline.stored=source.stored;
            baseline.joint=source.joint;
            baseline.ev.configure(source.ev.cfg);
            baseline.ev.initialized=source.ev.initialized;
            baseline.ev.today.start=baseline.ev.total.start=baseline.ev.stored=source.ev.stored;
            // Rewind samples after applying the load plan. At an exact trip
            // departure a disabled vehicle must not already have travelled.
        }
        reset();
        return true;
    }
    bool period(int n)
    {
        if(!count || (days==n && periods==1) || (n!=1 && n!=7 && n!=30 && n!=365)) return false;
        days=n;
        reset();
        return true;
    }
    void reset()
    {
        if(!count) return;
        periods=stride=1;
        updateEdges();
        paused=false;
        playback={};
        rewind();
    }
    bool toggle()
    {
        if(!count) return false;
        if(finished()) reset();
        else paused=!paused;
        return !paused;
    }
    bool practice() const { return practiceMode; }
    // Replay the same comparison interval without changing its clock or inputs.
    void refreshStorageTemperature() { if(count) replay(); }
    void togglePractice()
    {
        if(!count || upgradeView()) return;
        practiceMode=!practiceMode;
        replay();
    }
    int faster(int dir=1)
    {
        int index=0;
        while(index<speedCount-1 && speed!=speeds[index]) ++index;
        if(dir) speed=speeds[(index+speedCount+(dir>0?1:-1))%speedCount];
        return speed;
    }
    void tick(double seconds)
    {
        if(paused || finished() || !count) return;
        playback.play(seconds,speed,[this](double hours)
        {
            const double step=std::min(horizon()-elapsed,hours);
            advance(step);
            return step;
        });
    }
    double effectiveSpeed() const { return paused?0.:playback.target==speed?playback.measured:double(speed); }
    void finish() { advance(horizon()-elapsed); }
    // Keep the installed home untouched. All columns advance through the same
    // load, weather and battery calculations as they do during playback.
    bool jump(Jump amount)
    {
        if(!count || amount<Jump::Day || amount>Jump::Year) return false;
        constexpr int fixedDays[]={1,3,5,7};
        const int n=amount<Jump::Month?fixedDays[int(amount)]:
            calendarDays(live(),amount==Jump::Month?1:12);
        const double hours=24.*n;
        // The quote compares one calendar year. Do not silently add a
        // second year when the last jump lands exactly on its anniversary.
        if(upgradeView() && days==365)
        {
            if(finished()) return false;
        }
        else extendThrough(elapsed+hours);
        advance(hours);
        return true;
    }
    // Explicit advancement is also useful for exact steps while paused.
    void advance(double hours)
    {
        if(!count || !std::isfinite(hours) || hours<=0. || finished()) return;
        const double target=std::min(horizon(),elapsed+hours);
        advanceColumns(elapsed,target);
        elapsed=target;
        if(finished()) paused=true;
    }

private:
    void advanceColumns(double start,double target,int only=-1)
    {
        for(int col=0;col<3;++col)
        {
            if(only>=0 && col!=only) continue;
            auto& t=trials[col];
            auto& out=columns[col];
            int match=0;
            while(match<col && !equivalent(t,trials[match])) ++match;
            if(match<col)
            {
                // Three unchanged copies use one climate calculation.
                t.home=trials[match].home;
                out=columns[match];
                continue;
            }
            auto& sim=t.home;
            double cursor=start;
            for(int i=0;i<slices() && cursor<target;++i)
            {
                if(cursor>=edges[i+1]) continue;
                const double next=std::min(target,edges[i+1]);
                const double used=sim.total.used,imported=sim.total.gridIn;
                age(t,cursor);
                sim.advance(t.system,t.mode,next-cursor);
                out.local[i]+=sim.total.used-used;
                out.grid[i]+=sim.total.gridIn-imported;
                cursor=next;
            }
            const auto& sum=sim.total;
            out.pv=sum.pv;
            out.used=sum.used;
            out.imported=sum.gridIn;
            out.exported=sum.gridOut;
            out.demand=sum.load;
            out.saved=sum.euro();
            out.gridCost=sum.gridCost();
            out.charge=sum.charge;
            out.discharge=sum.discharge;
            out.unmet=sum.unmet;
            const auto wear=worn(t,target);
            out.cycles=wear.cycles;
            out.health=t.aging && storageAgingOn && wear.storage.known?wear.storage.share:-1.;
            out.modules=t.aging && moduleAgingOn?wear.modules:1.;
        }
    }
    void restoreSetup(int col,int index=0)
    {
        auto& t=trials[col];
        if(requestedColumn==col) cancelAC();
        t.system=base;
        if(demo) t.system.comparisonAC.watts=std::min(acStandard,int(t.system.installedACW()));
        t.mode=original;
        t.choice=0;
        t.clearPacks();
        t.aging=agingDefault;
        if(index) chooseSetup(col,index);
    }

public:
    bool restore(int col)
    {
        if(!valid(col) || upgradeView()) return false;
        restoreSetup(col,canChoose(col)?firstChoice():0);
        replay();
        return true;
    }
    bool restoreAll()
    {
        if(!count || upgradeView()) return false;
        // All three changes belong to the same click. Only the final
        // comparison is observable, at the exact same calendar instant.
        for(int i=0;i<3;++i) restoreSetup(i,canChoose(i)?firstChoice():0);
        replay();
        return true;
    }
    bool cycle(int col,int delta)
    {
        if(!canChoose(col) || !delta) return false;
        const int start=firstChoice(),size=count-start;
        if(size<2 && trials[col].choice==start) return false;
        return choose(col,start+(trials[col].choice-start+size+(delta>0?1:-1))%size);
    }
    bool choose(int col,int index)
    {
        if(!canChoose(col) || index<firstChoice() || index>=count) return false;
        if(!index) return restore(col);
        chooseSetup(col,index);
        replay();
        return true;
    }
private:
    void chooseSetup(int col,int index)
    {
        auto& t=trials[col];
        if(requestedColumn==col) cancelAC();
        t.choice=index;
        auto& b=t.system;
        const int modules=b.map0()?b.map0Modules():base.map0Modules();
        b=base;
        b.acStore=-1; b.acStoreOffset=0;
        b.comparisonAC.mapIndex=powerIndex[t.choice]-1;
        const int chosen=powerIndex[t.choice]?mapSeries::first+modules:options[t.choice];
        b.comparisonAC.product=chosen>=deviceCount?chosen-deviceCount:-1;
        // Unit IDs still select the existing cable routing family only.
        // The private model supplies its own enclosure and electrical data.
        const auto* model=b.labModel();
        b.unit=model?(model->coupling==1?base.unit:model->wh?7:0):chosen;
        // A DC-only kit requires a separate grid converter. Reuse an
        // existing micro or use the demo's standard HMS-800, never the
        // original integrated system's battery or string inverter.
        if(model && model->coupling==2) b.unit=base.microPV()?base.unit:0;
        // A shared AC rack is the storage being compared. Keep both
        // PV circuits but never run the old rack beside its replacement.
        if(model && model->coupling==1) { b.sharedStore=-1; b.sharedOffset=0; }
        resetAC(col);
        b.configureStations();
        b.pack=b.peerPack=b.thirdPack=-1;
        b.packs=b.peerPacks=b.thirdPacks=0;
        t.clearPacks();
        if(b.unit!=base.unit || model || base.hasACStore()) b.fitMeter();
        // A new connection family cannot inherit out-of-range port
        // assignments from the old inverters. Keep array poses unchanged.
        if(base.unit!=b.unit && !(base.groupedPV() && b.groupedPV() && base.inputs()<=b.inputs()))
            for(int i=0;i<b.count;++i) b.lines[i].port=i;
    }
public:
    // HIT and Huawei select a different kit ID to change storage. MAX
    // uses a stack of ordinary expansion packs on the same base unit.
    static bool storageInKit(const Build& b) { return b.stringInverter() && !b.solarbankMax(); }
    int batteryFamilies(int col,int station=0) const
    {
        if(!validStation(col,station) || upgradeView()) return 0;
        const auto& b=setup(col);
        if(libraryOnly())
        {
            if(!canChoose(col) || (!choice(col) && !homeSelected)) return 0;
            if(storageInKit(b) && !b.map0())
            {
                const int other=b.unit+(b.storage()>0.?-1:1)*(b.huawei()?1:4);
                if(kitOption(other)<0) return 0;
            }
        }
        if(storageInKit(b)) return station==0?1:0;
        int n=0;
        for(int p=0;p<storagePackCount;++p) n+=packLimit(b,station,p)>0;
        return n;
    }
    bool canBattery(int col,int station=0) const { return batteryFamilies(col,station)>0; }
    // A selector may point at a compatible model when the physical stack
    // is empty. Keep that preference out of Build, the invoice and the AC
    // efficiency rules, where a missing pack must always have ID -1.
    int batteryPack(int col,int station=0) const
    {
        if(!validStation(col,station) || storageInKit(setup(col))) return -1;
        const auto& b=setup(col);
        if(b.stationPacks(station)>0) return b.stationPack(station);
        const int preferred=trials[col].preferred[station];
        if(packLimit(b,station,preferred)>0) return preferred;
        for(int p=0;p<storagePackCount;++p) if(packLimit(b,station,p)) return p;
        return -1;
    }
    int batteryPacks(int col,int station=0) const
    {
        if(!validStation(col,station)) return 0;
        const auto& b=setup(col);
        if(b.map0()) return b.map0Modules();
        return storageInKit(b)?int(b.storage()>0.):b.stationPacks(station);
    }
    int batteryLimit(int col,int station=0) const
    {
        if(!validStation(col,station)) return 0;
        const auto& b=setup(col);
        if(b.map0() && !station) return 3;
        return storageInKit(b)?int(station==0):packLimit(b,station,batteryPack(col,station));
    }
    bool setBattery(int col,int pack,int quantity,int station=0)
    {
        if(!canBattery(col,station) || quantity<0) return false;
        auto& t=trials[col];
        auto& b=t.system;
        if(storageInKit(b))
        {
            if(pack!=-1 || quantity>batteryLimit(col,station) || quantity==batteryPacks(col,station)) return false;
            if(b.map0()) b.unit=mapSeries::first+quantity;
            else
            {
                const int next=b.huawei()?20+quantity:b.unit+(quantity?4:-4);
                const int index=kitOption(next);
                if(index<0 && libraryOnly()) return false;
                b.unit=next;
                if(index>=0) t.choice=index;
            }
            // The LUNA kit has its own meter. Returning to the inverter
            // alone must restore the connection selected for this household.
            if(b.unit==base.unit) { b.meterLan=base.meterLan; b.meterId=base.meterId; }
            else b.fitMeter();
        }
        else
        {
            if(pack==-1 && !quantity) pack=batteryPack(col,station);
            const int limit=packLimit(b,station,pack);
            if(!limit || quantity>limit) return false;
            int& current=station==0?b.pack:station==1?b.peerPack:b.thirdPack;
            int& n=station==0?b.packs:station==1?b.peerPacks:b.thirdPacks;
            if(n==quantity && pack==batteryPack(col,station)) return false;
            t.preferred[station]=pack;
            if(!n && !quantity)
            {
                if(requestedColumn==col) cancelAC();
                if(signedAC(col)) applyAC(col,acStandard);
                return true;
            }
            current=quantity?pack:-1;
            n=quantity;
        }
        resetAC(col);
        replayColumn(col);
        return true;
    }
    bool batteryFamily(int col,int delta,int station=0)
    {
        if(!delta || batteryFamilies(col,station)<2) return false;
        const auto& b=setup(col);
        int pack=batteryPack(col,station);
        do pack=(pack+storagePackCount+(delta>0?1:-1))%storagePackCount;
        while(!packLimit(b,station,pack));
        return setBattery(col,pack,batteryPacks(col,station),station);
    }
    // Legacy keyboard and replay controls traverse every family/count
    // combination, including zero, in their original order.
    bool battery(int col,int delta,int station=0)
    {
        if(!delta || !canBattery(col,station)) return false;
        const auto& b=setup(col);
        const int n=batteryPacks(col,station);
        if(b.map0()) return setBattery(col,-1,(n+(delta>0?1:3))%4,station);
        if(storageInKit(b)) return setBattery(col,-1,1-n,station);
        int size=1,index=0;
        for(int p=0;p<storagePackCount;++p)
        {
            if(p==b.stationPack(station) && n>0) index=size+n-1;
            size+=packLimit(b,station,p);
        }
        index=(index+size+(delta>0?1:-1))%size;
        if(!index) return setBattery(col,-1,0,station);
        for(int p=0;p<storagePackCount;++p)
        {
            const int limit=packLimit(b,station,p);
            if(index<=limit) return setBattery(col,p,index,station);
            index-=limit;
        }
        return false;
    }
    bool aging(int col) const { return valid(col) && trials[col].aging; }
    // Whether the tables hold ageing terms for this column at all.
    bool agingKnown(int col) const
    {
        if(!valid(col)) return false;
        const auto& b=setup(col);
        return b.storage()>0 || (b.count>0 && labspecs::panel(b.panel).known());
    }
    bool toggleAging(int col)
    {
        if(!valid(col) || upgradeView()) return false;
        trials[col].aging=!trials[col].aging;
        replay();
        return true;
    }
    bool policy(int col,int dir=1)
    {
        if(!valid(col) || upgradeView() || !dir || !setup(col).totalStorage()) return false;
        auto& t=trials[col];
        t.mode=Policy((int(t.mode)+3+(dir>0?1:-1))%3);
        if(standby::pairedMSA2(t.system)) resetAC(col);
        replay();
        return true;
    }

private:
    struct Trial
    {
        Build system{};
        Life home{};
        Policy mode=Policy::Self;
        int choice=0;
        int preferred[3]{-1,-1,-1};
        // Storage and module ageing in a test of several years. Session only.
        bool aging=agingDefault;
        void clearPacks() { for(int& p:preferred) p=-1; }
    };
    // Ageing of one column after `hours` of the test. Storage fades by the
    // year or by its cycles, whichever is worse; modules by their linear warranty.
    struct Wear
    {
        double cycles=0.,modules=1.;
        labspecs::Health storage{};
    };
    static Wear worn(const Trial& t,double hours)
    {
        Wear w;
        const double years=std::max(0.,hours)/8760.;
        const double wh=t.system.totalStorage();
        const auto& sum=t.home.total;
        if(wh>0.) w.cycles=(sum.charge+sum.discharge)*1000./(2.*wh);
        if(wh>0.) w.storage=labspecs::health(labspecs::fade(labspecs::fact(labspecs::storageId(t.system))),years,w.cycles);
        w.modules=labspecs::moduleShare(t.system.panel,years);
        return w;
    }
    static void age(Trial& t,double hours)
    {
        auto& sim=t.home;
        if(!t.aging)
        {
            sim.capacityShare=sim.moduleShare=1.;
            return;
        }
        const auto wear=worn(t,hours);
        // Steps of a tenth and a twentieth of a percent: the month's solar
        // profile is rebuilt only when a share has moved by one step.
        sim.capacityShare=storageAgingOn && wear.storage.known?std::round(wear.storage.share*1000.)/1000.:1.;
        sim.moduleShare=moduleAgingOn?std::round(wear.modules*2000.)/2000.:1.;
    }

    Build base{};
    Life baseline{};
    std::shared_ptr<const Life> captured;
    std::vector<Load> originalLoads,loads;
    void applyLoads(Life& home) const
    {
        home.trialLoads.clear();
        for(int i=0;i<loadCount()-1;++i)
        {
            const auto& row=loads[i];
            if(row.extra && (!row.enabled() || (row.wallbox && loads.back().enabled()))) continue;
            auto& a=row.extra?home.trialLoads.emplace_back(row.kind):home.apps[i];
            a.mode=row.mode;
            a.start=row.start/60; a.startMinute=row.start%60;
            a.end=row.end/60; a.endMinute=row.end%60;
        }
        const auto& row=loads.back();
        auto& car=home.ev;
        if(row.enabled()!=car.cfg.enabled)
        {
            auto config=car.cfg;
            config.enabled=row.enabled();
            car.configure(config);
        }
        car.plugFrom=row.mode==0?row.start:0;
        car.plugTo=row.mode==0?row.end:0;
    }
    PlaybackBudget playback{};
    std::vector<Trial> trials;
    bool practiceMode=false;
    int proposalCents=0;
    int requestedColumn=-1, requestedWatts=0;
    void applyAC(int col,int watts)
    {
        trials[col].system.comparisonAC.watts=watts;
        replayColumn(col);
    }
    // A signature belongs to one exact assembly in one column. New
    // equipment, including a different storage count, starts at 800 W.
    void resetAC(int col)
    {
        if(requestedColumn==col) cancelAC();
        trials[col].system.comparisonAC.watts=std::min(acStandard,acMaximum(col));
    }
    Policy original=Policy::Self;
    bool allowBrands=false,allowHall=false;
    std::vector<std::pair<int,int>> eligible;
    bool homeSelected=false;
    static_assert(storagePackCount<=32);
    unsigned selectedPacks=0;
    int packLimit(const Build& b,int station,int pack) const
    {
        if(pack<0 || pack>=storagePackCount) return 0;
        const int limit=b.stationPackLimit(station,pack);
        // Selecting MS-A2 also selects its one allowed matching peer.
        if(pack==msa2Peer || !selectedPacks || (selectedPacks&(1u<<pack))) return limit;
        if(!b.labModel() && b.unit==base.unit && b.acStore==base.acStore &&
           station<base.stationCount() && b.stationUnit(station)==base.stationUnit(station) &&
           b.stationPack(station)==pack && base.stationPack(station)==pack)
            return std::min(b.stationPacks(station),base.stationPacks(station));
        return 0;
    }
    int kitOption(int unit) const
    {
        for(int i=libraryOnly() && !homeSelected?1:0;i<count;++i)
            if(!powerIndex[i] && options[i]==unit) return i;
        return -1;
    }
    static constexpr int maxOptions=deviceCount+labModelCount+mapSeries::models+1;
    int count=0, options[maxOptions]{}, powerIndex[maxOptions]{};
    double edges[31]{};
    int periods=1,stride=1;
    bool valid(int col) const { return col>=0 && col<3 && count>0; }
    bool validStation(int col,int station) const
    {
        return valid(col) && station>=0 && station<3 && station<setup(col).stationCount();
    }
    static bool equivalent(const Trial& a,const Trial& b)
    {
        // Changes are made only through the selectors above. The choice
        // identifies the wiring, which a capacity or inverter ID alone cannot.
        if(a.choice!=b.choice || a.mode!=b.mode || a.aging!=b.aging || a.system.unit!=b.system.unit || a.system.map0KW()!=b.system.map0KW() || a.system.labModel()!=b.system.labModel() ||
           a.system.acStore!=b.system.acStore || a.system.acStoreOffset!=b.system.acStoreOffset ||
           a.system.acLimitW()!=b.system.acLimitW() ||
           a.home.batteryLeg!=b.home.batteryLeg) return false;
        for(int i=0;i<a.system.stationCount();++i)
            if(a.system.stationPack(i)!=b.system.stationPack(i) ||
               a.system.stationPacks(i)!=b.system.stationPacks(i)) return false;
        return true;
    }
    static int calendarDays(const Life& start,int months)
    {
        // Compute the destination directly so a short month along the
        // way cannot change a 31st or a leap-day anniversary.
        int y=start.year,m=start.month,offset=0;
        for(int i=0;i<months;++i)
        {
            offset+=Life::monthLength(y,m);
            if(++m>12) { ++y; m=1; }
        }
        return offset+std::min(start.day,Life::monthLength(y,m))-start.day;
    }
    int units() const { return days==365?12:days==1?24:days; }
    double boundary(int unit) const
    {
        return days==1?double(unit):24.*(days==365?calendarDays(baseline,unit):unit);
    }
    void updateEdges()
    {
        for(int i=1;i<=slices();++i) edges[i]=boundary(std::min(i*stride,periods*units()));
    }
    void extendThrough(double target)
    {
        if(target<horizon()-1.e-8) return;
        const int oldCount=slices(),oldStride=stride;
        do { ++periods; } while(boundary(periods*units())<=target+1.e-8);
        // Only combine adjacent bars. This preserves totals and avoids
        // replaying months of already simulated history on every jump.
        if(days==1 && periods>1 && stride==1) stride=24;
        while(slices()>30) stride*=2;
        if(stride!=oldStride) for(auto& row:columns)
        {
            for(int i=1;i<oldCount;++i)
            {
                const int to=i/(stride/oldStride);
                row.local[to]+=row.local[i];
                row.grid[to]+=row.grid[i];
                row.local[i]=row.grid[i]=0.;
            }
        }
        updateEdges();
    }
    void rewind(int only=-1)
    {
        if(only<0) elapsed=0.;
        for(int i=0;i<3;++i)
        {
            if(only>=0 && i!=only) continue;
            auto& t=trials[i];
            t.home=baseline;
            applyLoads(t.home);
            auto& out=columns[i];
            out={};
            out.unit=t.system.unit;
            out.stations=t.system.stationCount();
            for(int s=0;s<out.stations;++s) out.extraPacks+=batteryPacks(i,s);
            out.wh=int(t.system.totalStorage());
            out.ac=int(t.system.householdLimitW());
            out.policy=t.mode;
            out.aging=t.aging;
            t.home.capacityShare=t.home.moduleShare=1.;
            if((practiceMode || t.system.hasACStore() || storagecycle::forBuild(t.system).count) && out.wh) out.cycle=measuredCycle(t.system);
            // Do not fill an added battery or keep more than would fit.
            t.home.stored=std::clamp(t.home.stored,0.,double(out.wh));
            if(t.system.acCoupledTrial() && base.sharedStore>=0 && base.balconyUnit<0)
            {
                // Leaving the separate AC branch for the one-rack trial.
                // changeArray reads bank 0 on this transition. Transfer
                // only the trial copy's clamped balance, never refill it.
                t.home.joint.bank[0].stored=t.home.stored;
                t.home.joint.bank[2].stored=0.;
            }
            t.home.advance(t.system,t.mode,0.);
            out.startWh=t.home.stored;
            t.home.batteryLeg=out.cycle.oneWay();
        }
    }
    void replayColumn(int col)
    {
        rewind(col);
        if(elapsed>0.) advanceColumns(0.,elapsed,col);
    }
    void replay()
    {
        const double target=elapsed;
        rewind();
        advance(target);
    }
};
}
