#pragma once

#include "SolarLayout.h"
#include "SolarAuxiliaryEnergy.h"
#include "SolarEV.h"
#include "SolarDailyFunds.h"
#include "SolarLoadSeconds.h"
#include <chrono>
#include <memory>
#include <string_view>
#include <vector>

namespace solar
{
// A stalled render frame must not queue unbounded work on the game thread.
// Each completed interval goes through the normal household integrator.
// The measured rate includes any simulated time lost to the frame budget.
struct PlaybackBudget
{
    static constexpr double maxFrameHours=300.;
    double measured=0., target=0., activeSeconds=0., simulatedHours=0.;
    template<class Step>
    void play(double dt,double speed,Step step)
    {
        if(!std::isfinite(dt) || dt<=0. || speed<=0.) return;
        if(speed!=target) { *this={}; target=speed; }
        using Clock=std::chrono::steady_clock;
        const auto start=Clock::now();
        const double budget=std::clamp(.24*dt,.002,.006);
        const double hours=std::min(maxFrameHours,dt*speed/3600.);
        double done=0.;
        while(done<hours)
        {
            const double n=std::min(48.,hours-done);
            const double advanced=step(n);
            if(!(advanced>0.)) break;
            done+=advanced;
            if(advanced+1.e-9<n || done+1.e-9>=hours ||
               std::chrono::duration<double>(Clock::now()-start).count()>=budget) break;
        }
        activeSeconds+=dt;
        simulatedHours+=done;
        measured=std::min(speed,simulatedHours*3600./activeSeconds);
        if(activeSeconds>=.5)
        {
            activeSeconds*=.25;
            simulatedHours*=.25;
        }
    }
};
// Forward-only household simulation. The calendar uses civil months 1..12.
// Present flows are W, the battery is Wh and the two energy ledgers are kWh.
struct Life
{
    static constexpr int applianceCount=roomDefaults;
    // Archive versions store the array index. Only append new rates.
    static constexpr double speeds[]={1.,60.,600.,3600.,10800.,36000.,108000.,360000.,10800000.};
    static constexpr int speedCount=int(sizeof(speeds)/sizeof(speeds[0]));
    static constexpr double tariff=.3797, carbon=.344, efficiency=.95;
    struct Totals
    {
        double pv=0., load=0., used=0., gridIn=0., gridOut=0., charge=0., discharge=0., unmet=0.;
        double module[energy::maxPanels]{}, app[roomCapacity]{};
        double evRateCorrection=0., evGridCorrection=0.;
        double euro() const { return used*tariff+evRateCorrection; }
        double gridCost() const { return gridIn*tariff+evGridCorrection; }
        double co2() const { return used*carbon; }
    };
    // A compact snapshot at each calendar rollover, without per-slot arrays.
    // Day zero may be partial. Older saved games simply lack earlier readings.
    struct Reading
    {
        double pv=0., load=0., used=0., gridIn=0., gridOut=0.;
        double charge=0., discharge=0., unmet=0., savings=0.;
        static Reading from(const Totals& t)
        {
            return {t.pv,t.load,t.used,t.gridIn,t.gridOut,t.charge,t.discharge,t.unmet,t.euro()};
        }
    };
    struct RecentDays
    {
        static constexpr int capacity=29;
        Reading closed[capacity]{};
        int count=0, next=0;
        // Keep the 29 on-disk slots unchanged. Before a slot is reused,
        // retain its row in chronological order outside the fixed ring.
        std::vector<Reading> earlier;
        int size() const { return count+int(earlier.size()); }
        // The archive stores newest first, independent of the write cursor.
        const Reading& ago(int i) const { return closed[(next+capacity-i)%capacity]; }
        Reading& ago(int i) { return closed[(next+capacity-i)%capacity]; }
        void closeDay(const Totals& t)
        {
            if(count==capacity) earlier.push_back(closed[next]);
            closed[next]=Reading::from(t);
            next=(next+1)%capacity;
            if(count<capacity) ++count;
        }
    } recent;
    Reading reading(int i) const
    {
        if(i==0) return Reading::from(today);
        if(i<0 || i>recent.size()) return {};
        return i<=recent.count?recent.ago(i):recent.earlier[recent.size()-i];
    }
    using Appliance=RoomDevice;
    Appliance apps[roomObjects]={{0},{1},{2},{3},{4},{5}};
    // Electrical slots stay contiguous for the meter, schedule and hotkeys.
    // Free-standing furniture follows them and has a separate capacity.
    int installed=applianceCount, furnishings=0;
    int items() const { return installed+furnishings; }
    bool canAdd(bool furniture) const { return furniture?furnishings<furnitureCapacity:installed<roomCapacity; }
    bool layoutDirty=false;
    // The preview never changes a live device or its draw before placement.
    struct Interior
    {
        int selected=0, page=0, slot=-1, group=0, draftWatts=0;
        int furniturePage=0;
        bool browsing=false, furnitureTab=false, zoom=false, editWatts=false, replaceWatts=false;
        Appliance preview{};
        float pointerX=-1.f,pointerY=-1.f;
        bool placing() const { return slot>=0; }
        void close() { slot=-1; browsing=zoom=editWatts=false; }
    } room;
    bool active=false, running=true;
    int year=2026, month=1, day=1, days=0, rate=1;
    double hour=0.;
    double pv=0., load=0., gridIn=0., gridOut=0., charge=0., discharge=0., stored=0., unmet=0.;
    double module[energy::maxPanels]{};
    Totals today{}, total{};
    // Keep metered use after a room slot is freed. The household totals
    // already contain these kWh, so this is a breakdown, never another load.
    int removedCount[roomKinds]{};
    double removedKWh[roomKinds]{},removedTodayKWh[roomKinds]{};
    bool historyComplete=false;
    int startMinute=-1, paybackDay=-1, paybackMinute=-1, paybackInvestmentCents=0;
    void setInvestment(int initialCents,int upgradesCents)
    {
        // Same net expenditure and rounding as economics::Cache::report.
        // Rebuild this threshold from the actual invoices when loading.
        invested=initialCents*.01+upgradesCents*.01;
        investedCents=initialCents+upgradesCents;
    }
    ElectricVehicle ev{};
    bool isolated=false; // open PV and storage circuits during an upgrade
    // The live household's reserve target. An outage still uses the separate
    // backup circuit down to its own reserve or technical floor.
    int reservePercent=80;
    bool faulted=false, called=false, backup=false, snow=false, hail=false;
    enum class Connection { Wifi, App, Api };
    bool autoEvents=false, diagnosed=false;
    Connection connection=Connection::Wifi;
    Fault fault=Fault::Offline;
    // This game event is a light dusting, not a model of heavy snow.
    static constexpr double thinSnowLoss=.15;
    double snowWh=0.;
    int lastSnowDay=-1, lastHailDay=-1;
    int affected=0, repaired=0, incidents=0;
    double repairMinutes=0., meltHours=0., hailMinutes=0.;

    static int monthLength(int y,int m)
    {
        const bool leap=y%4==0 && (y%100!=0 || y%400==0);
        return weather::days[m-1]+int(m==2 && leap);
    }
    static int minuteOfDay(double h)
    {
        // Integer minutes expressed as fractional hours can land just below
        // their exact boundary. Do not show 12:16 for a 12:17 start.
        return std::clamp(int(h*60.+1.e-7),0,1439);
    }
    static bool validStart(int y,int m,int d,double h)
    {
        return y>=1 && y<=9998 && m>=1 && m<=12 && d>=1 && d<=monthLength(y,m) && h>=0. && h<24.;
    }
    energy::Sun sun() const { return energy::Sky(spec.city,month-1,trialSky==energy::Irradiance::Typical?day:0,spec.localWeather).at(hour); }
    // Reuse the commissioned geometry for every row of the live module list.
    double coveredBySun(int i,energy::Sun light) const { return spec.shadows.beamCover(i,light); }
    // Annual demand left after carving out the original six schedules. Use
    // this as the baseline when exporting a live household for evaluation.
    double backgroundKWh() const { return energy::annualDemandKWh*baseShare; }
    // A standard year of the residential schedules. The vehicle has its own
    // trip model, which replaces an ordinary wallbox schedule when enabled.
    double scheduledKWh(Face level=Face::Auto) const
    {
        double result=level==Face::Auto?backgroundKWh():0.;
        for(int i=0;i<installed;++i)
            if((level==Face::Auto || apps[i].floor==level) && !(ev.cfg.enabled && wallbox(i)))
                result+=dailyWh(apps[i])*.365;
        if(level==Face::Auto)
            for(const auto& a:trialLoads) result+=dailyWh(a)*.365;
        return result;
    }
    static bool sameLoad(const Appliance& a,const Appliance& b)
    {
        return a.kind==b.kind && a.watts==b.watts && a.mode==b.mode &&
               a.start==b.start && a.startMinute==b.startMinute &&
               a.end==b.end && a.endMinute==b.endMinute;
    }
    // Build stores its editable equipment in a vector. Its allocation and
    // length do not change when an appliance's schedule is edited in place.
    static bool samePlanLoads(const Build& a,const Build& b)
    {
        const auto& x=a.design;
        const auto& y=b.design;
        if(!x.custom || !y.custom) return x.custom==y.custom;
        if(x.installed!=y.installed || x.installed<roomDefaults || x.installed>roomCapacity ||
           x.installed>int(x.apps.size()) || y.installed>int(y.apps.size())) return false;
        for(int i=0;i<x.installed;++i) if(!sameLoad(x.apps[i],y.apps[i])) return false;
        return true;
    }
    bool matchesPlanLoads(const Build& b) const
    {
        const auto& d=b.design;
        if(!d.custom && installed!=roomDefaults) return false;
        if(d.custom && (d.installed!=installed || d.installed>int(d.apps.size()))) return false;
        for(int i=0;i<installed;++i)
            if(!sameLoad(apps[i],d.custom?d.apps[i]:Appliance(i))) return false;
        return true;
    }
    bool wallbox(int i) const
    {
        return i>=0 && i<installed && std::string_view(roomIds[apps[i].kind])=="wallbox";
    }
    bool on(int i) const
    {
        return i>=0 && i<installed && !(ev.cfg.enabled && wallbox(i)) && apps[i].on(hour);
    }
    bool setEV(const EVConfig& next)
    {
        if(!active || !ev.configure(next)) return false;
        sample();
        return true;
    }
    bool powered(int i) const { return active && on(i) && unmet<=1.e-7; }
    bool setWatts(int i,int watts)
    {
        if(i<0 || i>=installed || watts<1 || watts>maxDeviceWatts) return false;
        apps[i].watts=watts;
        if(active) sample();
        return true;
    }
    void setMode(int i,int mode)
    {
        if(i<0 || i>=installed) return;
        apps[i].mode=std::clamp(mode,-1,1);
        if(active) sample();
    }
    void cycle(int i)
    {
        if(i<0 || i>=installed) return;
        const int mode=apps[i].mode;
        setMode(i,mode==1?-1:mode+1);
    }
    void shiftMinutes(int i,bool first,int minutes)
    {
        if(i<0 || i>=installed) return;
        apps[i].adjust(first,minutes);
        if(active) sample();
    }
    void shift(int i,bool first,int delta) { shiftMinutes(i,first,(delta%24)*60); }

    bool fits(const Build& b) const { return roomFits(b,apps,items(),room.slot,room.preview); }
    bool previewDevice(const Build& b,int slot,int kind,Face floor)
    {
        if(!active || !roomAvailable(b,floor) || slot<0 || slot>items() || slot>=roomObjects ||
           kind<0 || kind>=roomKinds || (slot==items() && !canAdd(catalogue[kind].watts==0))) return false;
        room.close();
        room.slot=slot;
        auto& next=room.preview;
        next=slot<items()?apps[slot]:Appliance(kind,floor);
        next.floor=floor;
        if(slot==items() || !fits(b))
        {
            // Search once on selection. A free spot is optional, because the
            // player can still turn an appliance or switch to another floor.
            double nearest=1.e9;
            auto best=next;
            // Search the full cutaway. Try the other footprint only if the
            // current one cannot fit, keeping intentional rotations intact.
            for(int pass=0;pass<2 && nearest==1.e9;++pass)
            {
                if(pass) next.turn=(next.turn+1)%4;
                for(int x=50;x<b.design.rear();x+=10) for(int y=10-int(b.design.half());y<b.design.half();y+=10)
                {
                    const double targetX=b.design.custom && (b.design.roomDepth!=1040 || b.design.roomWidth!=1140)?
                        b.design.centre():445.;
                    const double distance=(x-targetX)*(x-targetX)+y*y;
                    if(distance>=nearest) continue;
                    next.x=x;
                    next.y=y;
                    if(fits(b)) { best=next; nearest=distance; }
                }
            }
            next=best;
            if(nearest==1.e9) { next.x=445.; next.y=0.; }
        }
        return true;
    }
    // A quarter turn near a wall can need a few centimetres of clearance.
    // Slide only the uncommitted preview, and never search across the room.
    bool rotatePreview(const Build& b)
    {
        if(!active || !room.placing()) return false;
        const bool valid=fits(b);
        auto& next=room.preview;
        next.turn=(next.turn+1)%4;
        if(!valid || fits(b)) return false;
        const auto pivot=next;
        auto best=pivot;
        int distance=901;
        for(int dx=-30;dx<=30;dx+=5) for(int dy=-30;dy<=30;dy+=5)
        {
            const int d=dx*dx+dy*dy;
            if(d>=distance) continue;
            next.x=pivot.x+dx;
            next.y=pivot.y+dy;
            if(fits(b)){best=next;distance=d;}
        }
        next=best;
        return distance<=900;
    }
    bool placeDevice(const Build& b)
    {
        if(!active || !fits(b)) return false;
        int slot=room.slot;
        if(slot==items())
        {
            if(!canAdd(room.preview.furniture())) return false;
            if(room.preview.furniture()) ++furnishings;
            else
            {
                for(int i=items();i>installed;--i) apps[i]=apps[i-1];
                slot=installed++;
            }
        }
        else if(apps[slot].kind!=room.preview.kind) return false;
        apps[slot]=room.preview;
        room.selected=slot;
        room.page=slot<installed?slot/applianceCount:0;
        room.close();
        layoutDirty=true;
        sample();
        return true;
    }
    bool removeDevice(int slot)
    {
        if(!active || slot<applianceCount || slot>=items()) return false;
        if(slot<installed && total.app[slot]>0.)
        {
            const int kind=apps[slot].kind;
            ++removedCount[kind];
            removedKWh[kind]+=total.app[slot];
            removedTodayKWh[kind]+=today.app[slot];
        }
        for(int i=slot;i+1<items();++i) apps[i]=apps[i+1];
        if(slot>=installed) --furnishings;
        else
        {
            for(int i=slot;i+1<installed;++i)
            {
                today.app[i]=today.app[i+1];
                total.app[i]=total.app[i+1];
            }
            // Past demand remains in the household ledger. A replacement
            // starts at zero kWh even if it reuses a previous display number.
            --installed;
            today.app[installed]=total.app[installed]=0.;
        }
        apps[items()]=Appliance{};
        room.selected=std::min(slot,items()-1);
        room.page=room.selected<installed?room.selected/applianceCount:0;
        room.close();
        layoutDirty=true;
        sample();
        return true;
    }

    bool outage() const { return faulted && fault==Fault::Trip; }
    bool currentBuild(const Build& b) const { return active && spec==b.spec(); }
    double balconyW() const { return balconyPV; }
    double auxStored(int i) const
    {
        return spec.auxiliary() && i>=0 && i<3?joint.bank[i].stored:i==0?stored:0.;
    }
    double backupStored() const { return auxStored(spec.acBranch.existing?2:0); }
    bool canCaptureDC() const
    {
        if(policy==Policy::Direct || isolated || outage()) return false;
        return (spec.dcChargeW>0. && auxStored(0)<spec.storageWh-epsilon) ||
               (spec.balcony && spec.balcony->dcChargeW>0. && auxStored(1)<spec.balcony->storageWh-epsilon);
    }
    void applyEnvironment(const Build& b)
    {
        if(!active) return;
        const auto next=aged(b.spec());
        if(!(spec==next) || profileMonth!=month)
        {
            if(next.batteryLeg!=efficiency || spec.batteryLeg!=efficiency) batteryLeg=next.batteryLeg;
            changeArray(next);
            prepare();
            std::fill(module+spec.count,module+energy::maxPanels,0.);
        }
        else if(profileDay!=day) prepareDay();
        sample();
    }
    double previewEnvironment(const Build& b) const
    {
        auto copy=*this;
        copy.applyEnvironment(b);
        return copy.pv;
    }
    void isolateUpgrade()
    {
        isolated=true;
        sample();
    }
    void commissionUpgrade(const Build& b)
    {
        // Change only the physical ceiling. No energy comes in with an
        // extension, and the calendar, household, car and ledgers persist.
        isolated=false;
        advance(b,policy,0.);
    }
    bool incident() const { return faulted || snow || hail; }
    bool communication() const { return faulted && fault==Fault::Offline; }
    bool pendingConnection() const { return communication() || heldConnection; }
    bool needsService() const { return faulted && !called && !communication(); }
    void toggleEvents()
    {
        autoEvents=!autoEvents;
        // Start a new window on opt-in, without replaying missed events.
        // An open case (including an offline gateway) stays intact.
        if(autoEvents && calendarFree()) book(2,true);
    }
    double snowCover() const
    {
        if(!snow) return 0.;
        // Accumulate overnight and shed the snow in hourly stages after 08:00.
        const double left=std::ceil(meltHours-1.e-7);
        return left>15.?(18.-left)/3.:std::clamp(left/7.,0.,1.);
    }
    // A snow trial models a single thin full layer. An overlapping scheduled
    // snowfall cannot cover the glass twice.
    double snowLoss() const { return thinSnowLoss*(trialSky==energy::Irradiance::Snow?1.:snowCover()); }
    // A one-day experiment is local to this session. Its metered energy is
    // ordinary history; loading or restarting returns to daily weather.
    energy::Irradiance weatherTest() const { return trialSky; }
    double weatherHours() const { return trialHours; }
    bool setWeatherTest(energy::Irradiance next)
    {
        if(!active || !spec.count || isolated ||
           next<energy::Irradiance::Typical || next>energy::Irradiance::Snow) return false;
        if(next==trialSky) return true;
        trialSky=next;
        trialHours=next==energy::Irradiance::Typical?0.:24.;
        prepare();
        sample();
        return true;
    }
    // A separate, optional emergency circuit in the game. No PV, battery
    // charging or utility exchange while the grid is down. It trips as a
    // whole under overload, and can restart once demand is reduced.
    double gridBatteryW() const { return isolated?0.:std::min(spec.busLimitW(),spec.batteryLimitW>0.?spec.batteryLimitW:spec.storageWh*.5); }
    bool dedicatedBackup() const { return spec.storageWh>0. && spec.backupLimitW>0.; }
    // Mid-hour samples of outdoor air, interpolated for visual transitions.
    int climateCity() const { return spec.city; }
    double airTemperature() const
    {
        const double t=std::clamp(hour-.5,0.,23.);
        const int i=int(t);
        return std::lerp(profile.celsius[i],profile.celsius[std::min(i+1,23)],t-i);
    }
    double batteryCelsius() const { return profile.celsius[std::clamp(int(hour),0,23)]; }
    double ratedBackupW() const { return !isolated && dedicatedBackup()?spec.backupLimitW:gridBatteryW(); }
    double backupW() const
    {
        const double limit=ratedBackupW();
        return storagecycle::dispatch(spec.storage,batteryCelsius(),batteryLeg,0.,limit,0.,limit).dischargeW;
    }
    // Effective one-way factors for this instant, including any heater load.
    // Transient cell-side diagnostics, excluded from persistent ledgers.
    double acceptedWh=0.,withdrawnWh=0.;
    // Own draw of the storage in steps without a flow, since begin(). Not saved.
    double ownDrawWh=0.;
    double chargeEfficiency() const { return batteryPoint.inLeg; }
    double dischargeEfficiency() const { return batteryPoint.outLeg; }
    // The MAX simulation places the active home loads on the backup
    // socket. EV charging stops on a cut, so exclude it from the preview.
    double backupLoad() const { return dedicatedBackup() && !outage()?std::max(0.,load-ev.watts):load; }
    bool overloaded() const { return backupW()>0. && backupLoad()>backupW(); }
    double minutesLeft() const
    {
        const double demand=backupLoad();
        if(demand<=0. || overloaded() || backupW()<=0.) return 0.;
        const auto backupCycle=storagecycle::dispatch(spec.storage,batteryCelsius(),batteryLeg,0.,ratedBackupW(),0.,demand);
        return std::max(0.,backupStored()-std::max(spec.storage.reserveShare,backupCycle.floor)*spec.storageWh)*backupCycle.outLeg*60./demand;
    }
    bool trigger(Fault issue, Connection link=Connection::Wifi)
    {
        if(!active || (incident() && !(issue==Fault::Trip && communication()))) return false;
        if(communication()) holdConnection();
        else
        {
            connection=issue==Fault::Offline?link:Connection::Wifi;
            diagnosed=false;
        }
        fault=issue;
        faulted=true;
        ++incidents;
        affected=spec.count>0?repaired%spec.count:0;
        if(communication()) schedule();
        sample();
        return true;
    }
    bool callRepair()
    {
        if(!outage() || called) return false;
        called=true;
        repairMinutes=repairMinutes>0.?std::min(repairMinutes,90.):90.;
        return true;
    }
    bool repair(Fault choice)
    {
        if(!faulted || fault!=choice) return false;
        if(outage()) return callRepair();
        resolve();
        sample();
        return true;
    }
    // A control change resamples only the current flow. It cannot rewind
    // ledgers, fill the battery, complete an incident or advance the clock.
    bool dispatchMode(Policy mode,int reserve)
    {
        if(!active || isolated || pendingConnection() || outage() || spec.totalWh()<=0. ||
           mode<Policy::Self || mode>Policy::Direct || reserve<10 || reserve>90) return false;
        reservePercent=reserve;
        policy=mode;
        sample();
        return true;
    }
    bool toggleBackup()
    {
        if(!active || isolated || !outage() || spec.storageWh<=0.) return false;
        backup=!backup;
        sample();
        return true;
    }

    // Use a separate Life for the cutaway. No PV curves, simulated time or
    // meter readings are needed to preview the furnished house.
    bool previewHouse(const Build& b,double h=12.)
    {
        *this=Life{};
        active=true;
        running=false;
        hour=h>=0. && h<24.?h:12.;
        const bool ok=initialHouse(b);
        gridIn=load=homeLoad();
        return ok;
    }
    void begin(const Build& b,Policy mode,int y,int m,int d,double h)
    {
        *this=Life{};
        active=true;
        year=std::max(1,y);
        month=std::clamp(m,1,12);
        day=std::clamp(d,1,monthLength(year,month));
        hour=h>=0. && h<24.?h:0.;
        startMinute=minuteOfDay(hour);
        historyComplete=true;
        book(2,true);
        initialHouse(b);
        advance(b,mode,0.);
    }
    // Time resets and alternative systems retain the live household, even
    // after additions, moves or deletions that differ from the start plan.
    void copyHousehold(const Life& source)
    {
        installed=source.installed;
        furnishings=source.furnishings;
        std::copy_n(source.apps,source.items(),apps);
        baseShare=source.baseShare;
        layoutDirty=true;
    }
    // Reset only the elapsed simulation. The Game owns the commissioned
    // installation, purchases, surroundings and career, independently of Life.
    bool restart(const Build& b,Policy mode,int y,int m,int d,double h)
    {
        if(!active || isolated || !validStart(y,m,d,h)) return false;
        Life fresh;
        fresh.begin(b,mode,y,m,d,h);
        fresh.copyHousehold(*this);
        fresh.backup=backup;
        fresh.reservePercent=reservePercent;
        fresh.autoEvents=autoEvents;
        fresh.invested=invested;
        fresh.investedCents=investedCents;
        fresh.rate=rate;
        fresh.running=running;
        if(!fresh.ev.configure(ev.cfg)) return false;
        fresh.sample();
        *this=std::move(fresh);
        return true;
    }
    void tick(const Build& b,Policy mode,double dt,daily::Account account={})
    {
        rate=std::clamp(rate,0,speedCount-1);
        if(!running || !(dt>0.) || !std::isfinite(dt) || speeds[rate]<360000.)
        {
            playback={};
            advance(b,mode,running && std::isfinite(dt)?dt*speeds[rate]/3600.:0.,account);
            return;
        }
        if(!active) return;
        playback.play(dt,speeds[rate],[&](double hours)
        {
            if(!running) return 0.;
            const double before=clock();
            run(b,mode,hours,false,true,account);
            return running?hours:clock()-before;
        });
    }
    double effectiveSpeed() const
    {
        if(!running || !active) return 0.;
        const double selected=speeds[std::clamp(rate,0,speedCount-1)];
        return playback.target==selected?playback.measured:selected;
    }
    void skipDay(const Build& b,Policy mode,daily::Account account={}) { advance(b,mode,24.,account); }
    bool skipMonth(const Build& b,Policy mode,daily::Account account={})
    {
        const int nextLength=monthLength(year+int(month==12),month%12+1);
        // Simulate each day up to the matching calendar date, clamped to
        // the next month's last day. A pending incident can still stop the jump.
        return skipPeriod(b,mode,monthLength(year,month)-day+std::min(day,nextLength),account);
    }
    bool skipPeriod(const Build& b,Policy mode,int n,daily::Account account={})
    {
        if(!active || n<=0) return false;
        if(needsService()) return true;
        const int before=incidents;
        run(b,mode,n*24.,true,false,account);
        return incidents!=before;
    }
    void advance(const Build& b,Policy mode,double hours,daily::Account account={})
    {
        run(b,mode,hours,false,false,account);
    }

private:
    friend struct ArchiveAccess;
    friend struct TestBench;
    // Unplaced comparison loads have no physical room slot or archive ID.
    // Keep them out of the installation and its fixed-size appliance meters.
    std::vector<Appliance> trialLoads;
    // Backward-compatible fallback for uncalibrated comparison models.
    double batteryLeg=efficiency;
    // Ageing of a comparison column over several years: remaining share of
    // the storage capacity and of the module power. Never saved; both stay
    // at one in the installed system, which leaves its spec bit-identical.
    double capacityShare=1.,moduleShare=1.;
    energy::ArraySpec aged(energy::ArraySpec s) const
    {
        if(capacityShare!=1.) s.storageWh*=capacityShare;
        if(moduleShare!=1.) s.conversion*=moduleShare;
        if(capacityShare!=1.) s.acBranch.wh*=capacityShare;
        if(s.balcony && (capacityShare!=1. || moduleShare!=1.))
            s.balcony=std::make_shared<const energy::ArraySpec>(aged(*s.balcony));
        return s;
    }
    storagecycle::Point batteryPoint{0.,0.,efficiency,efficiency,0.};
    // What the storage takes for itself in a step without a flow, W. Not saved.
    double ownDrawW=0.;
    static double dailyWh(const Appliance& a)
    {
        if(a.mode<0) return 0.;
        const double hours=a.until()-a.from();
        return a.watts*(a.mode>0?24.:hours>0.?hours:hours+24.);
    }
    bool initialHouse(const Build& b)
    {
        // Deduct only the original six catalogue schedules. Additional
        // devices and custom wattages must change the total household load.
        double defaults=0.;
        for(int i=0;i<roomDefaults;++i)
        {
            apps[i].floor=livingFloor(b);
            defaults+=dailyWh(apps[i]);
        }
        baseShare=std::clamp(1.-defaults*365./(energy::annualDemandKWh*1000.),0.,1.);
        const auto& d=b.design;
        if(!d.custom) return true;
        if(!d.valid(b)) return false;
        installed=d.installed;
        furnishings=int(d.apps.size())-installed;
        std::copy(d.apps.begin(),d.apps.end(),apps);
        layoutDirty=true;
        return true;
    }
    double homeLoad() const
    {
        double power=baseShare*energy::homeW(int(hour));
        for(int i=0;i<installed;++i) if(on(i)) power+=apps[i].watts;
        for(const auto& a:trialLoads) if(a.on(hour)) power+=a.watts;
        return power;
    }
public:
    // The same running entries as homeLoad(), each with its two power levels.
    static constexpr int loadPartLimit=3+roomCapacity+64;
    int loadParts(loadseconds::Part* out) const
    {
        const double dayW=baseShare*energy::annualDemandKWh*1000./8760.;
        int n=loadseconds::base(baseShare*energy::homeW(int(hour)),dayW,out);
        for(int i=0;i<installed;++i)
            if(on(i)) out[n++]=loadseconds::part(roomIds[apps[i].kind],apps[i].watts,i);
        int extra=installed;
        for(const auto& a:trialLoads)
        {
            if(a.on(hour) && n<loadPartLimit) out[n++]=loadseconds::part(roomIds[a.kind],a.watts,extra);
            ++extra;
        }
        return n;
    }
    // Household W in this very second. The curve depends on the equipment and
    // the calendar alone, so a loaded game shows the same seconds again.
    double secondLoad() const
    {
        loadseconds::Part parts[loadPartLimit];
        const int n=loadParts(parts);
        const long long second=(long long)days*86400+(long long)(hour*3600.);
        return loadseconds::at(parts,n,loadseconds::mix(std::uint64_t(spec.city)+1,std::uint64_t(installed)),second);
    }
    // Power levels of the current load state and how often each occurs.
    const loadseconds::Spread& spread()
    {
        const auto mode=loadseconds::meter();
        std::uint64_t key=loadseconds::mix(std::uint64_t(int(hour))+1,std::uint64_t(mode)+7);
        key=loadseconds::mix(key,std::uint64_t(baseShare*1.e9));
        for(int i=0;i<installed;++i)
            if(on(i)) key=loadseconds::mix(key,(std::uint64_t(i)<<40)^(std::uint64_t(apps[i].kind)<<24)^std::uint64_t(apps[i].watts));
        int extra=installed;
        for(const auto& a:trialLoads)
        {
            if(a.on(hour)) key=loadseconds::mix(key,(std::uint64_t(extra)<<40)^(std::uint64_t(a.kind)<<24)^std::uint64_t(a.watts));
            ++extra;
        }
        if(!key) key=1;
        if(!spreads) spreads=std::make_shared<loadseconds::Cache>();
        else if(spreads.use_count()>1) spreads=std::make_shared<loadseconds::Cache>(*spreads);
        if(auto* hit=spreads->find(key)) return *hit;
        loadseconds::Part parts[loadPartLimit];
        const int n=loadParts(parts);
        auto& s=spreads->store(key);
        for(int i=0;i<n;++i) s.add(parts[i],mode);
        return s;
    }
    // What the meter reads right now. `windowS` is the span of game seconds
    // one reading covers: a second at walking pace, more when time runs fast.
    // Within the span the household stands on its real power levels, so a
    // kettle shows as a purchase while the modules still deliver. A span
    // beyond momentLimitS returns the means of the step, with the purchase
    // and the delivery that happen side by side within it.
    struct Moment { double pv=0.,load=0.,gridIn=0.,gridOut=0.,charge=0.,discharge=0.; };
    enum class FlowReason { Normal, Isolated, Car, Phases, Peaks, Direct, Charging, Reserve, Standby, Solar, Limit };
    struct FlowNotice { FlowReason why=FlowReason::Normal; double percent=0.,acW=0.; };
    // Explain the displayed sample. Price-based storage charging belongs to
    // a separate tariff replay, never to the live household.
    FlowNotice explain(const Moment& m) const
    {
        constexpr double visible=.05;
        if(outage()) return {};
        if(isolated) return {FlowReason::Isolated};
        const bool importing=m.gridIn>visible;
        if(importing && ev.gridW>visible) return {FlowReason::Car};
        if(importing && m.gridOut>visible)
            return {loadseconds::meter()==loadseconds::Meter::PerPhase?FlowReason::Phases:FlowReason::Peaks};
        const bool multi=spec.auxiliary();
        double wh=spec.storageWh,limit=reserveWh();
        bool available=stored>limit+epsilon;
        if(multi)
        {
            available=false;
            wh=limit=0.;
            for(const auto& b:joint.bank) if(b.wh>0.)
            {
                wh+=b.wh;
                limit+=b.reserve;
                available|=b.stored>b.reserve+energy::SharedMeter::tolerance;
            }
        }
        if(wh<=0.) return {};
        if(policy==Policy::Direct) return {FlowReason::Direct};
        if(importing && m.charge>visible && m.pv>=m.load-visible)
            return {FlowReason::Charging,0.,std::max(0.,m.pv-m.charge+m.discharge)};
        if(m.discharge<=visible && m.charge<=visible)
        {
            if(importing && !available && m.load-ownDrawW>m.pv+visible)
                return {FlowReason::Reserve,100.*limit/wh};
            if(importing && ownDrawW>visible && m.gridIn<=ownDrawW+visible) return {FlowReason::Standby};
            if(!importing && m.pv>visible && m.pv>=m.load-visible) return {FlowReason::Solar};
        }
        if(importing && !multi && ((spec.busLimitW()>0. && m.pv-m.charge+m.discharge>=spec.busLimitW()-visible) ||
            (m.discharge>visible && m.discharge>=gridBatteryW()-visible))) return {FlowReason::Limit};
        return {};
    }
    static constexpr double momentLimitS=120.;
    Moment moment(double windowS) const
    {
        Moment m{pv,load,gridIn,gridOut,charge,discharge};
        if(!levelled || outage()) return m;
        if(!(windowS<=momentLimitS) || loadseconds::meter()!=loadseconds::Meter::Balanced)
        {
            m.gridIn+=burst;
            m.gridOut+=burst;
            return m;
        }
        loadseconds::Part parts[loadPartLimit];
        const int n=loadParts(parts);
        const std::uint64_t seed=loadseconds::mix(std::uint64_t(spec.city)+1,std::uint64_t(installed));
        const long long span=std::max(1LL,(long long)windowS);
        const long long now=(long long)days*86400+(long long)(hour*3600.);
        // Readings change at the edges of the span, like a display that
        // refreshes at a fixed pace.
        const long long from=now-now%span;
        const int shots=int(std::min<long long>(span,24));
        const double outLimit=gridBatteryW(), bus=spec.busLimitW(), celsius=batteryCelsius();
        m=Moment{};
        for(int k=0;k<shots;++k)
        {
            const double w=loadseconds::at(parts,n,seed,from+span*k/shots);
            double c=0.,d=0.,t=0.;
            if(spec.auxiliary())
            {
                const auto flow=joint.at(w);
                for(int i=0;i<3;++i)
                {
                    c+=flow.charge[i];
                    d+=flow.discharge[i];
                    t+=flow.capture[i];
                }
            }
            else if(levelCharge || levelDischarge)
            {
                const double need=levelExtra<=0.?std::max(0.,std::min(w-levelSunW,bus-levelSunW)):0.;
                const auto point=storagecycle::dispatch(spec.storage,celsius,batteryLeg,levelInLimit,outLimit,
                    std::max(0.,levelSunW-w)+levelExtra,need,dockState(levelExtra));
                if(levelCharge)
                {
                    c=point.chargeW;
                    t=levelExtra>0.?std::min({c,levelExtra,point.captureW}):0.;
                }
                if(levelDischarge && levelSunW<w && point.dischargeW>0. && point.outLeg>0.) d=point.dischargeW;
            }
            const double sun=levelSunW+t, ac=sun-c+d, home=w+ownDrawW;
            double in=std::max(0.,home-ac), out=std::max(0.,ac-home);
            // The car takes the surplus it was given first, the rest from the grid.
            const double toCar=std::min(out,ev.solarW);
            out-=toCar;
            in+=ev.gridW+(ev.solarW-toCar);
            m.pv+=sun; m.load+=home+ev.watts; m.gridIn+=in; m.gridOut+=out; m.charge+=c; m.discharge+=d;
        }
        const double each=1./shots;
        m.pv*=each; m.load*=each; m.gridIn*=each; m.gridOut*=each; m.charge*=each; m.discharge*=each;
        return m;
    }
private:
    // Dispatch on every power level of the spread. Storage follows the meter
    // within its limits, so it may charge and discharge in the same interval.
    // Returns false for a steady load, where the plain dispatch is exact.
    bool spreadDispatch(const energy::Hour& row,double scale,double extra,double inLimit)
    {
        const auto& s=spread();
        if(s.steady()) return false;
        const bool storing=policy!=Policy::Direct;
        const bool mayCharge=storing && stored<spec.storageWh-epsilon;
        const bool mayDischarge=storing && extra<=0. && stored>reserveWh()+epsilon;
        const double sunW=pv, outLimit=gridBatteryW(), bus=spec.busLimitW(), celsius=batteryCelsius();
        levelSunW=sunW; levelExtra=extra; levelInLimit=inLimit;
        levelCharge=mayCharge; levelDischarge=mayDischarge;
        // All load levels in this minute see the same ambient temperature
        // and equipment. Keep the low-load efficiency specific to each one.
        const bool dock=spec.storage.docked();
        const bool charging=mayCharge && (sunW>0. || extra>0.);
        const auto setup=!dock && (charging || mayDischarge)?
            storagecycle::prepareSingle(spec.storage,celsius,inLimit,outLimit):storagecycle::SingleSetup{};
        double in=0.,cell=0.,out=0.,drawn=0.,taken=0.,bought=0.;
        for(int i=0;i<s.size;++i)
        {
            if(s.p[i]<=0.) continue;
            const double w=s.e[i]/s.p[i], p=s.p[i];
            double c=0.,d=0.,t=0.;
            if((charging && (sunW>w || extra>0.)) || (mayDischarge && sunW<w))
            {
                const double need=extra<=0.?std::max(0.,std::min(w-sunW,bus-sunW)):0.;
                const double surplus=std::max(0.,sunW-w)+extra;
                const auto point=dock?
                    storagecycle::dispatch(spec.storage,celsius,batteryLeg,inLimit,outLimit,surplus,need,dockState(extra)):
                    storagecycle::singlePrepared(spec.storage,setup,batteryLeg,outLimit,
                        std::min(surplus,spec.storage.chargeCeiling),std::min(need,spec.storage.dischargeCeiling));
                if(mayCharge)
                {
                    c=point.chargeW;
                    t=extra>0.?std::min({c,extra,point.captureW}):0.;
                    cell+=p*c*point.inLeg;
                }
                if(mayDischarge && sunW<w && point.dischargeW>0. && point.outLeg>0.)
                {
                    d=point.dischargeW;
                    drawn+=p*d/point.outLeg;
                }
            }
            in+=p*c;
            out+=p*d;
            taken+=p*t;
            bought+=p*std::max(0.,w-(sunW+t-c+d));
        }
        charge=in;
        discharge=out;
        batteryPoint.chargeW=in;
        batteryPoint.dischargeW=out;
        if(in>0.) batteryPoint.inLeg=cell/in;
        if(out>0.) batteryPoint.outLeg=out/drawn;
        if(taken>0.)
        {
            pv+=taken;
            const double fraction=scale*taken/extra;
            for(int i=0;i<spec.count;++i)
                module[i]+=row.capturePart[i]*fraction*(faulted && fault==Fault::Shade && i==affected?.55:1.);
        }
        burst=std::max(0.,bought+s.other-std::max(0.,load-(pv-charge+discharge)));
        levelled=true;
        return true;
    }
    double invested=0.;
    int investedCents=0;
    PlaybackBudget playback{}; // display-only, rebuilt after loading
    void run(const Build& b,Policy mode,double hours,bool stopAtIncident,bool stopAtService=false,daily::Account account={})
    {
        if(!active) return;
        policy=mode;
        const auto next=aged(b.spec());
        // Keep optional practice-mode settings for other systems. Restore the
        // physical AC unit's losses even when loading a cached, equal spec.
        if(next.batteryLeg!=efficiency || spec.batteryLeg!=efficiency) batteryLeg=next.batteryLeg;
        if(!(spec==next))
        {
            changeArray(next);
            profileMonth=0;
            stored=std::clamp(stored,0.,spec.totalWh());
            std::fill(module+spec.count,module+energy::maxPanels,0.);
        }
        if(!std::isfinite(hours) || hours<0.) hours=0.;
        // Anchor long jumps to their original deadline. Subtracting 1/60 h
        // half a million times can otherwise miss the last midnight.
        const int firstDay=days;
        const double finish=hour+hours;
        // Simulate every affected interval even for a fast-forward. Split at
        // each load, solar, calendar and service boundary before changing state.
        for(;;)
        {
            if(profileMonth!=month) prepare();
            else if(profileDay!=day) prepareDay();
            if((snow && meltHours<=epsilon) || (hail && hailMinutes<=1.e-7))
            {
                snow=hail=false;
                meltHours=hailMinutes=0.;
                resumeConnection();
                schedule();
            }
            if(autoEvents && calendarFree() && clock()+epsilon>=nextFault)
            {
                occur();
                // A missing telemetry channel never trips a power circuit
                // or interrupts time-lapse playback and calendar jumps.
                if(stopAtIncident && !communication()) hours=0.;
                if(stopAtService && needsService()) { running=false; hours=0.; }
            }
            sample();
            if(hours<=0.) return;
            // Same representation as RoomDevice::from()/until(), including
            // times where (60*h+m)/60. would be just before h+m/60.
            const int nextMinute=minuteOfDay(hour)+1;
            const double minuteEnd=nextMinute/60+(nextMinute%60)/60.;
            double boundary=minuteEnd;
            if(hour<dawn) boundary=std::min(boundary,dawn);
            if(hour<dusk) boundary=std::min(boundary,dusk);
            if(!diffuse.empty())
                for(double edge:beamEdges) if(hour<edge) boundary=std::min(boundary,edge);
            if(diffuse.empty() && secondCurve && !secondCurve->diffuse.empty())
                for(double edge:secondCurve->beamEdges) if(hour<edge) boundary=std::min(boundary,edge);
            if(ev.cfg.enabled)
                boundary=std::min(boundary,ev.boundary());
            // Stop DC capture the instant the pack is full. Only genuine AC
            // surplus is available to an EV or to the grid after this point.
            if(spec.auxiliary() && !outage())
                boundary=std::min(boundary,hour+std::max(1.e-13,joint.untilBoundary()));
            else if(charge>0. && (ev.cfg.enabled || spec.dcChargeW>0.))
            {
                // With power levels the pack may give and take in one
                // interval. Only the net flow fills it.
                const double net=charge*batteryPoint.inLeg-(levelled && discharge>0.?discharge/batteryPoint.outLeg:0.);
                const double target=spec.storage.docked()?spec.storage.nextDockEdge(stored,dockState(0.).reserve):spec.storageWh;
                if(net>0.) boundary=std::min(boundary,hour+std::max(epsilon,(target-stored)/net));
            }
            if(autoEvents && calendarFree()) boundary=std::min(boundary,nextFault-days*24.);
            const bool timedOutage=outage() && (called || repairMinutes>0.);
            if(timedOutage) boundary=std::min(boundary,hour+repairMinutes/60.);
            if(snow) boundary=std::min(boundary,hour+meltHours);
            if(hail) boundary=std::min(boundary,hour+hailMinutes/60.);
            if(trialHours>0.) boundary=std::min(boundary,hour+trialHours);
            // A timer ending at midnight may round one ulp below 24.
            if(boundary+epsilon>=minuteEnd) boundary=minuteEnd;
            const double span=boundary-hour;
            const double elapsed=std::min(span,hours);
            integrate(elapsed);
            if(timedOutage) repairMinutes=std::max(0.,repairMinutes-60.*elapsed);
            if(snow) meltHours=std::max(0.,meltHours-elapsed);
            if(hail) hailMinutes=std::max(0.,hailMinutes-60.*elapsed);
            if(trialHours>0.)
            {
                trialHours-=elapsed;
                if(trialHours<=epsilon)
                {
                    trialHours=0.;
                    trialSky=energy::Irradiance::Typical;
                    profileMonth=0;
                }
            }
            hour=hours+epsilon>=span?boundary:hour+elapsed;
            hours=hours<=span+epsilon?0.:finish-((days-firstDay)*24.+hour);
            if(hour>=24.)
            {
                hour=0.;
                ++days;
                recent.closeDay(today);
                account.close(total.euro(),today.euro());
                today=Totals{};
                std::fill_n(removedTodayKWh,roomKinds,0.);
                ev.midnight();
                if(++day>monthLength(year,month))
                {
                    day=1;
                    if(++month>12) { month=1; ++year; }
                }
            }
            if(timedOutage && repairMinutes<=1.e-7) resolve();
        }
    }

    static constexpr double epsilon=1.e-10;
    Policy policy=Policy::Self;
    energy::ArraySpec spec{};
    energy::Day profile{};
    // Independent snapshots share only an immutable day. The next date or
    // change of installation gets fresh bins before it can modify them.
    std::shared_ptr<energy::MinuteDay> minutePower;
    // Trial copies may share the same immutable month. A change to the
    // hardware, site, month or weather override creates a new set instead.
    std::shared_ptr<const energy::MonthShape> geometry,unshaded;
    int profileMonth=0,profileDay=0,noonHour=12;
    energy::Irradiance trialSky=energy::Irradiance::Typical;
    double trialHours=0.;
    double dawn=0., dusk=24., baseShare=1., nextFault=0.;
    // Set by sample() for the current interval. Rebuilt after loading.
    double burst=0.;
    bool levelled=false;
    // What the level dispatch started from, for moment(). Display only.
    double levelSunW=0., levelExtra=0., levelInLimit=0.;
    bool levelCharge=false, levelDischarge=false;
    std::shared_ptr<loadseconds::Cache> spreads;
    double beamEdges[2]{};
    std::vector<energy::Hour> diffuse;
    int lastWinter=0, lastHail=0;
    enum class Due { Service, Snow, Hail };
    Due due=Due::Service;
    double clock() const { return days*24.+hour; }
    // Telemetry can stay unavailable indefinitely. One temporary physical
    // event takes priority without destroying that channel or its diagnosis.
    bool heldConnection=false;
    int skippedService=0;
    bool calendarFree() const { return !incident() || communication(); }
    int serviceSlot() const { return (repaired+int(communication())+skippedService)%4; }
    void holdConnection()
    {
        if(!communication()) return;
        heldConnection=true;
        faulted=false;
    }
    void resumeConnection()
    {
        if(!heldConnection) return;
        heldConnection=false;
        faulted=true;
        fault=Fault::Offline;
    }
    void book(int months,bool first)
    {
        // Advance civil months from the current date. End-of-month starts
        // land on the last valid date of the target month, including Feb 29.
        int gap=0,y=year,m=month;
        for(int i=0;i<months;++i)
        {
            gap+=monthLength(y,m);
            if(++m>12) { m=1; ++y; }
        }
        gap+=std::min(day,monthLength(y,m))-day;
        due=Due::Service;
        // Let the first telemetry and grid scenarios run before seasonal
        // weather can occupy a window. Only one physical incident at a time.
        if(!first && incidents>1)
        {
            if((m==12 || m<=2) && lastWinter!=y+(m==12)) due=Due::Snow;
            if(m>=5 && m<=8 && lastHail!=y) due=Due::Hail;
        }
        const double at=first?hour:due==Due::Snow?22.:due==Due::Hail?14.:serviceSlot()==1?18.:11.;
        nextFault=(days+double(gap))*24.+at;
    }
    void schedule()
    {
        // Simulation cadence only. A skipped case advances the timetable
        // without counting as a failure. No real device failure rates.
        constexpr int interval[]={2,2,3,3,4,2,3,4};
        book(interval[(std::max(1,incidents)-1+skippedService)%8],false);
    }
    void occur()
    {
        if(due!=Due::Service) holdConnection();
        if(due==Due::Snow)
        {
            ++incidents;
            lastWinter=year+(month==12);
            lastSnowDay=days;
            snowWh=0.;
            snow=true;
            meltHours=17.;
        }
        else if(due==Due::Hail)
        {
            // This individual simulated shower leaves the array undamaged.
            ++incidents;
            lastHail=year;
            lastHailDay=days;
            hail=true;
            hailMinutes=30.;
        }
        else
        {
            constexpr Fault order[]={Fault::Offline,Fault::Trip,Fault::Shade,Fault::Heat};
            const auto issue=order[serviceSlot()];
            if(communication() && issue!=Fault::Trip)
            {
                // Do not stack a second manual task on an open service case.
                // Keep the original seasonal intervals and outage cadence.
                skippedService=(skippedService+1)%8;
                schedule();
                return;
            }
            trigger(issue,Connection((repaired/4)%3));
            // Scenario assumption only. A hand-started outage stays open
            // until the player calls service. Scheduled ones end after 6 h.
            if(outage()) repairMinutes=360.;
        }
    }
    void resolve()
    {
        faulted=called=false;
        if(heldConnection) resumeConnection();
        else
        {
            connection=Connection::Wifi;
            diagnosed=false;
            skippedService=0;
        }
        repairMinutes=0.;
        ++repaired;
        schedule();
    }
    void fitDaylight(energy::Day& curve) const
    {
        // production() stores integrated Wh. Sample the active fraction
        // at its actual W between the dawn and dusk clock boundaries.
        for(int h=0;h<24;++h)
        {
            const double lit=std::min(h+1.,dusk)-std::max(double(h),dawn);
            if(lit<=0. || lit>=1.) continue;
            auto& row=curve.h[h];
            row.pv/=lit;
            row.captureW/=lit;
            for(int i=0;i<spec.count;++i)
            {
                row.module[i]/=lit;
                row.capturePart[i]/=lit;
            }
        }
    }
    #include "SolarAuxiliaryDispatch.inl"
    void prepare()
    {
        profileMonth=month;
        prepareAuxiliary();
        const bool normal=trialSky==energy::Irradiance::Typical;
        const int civilDays=monthLength(year,month);
        geometry=std::make_shared<energy::MonthShape>(spec,month-1,normal,civilDays);
        diffuse.clear();
        unshaded.reset();
        // A shadow may touch the glass on the first or last day of a month
        // without ever crossing the mid-month representative path.
        if(spec.shadows.active())
        {
            auto open=spec;
            open.shadows={};
            unshaded=std::make_shared<energy::MonthShape>(open,month-1,normal,civilDays);
        }
        prepareDay();
    }
    void prepareDay()
    {
        // A calendar jump visits midnight like normal playback. Neither
        // changes the stored Wh, schedule or state of an active trial.
        profileDay=day;
        prepareBalconyDay();
        const energy::Sky sky(spec.city,month-1,trialSky==energy::Irradiance::Typical?day:0,spec.localWeather);
        const double half=sky.halfDay(),noon=12.+sky.offset;
        dawn=std::clamp(noon-half,0.,24.);
        dusk=std::clamp(noon+half,0.,24.);
        noonHour=std::clamp(int(noon),1,22);
        if(!minutePower || minutePower.use_count()>1) minutePower=std::make_shared<energy::MinuteDay>();
        profile=energy::production(spec,month-1,nullptr,trialSky,day,geometry.get(),minutePower.get());
        fitDaylight(profile);
        fitMinuteEdges(*minutePower);
        if(!unshaded) return;
        const double direct=sky.directHalfDay();
        if(direct<=0.) { diffuse.clear(); return; }
        beamEdges[0]=std::clamp(noon-direct,0.,24.);
        beamEdges[1]=std::clamp(noon+direct,0.,24.);
        diffuse.resize(2);
        // The unshaded month differs only in the precomputed shadow rays.
        auto open=std::make_unique<energy::MinuteDay>();
        auto clear=energy::production(spec,month-1,nullptr,trialSky,day,unshaded.get(),open.get());
        fitDaylight(clear);
        fitMinuteEdges(*open);
        energy::MinutePower before[24];
        for(int h=0;h<24;++h) before[h]={profile.h[h].pv,profile.h[h].captureW};
        fitDiffuseMinutes(clear,*open);
        energy::MinutePower weighted[24];
        for(int h=0;h<24;++h) weighted[h]={clear.h[h].pv,clear.h[h].captureW};
        coverRefund(profile,clear);
        fitShading(profile,clear);
        fitBeamMinutes(*open,before,weighted,clear);
    }
    // The day bins are Wh per minute expressed as mean W. The clock stops
    // at dawn and dusk, so only the illuminated part of a split minute is
    // integrated. Undo that fraction once, including a sub-minute polar day.
    void fitMinuteEdges(energy::MinuteDay& curve) const
    {
        const int first=minuteOfDay(dawn),last=minuteOfDay(dusk);
        const auto restore=[&](int i)
        {
            const double fraction=std::min(i+1.,dusk*60.)-std::max(double(i),dawn*60.);
            if(fraction>0. && fraction<1.)
            {
                curve[i].pv/=fraction;
                curve[i].captureW/=fraction;
            }
        };
        restore(first);
        if(first!=last) restore(last);
    }

    // The diffuse-only shoulders and the beam can meet in the same minute.
    // Keep an extra reading for the portion outside the beam, just like
    // diffuse[] keeps its unshaded panel shares. Charge the real integral
    // of each shoulder to the shaded hour before settling its remainder.
    energy::MinutePower shoulder[2]{};
    void fitDiffuseMinutes(energy::Day& clear,const energy::MinuteDay& open)
    {
        const int cut[]={minuteOfDay(beamEdges[0]),minuteOfDay(beamEdges[1])};
        for(int s=0;s<2;++s)
        {
            diffuse[s]=clear.h[cut[s]/60];
            shoulder[s]=open[cut[s]];
        }
        for(int s=0;s<2;++s)
        {
            const int h=cut[s]/60;
            if(s && h==cut[0]/60) break;
            const double start=std::max(double(h),dawn)*60.,end=std::min(h+1.,dusk)*60.;
            const double a=std::max(start,beamEdges[0]*60.),b=std::min(end,beamEdges[1]*60.);
            const double width=(a-start)+(end-b);
            if(width<=epsilon || b<=a) continue;
            double ac=0.,dc=0.;
            for(int i=int(start);i<end;++i)
            {
                const double dt=std::max(0.,std::min(i+1.,a)-std::max(double(i),start))+
                                std::max(0.,std::min(i+1.,end)-std::max(double(i),b));
                ac+=open[i].pv*dt;
                dc+=open[i].captureW*dt;
            }
            auto& row=clear.h[h];
            const double fac=row.pv>0.?ac/(width*row.pv):0.;
            const double fdc=row.captureW>0.?dc/(width*row.captureW):0.;
            row.pv*=fac;
            row.captureW*=fdc;
            for(int j=0;j<spec.count;++j)
            {
                row.module[j]*=fac;
                row.capturePart[j]*=fdc;
            }
        }
    }

    void fitBeamMinutes(const energy::MinuteDay& open,const energy::MinutePower* before,
                        const energy::MinutePower* weighted,const energy::Day& clear)
    {
        auto& curve=*minutePower;
        const double a=beamEdges[0]*60.,b=beamEdges[1]*60.;
        for(int h=int(dawn);h<dusk;++h)
        {
            const double start=std::max(double(h),dawn)*60.,end=std::min(h+1.,dusk)*60.;
            const double lo=std::max(start,a),hi=std::min(end,b);
            const auto& row=profile.h[h];
            if(start<lo || end>hi)
            {
                // coverRefund can reduce a completely shaded module's
                // shoulder. Preserve the clear curve's original proportions.
                const auto& adjusted=clear.h[h];
                const double keep=weighted[h].pv>0.?adjusted.pv/weighted[h].pv:1.;
                for(int s=0;s<2;++s) if(minuteOfDay(beamEdges[s])/60==h && keep!=1.)
                {
                    shoulder[s].pv*=keep;
                    auto& edge=diffuse[s];
                    for(int j=0;j<spec.count;++j) edge.module[j]=adjusted.module[j]*edge.pv/weighted[h].pv;
                    edge.pv*=keep;
                }
                for(int i=int(start);i<end;++i) if(i+1.<=lo || i>=hi)
                {
                    curve[i]=open[i];
                    curve[i].pv*=keep;
                }
                if(hi<=lo) continue;
            }
            // Only retime the portions whose Wh actually moved. Preserve
            // their mean, contracting excursions if a peak hits the ceiling.
            if(start==lo && end==hi && row.pv==before[h].pv && row.captureW==before[h].captureW) continue;
            const auto fit=[&](double energy::MinutePower::*field,double target,double limit)
            {
                double total=0.,peak=0.;
                for(int i=int(lo);i<hi;++i)
                {
                    const double w=curve[i].*field;
                    total+=w*(std::min(i+1.,hi)-std::max(double(i),lo));
                    peak=std::max(peak,w);
                }
                const double mean=total/(hi-lo);
                double slope=mean>0.?target/mean:0.;
                if(peak>mean) slope=std::min(slope,std::max(0.,limit-target)/(peak-mean));
                for(int i=int(lo);i<hi;++i)
                {
                    double& w=curve[i].*field;
                    w=std::max(0.,target+(w-mean)*slope);
                }
            };
            fit(&energy::MinutePower::pv,row.pv,spec.acLimitW);
            if(spec.dcChargeW>0.)
                fit(&energy::MinutePower::captureW,row.captureW,spec.excess(spec.dcInputW));
        }
    }
    // fitShading returns the unshaded output to the part of an edge hour
    // without a beam and takes the same Wh from the sunlit hours towards
    // noon. A module that its bypass diodes hold near zero all morning has
    // nothing to give back. Return only what its sunlit hours can cover, so
    // each module's day still adds up to the shaded production.
    void coverRefund(const energy::Day& curve,energy::Day& clear) const
    {
        const int h0=noonHour;
        const double litNoon=std::min(h0+1.,dusk)-std::max(double(h0),dawn);
        const double beamNoon=std::max(0.,std::min(h0+1.,beamEdges[1])-std::max(double(h0),beamEdges[0]));
        // The noon hour first covers its own part without a beam.
        if(beamNoon<litNoon) for(int i=0;i<spec.count;++i)
        {
            const double owed=(clear.h[h0].module[i]-curve.h[h0].module[i])*(litNoon-beamNoon);
            const double cover=curve.h[h0].module[i]*beamNoon*.999;
            if(owed<=cover) continue;
            const double less=(1.-cover/owed)*(clear.h[h0].module[i]-curve.h[h0].module[i]);
            clear.h[h0].module[i]-=less;
            clear.h[h0].pv-=less;
        }
        for(int side=0;side<2;++side) for(int i=0;i<spec.count;++i)
        {
            const int step=side?-1:1,first=std::clamp(int(side?dusk:dawn),0,23);
            double owed=0.,cover=0.;
            for(int h=first;h!=noonHour;h+=step)
            {
                const double lit=std::min(h+1.,dusk)-std::max(double(h),dawn);
                const double beam=std::max(0.,std::min(h+1.,beamEdges[1])-std::max(double(h),beamEdges[0]));
                if(beam<lit) owed+=(clear.h[h].module[i]-curve.h[h].module[i])*(lit-beam);
                cover+=curve.h[h].module[i]*beam;
            }
            // Both sides settle what is left in the noon hour.
            const double noon=curve.h[h0].module[i]*beamNoon-(clear.h[h0].module[i]-curve.h[h0].module[i])*(litNoon-beamNoon);
            cover+=.5*std::max(0.,noon);
            if(owed<=cover*.999) continue;
            const double keep=owed>0.?std::max(0.,cover*.999/owed):1.;
            for(int h=first;h!=noonHour;h+=step)
            {
                const double lit=std::min(h+1.,dusk)-std::max(double(h),dawn);
                const double beam=std::max(0.,std::min(h+1.,beamEdges[1])-std::max(double(h),beamEdges[0]));
                if(beam>=lit) continue;
                const double less=(1.-keep)*(clear.h[h].module[i]-curve.h[h].module[i]);
                clear.h[h].module[i]-=less;
                clear.h[h].pv-=less;
            }
        }
    }
    void fitShading(energy::Day& curve,const energy::Day& clear) const
    {
        double pending[2][energy::maxPanels]{};
        for(int pass=0;pass<=(spec.dcChargeW>0.?1:0);++pass)
        for(int side=0;side<2;++side)
        {
            const double ceiling=pass?spec.excess(spec.dcInputW):spec.acLimitW;
            const int step=side?-1:1;
            double extra[energy::maxPanels]{};
            for(int h=std::clamp(int(side?dusk:dawn),0,23);h!=noonHour;h+=step)
            {
                auto& row=curve.h[h];
                auto& modules=pass?row.capturePart:row.module;
                auto& pvHere=pass?row.captureW:row.pv;
                const auto& untouched=pass?clear.h[h].capturePart:clear.h[h].module;
                const double lit=std::min(h+1.,dusk)-std::max(double(h),dawn);
                const double beam=std::max(0.,std::min(h+1.,beamEdges[1])-std::max(double(h),beamEdges[0]));
                if(beam<lit)
                    for(int i=0;i<spec.count;++i)
                        extra[i]+=(untouched[i]-modules[i])*(lit-beam);
                if(beam<=0.)
                {
                    pvHere=pass?clear.h[h].captureW:clear.h[h].pv;
                    std::copy_n(untouched,spec.count,modules);
                    continue;
                }
                // Settle the difference on the sunlit part, carrying any
                // overflow inward. An AC cap can shift shares between panels.
                double refund=0.;
                pvHere=0.;
                for(int i=0;i<spec.count;++i)
                {
                    const double removed=std::clamp(extra[i],0.,modules[i]*beam);
                    extra[i]-=removed;
                    modules[i]=std::max(0.,modules[i]-removed/beam);
                    pvHere+=modules[i];
                    refund-=std::min(0.,extra[i]);
                }
                if(refund>0.)
                {
                    const double share=std::clamp((ceiling-pvHere)*beam/refund,0.,1.);
                    for(int i=0;i<spec.count;++i) if(extra[i]<0.)
                    {
                        const double added=-extra[i]*share;
                        extra[i]+=added;
                        modules[i]+=added/beam;
                        pvHere+=added/beam;
                    }
                }
                if(std::all_of(extra,extra+spec.count,[](double x){return std::abs(x)<1.e-10;})) break;
            }
            for(int i=0;i<spec.count;++i) pending[pass][i]+=extra[i];
        }
        // Both diffuse edges can meet in the same civil hour at high latitudes.
        // Settle all remaining Wh on its direct segment exactly once.
        const int h=noonHour;
        const double lit=std::min(h+1.,dusk)-std::max(double(h),dawn);
        const double beam=std::min(h+1.,beamEdges[1])-std::max(double(h),beamEdges[0]);
        if(beam<=0.) return;
        for(int pass=0;pass<=(spec.dcChargeW>0.?1:0);++pass)
        {
            auto& row=curve.h[h];
            auto& modules=pass?row.capturePart:row.module;
            const auto& untouched=pass?clear.h[h].capturePart:clear.h[h].module;
            auto& pvHere=pass?row.captureW:row.pv;
            pvHere=0.;
            for(int i=0;i<spec.count;++i)
            {
                const double implicit=(untouched[i]-modules[i])*(lit-beam);
                modules[i]=std::max(0.,modules[i]-(pending[pass][i]+implicit)/beam);
                pvHere+=modules[i];
            }
            const double ceiling=pass?spec.excess(spec.dcInputW):spec.acLimitW;
            if(pvHere>ceiling)
            {
                for(int i=0;i<spec.count;++i) modules[i]*=ceiling/pvHere;
                pvHere=ceiling;
            }
        }
    }
    storagecycle::DockRequest dockState(double extra) const
    {
        storagecycle::DockRequest state{stored,extra};
        state.reserve=!outage() && policy==Policy::Reserve?reservePercent*.01:spec.storage.reserveShare;
        return state;
    }
    double reserveWh() const
    {
        return spec.storageWh*std::max(batteryPoint.floor,!outage() && policy==Policy::Reserve?reservePercent*.01:spec.storage.reserveShare);
    }
    void sample()
    {
        load=homeLoad();
        const bool dark=hour<dawn || hour>=dusk || outage() || isolated;
        const double scale=dark?0.:(faulted && fault==Fault::Heat?.7:1.)*(1.-snowLoss());
        const auto& row=atHour(hour);
        const auto factors=minuteFactors(hour,row);
        const double acScale=scale*factors.pv,dcScale=scale*factors.captureW;
        pv=0.;
        double extra=0.;
        const bool coupled=spec.dcChargeW>0. && policy!=Policy::Direct && !dark;
        for(int i=0;i<spec.count;++i)
        {
            const bool shade=faulted && fault==Fault::Shade && i==affected;
            const double factor=shade?.55:1.;
            module[i]=row.module[i]*acScale*factor;
            pv+=module[i];
            if(coupled) extra+=row.capturePart[i]*dcScale*factor;
        }
        charge=discharge=gridIn=gridOut=unmet=burst=ownDrawW=0.;
        levelled=false;
        const double inLimit=coupled?spec.dcChargeW:spec.acChargeW>0. && !isolated?spec.acChargeW:gridBatteryW();
        const double need=extra<=0.?std::max(0.,std::min(load-pv,spec.busLimitW()-pv)):0.;
        // During an outage the independent socket supplies the entire load or
        // trips. Its derated limit is checked by overloaded() below.
        batteryPoint=storagecycle::dispatch(spec.storage,batteryCelsius(),batteryLeg,inLimit,outage()?ratedBackupW():gridBatteryW(),
            std::max(0.,pv-load)+extra,outage()?load:need,dockState(extra));
        if(outage())
        {
            ev.sample(year,month,day,days,hour,0.,true);
            balconyPV=0.;
            if(backup && backupW()>0. && !overloaded() && backupStored()>reserveWh()+epsilon) discharge=load;
            unmet=load-discharge;
            return;
        }
        if(spec.auxiliary()) sampleAuxiliary(row,scale,dcScale,extra);
        else if(loadseconds::enabled() && spreadDispatch(row,dcScale,extra,inLimit)) {}
        else if(policy!=Policy::Direct)
        {
            if(stored<spec.storageWh-epsilon)
                charge=batteryPoint.chargeW;
            if(charge>0. && extra>0.)
            {
                const double taken=std::min({charge,extra,batteryPoint.captureW});
                pv+=taken;
                const double fraction=dcScale*taken/extra;
                for(int i=0;i<spec.count;++i)
                    module[i]+=row.capturePart[i]*fraction*(faulted && fault==Fault::Shade && i==affected?.55:1.);
            }
            if(extra<=0. && pv<load && stored>reserveWh()+epsilon)
                discharge=batteryPoint.dischargeW;
        }
        // Neither charging nor discharging: the electronics still draw, one
        // more load in the home.
        if(!spec.auxiliary() && spec.storageWh>0. && charge<=0. && discharge<=0.)
            ownDrawW=storagecycle::idleW(spec.storage,stored<=reserveWh()+epsilon);
        if(spec.auxiliary())
        {
            ownDrawW+=spec.storage.inverterIdleW(joint.sun[0]+joint.clip[0]);
            if(spec.balcony) ownDrawW+=spec.balcony->storage.inverterIdleW(joint.sun[1]+joint.clip[1]);
        }
        else ownDrawW+=spec.storage.inverterIdleW(pv+extra);
        load+=ownDrawW;
        const double ac=pv-charge+discharge;
        gridIn=std::max(0.,load-ac);
        gridOut=std::max(0.,ac-load);
        // The EV is downstream of residential dispatch. Neither the home
        // battery nor the emergency circuit supplies traction energy.
        ev.sample(year,month,day,days,hour,gridOut,false);
        load+=ev.watts;
        gridIn+=ev.gridW;
        gridOut-=ev.solarW;
    }
    void integrate(double dt)
    {
        // Clip the energy of the last fractional interval when a full pack
        // stops charging or the reserve is reached. The balance goes to the
        // grid, or to unmet demand during an outage. Start with an empty pack.
        const double before=total.euro();
        double input=charge*dt,output=discharge*dt;
        if(spec.auxiliary() && !outage()) integrateAuxiliary(dt);
        else
        {
            // Emergency power remains confined to the original backup socket.
            double& balance=spec.auxiliary()?joint.bank[spec.acBranch.existing?2:0].stored:stored;
            output=std::min(output,std::max(0.,balance-reserveWh())*batteryPoint.outLeg);
            input=std::min(input,(std::max(0.,spec.storageWh-balance)+
                (levelled?output/batteryPoint.outLeg:0.))/batteryPoint.inLeg);
            acceptedWh+=input*batteryPoint.inLeg;
            withdrawnWh+=output/batteryPoint.outLeg;
            balance=std::clamp(balance+input*batteryPoint.inLeg-output/batteryPoint.outLeg,0.,spec.storageWh);
            if(spec.auxiliary()) stored=joint.sum();
        }
        // A pack that fills up or reaches its reserve inside the interval is
        // idle for the remainder. Book the own draw for exactly that part, so
        // the result does not depend on where a run is cut into steps.
        double ownClipWh=0.;
        if(!spec.auxiliary() && spec.storage.awakeW>0. && dt>0. && !outage())
        {
            if(discharge>0.) ownClipWh=spec.storage.restW*dt*(1.-output/(discharge*dt));
            else if(charge>0.) ownClipWh=spec.storage.awakeW*dt*(1.-input/(charge*dt));
        }
        const double ownWh=ownDrawW*dt+std::max(0.,ownClipWh);
        ownDrawWh+=ownWh;
        const double demand=load*dt+std::max(0.,ownClipWh), generated=pv*dt;
        ev.book(dt,tariff);
        if(snow) snowWh+=generated*snowLoss()/(1.-snowLoss());
        // Charging the home battery and importing for the car can happen
        // together. The PV assigned to storage cannot also serve the car.
        // `burst` is the mean power that the levels above the PV and storage
        // limits take from the grid while the same amount leaves unused.
        const double plain=std::min(demand,std::max(0.,generated-input)+output);
        const double served=levelled?std::max(0.,plain-burst*dt):plain;
        auto book=[&](Totals& ledger)
        {
            ledger.load+=demand*.001;
            ledger.pv+=generated*.001;
            ledger.charge+=input*.001;
            ledger.discharge+=output*.001;
            ledger.used+=served*.001;
            ledger.evRateCorrection+=ev.solarW*dt*.001*(ev.rate(tariff)-tariff);
            // The storage's own draw is metered as load. It is no household
            // use, so take its value out of the benefit again. The existing
            // correction term carries it without a new saved field.
            ledger.evRateCorrection-=ownWh*.001*tariff;
            ledger.evGridCorrection+=ev.gridW*dt*.001*(ev.rate(tariff)-tariff);
            if(outage()) ledger.unmet+=(demand-served)*.001;
            else
            {
                ledger.gridIn+=(demand-served)*.001;
                ledger.gridOut+=std::max(0.,levelled?generated+output-served-input:generated-served-input)*.001;
            }
        };
        book(today);
        book(total);
        for(int i=0;i<spec.count;++i)
        {
            const double kWh=module[i]*dt*.001;
            today.module[i]+=kWh;
            total.module[i]+=kWh;
        }
        // A battery reaching its reserve mid-interval supplies the entire
        // emergency circuit for only that fraction of the interval.
        const double poweredHours=outage()?(load>0.?served/load:0.):dt;
        for(int i=0;i<installed;++i) if(on(i))
        {
            const double kWh=apps[i].watts*poweredHours*.001;
            today.app[i]+=kWh;
            total.app[i]+=kWh;
        }
        if(paybackDay<0 && invested>0. && before<invested && total.euro()>=invested)
        {
            // Locate the first crossing inside this interval, including a
            // battery hitting reserve before the next hour and the EV rate.
            // Do not change the dispatch or split a ledger entry.
            const double correction=ev.solarW*.001*(ev.rate(tariff)-tariff);
            double lo=0.,hi=dt;
            for(int i=0;i<36;++i)
            {
                const double t=.5*(lo+hi);
                const double available=std::max(0.,pv*t-std::min(input,charge*t))+
                    std::min(output,discharge*t);
                const double saved=std::max(0.,std::min(load*t,available)-burst*t)*.001*tariff+t*correction;
                if(before+saved<invested) lo=t;
                else hi=t;
            }
            const int minute=int((hour+hi)*60.+1.e-7);
            paybackDay=days+minute/1440;
            paybackMinute=minute%1440;
            paybackInvestmentCents=investedCents;
        }
    }
};
}
