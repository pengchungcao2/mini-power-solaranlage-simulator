#pragma once

#include "SolarEnergy.h"

namespace solar::energy
{
// Power at one household meter. Direct stores can only receive their own
// PV, including clipped DC. The AC appliance sees only the surplus that
// the two inverters actually delivered to the common bus.
struct SharedMeter
{
    static constexpr double tolerance=1.e-8;
    struct Bank
    {
        storagecycle::Profile profile{};
        double wh=0.,inLimit=0.,outLimit=0.,leg=0.,reserve=0.;
        double stored=0.;
        double accepted=0.,withdrawn=0.;
        double chargeShare=1.,dischargeShare=1.;
        void configure(const ArraySpec& s)
        {
            profile=s.storage;
            wh=s.storageWh;
            leg=s.batteryLeg;
            outLimit=std::min(s.acLimitW,s.batteryLimitW>0.?s.batteryLimitW:wh*.5);
            inLimit=s.dcChargeW>0.?s.dcChargeW:s.acChargeW>0.?s.acChargeW:outLimit;
        }
    };
    Bank bank[3]{}; // main, balcony, shared AC
    bool initialized=false;
    double chargeLimit=1.e12,dischargeLimit=1.e12;
    double bus[2]{},sun[2]{},clip[2]{},temperature=0.;
    bool enabled=false;
    struct Flow
    {
        double charge[3]{},discharge[3]{},capture[3]{},accepted[3]{},withdrawn[3]{};
        double bought=0.;
        void add(const Flow& f,double weight)
        {
            for(int i=0;i<3;++i)
            {
                charge[i]+=weight*f.charge[i];
                discharge[i]+=weight*f.discharge[i];
                capture[i]+=weight*f.capture[i];
                accepted[i]+=weight*f.accepted[i];
                withdrawn[i]+=weight*f.withdrawn[i];
            }
            bought+=weight*f.bought;
        }
    };
    double sum() const { return bank[0].stored+bank[1].stored+bank[2].stored; }
    void configure(const ArraySpec& s,double stored)
    {
        chargeLimit=s.storage.chargeCeiling;
        dischargeLimit=s.storage.dischargeCeiling;
        const auto& ac=s.acBranch;
        bus[0]=s.acLimitW;
        bus[1]=s.balcony?s.balcony->acLimitW:0.;
        if(!ac.existing) bank[0].configure(s);
        else bank[0]={};
        if(s.balcony) bank[1].configure(*s.balcony);
        else bank[1]={};
        auto& rack=bank[2];
        rack.profile=ac.profile;
        rack.wh=ac.wh;
        rack.inLimit=ac.inW;
        rack.outLimit=ac.outW;
        rack.leg=ac.leg;
        // The archive stores one Wh balance. Only on load, split the
        // physical balance in proportion to capacities. A new purchase
        // keeps each existing balance and starts the added battery empty.
        for(auto& b:bank)
        {
            if(!initialized && s.totalWh()>0.) b.stored=stored*b.wh/s.totalWh();
            b.stored=std::clamp(b.stored,0.,b.wh);
        }
        initialized=true;
    }
    void prepare(double celsius,double minimum,bool active,bool levels=false)
    {
        temperature=celsius;
        enabled=active;
        for(auto& b:bank) if(b.wh>0.)
        {
            const auto point=storagecycle::dispatch(b.profile,temperature,b.leg,b.inLimit,b.outLimit,0.,0.);
            b.reserve=b.wh*std::max(minimum<0.?b.profile.reserveShare:minimum,point.floor);
            b.chargeShare=levels || b.stored<b.wh-tolerance?1.:0.;
            b.dischargeShare=b.stored>b.reserve+tolerance || (levels && b.stored>=b.reserve-tolerance)?1.:0.;
        }
    }
    Flow at(double demand) const
    {
        Flow result;
        double chargeLeft=chargeLimit,dischargeLeft=dischargeLimit;
        double net=sun[0]+sun[1]-demand;
        double headroom=bus[0]+bus[1]-sun[0]-sun[1];
        // Consume each Wh once. Both DC stages get first use of their own
        // power, then the AC branch covers only the residual at the meter.
        if(enabled) for(int i=0;i<3;++i)
        {
            const auto& b=bank[i];
            if(b.wh<=0.) continue;
            const double dc=i<2?clip[i]:0.;
            const double surplus=std::max(0.,net);
            const double available=dc+(i<2?std::min(surplus,sun[i]):surplus);
            const double room=i<2?bus[i]-sun[i]:headroom;
            const double need=dc>0.?0.:std::max(0.,std::min(-net,room));
            const auto point=storagecycle::dispatch(b.profile,temperature,b.leg,b.inLimit,b.outLimit,
                i==0?available:std::min(chargeLeft,available),std::min(dischargeLeft,need),
                {b.stored,dc,0.,1.e12,0.,b.reserve/b.wh});
            result.charge[i]=point.chargeW*b.chargeShare;
            result.discharge[i]=point.dischargeW*b.dischargeShare;
            chargeLeft=std::max(0.,chargeLeft-result.charge[i]);
            dischargeLeft=std::max(0.,dischargeLeft-result.discharge[i]);
            result.capture[i]=std::min({dc,result.charge[i],point.captureW});
            result.accepted[i]=result.charge[i]*point.inLeg;
            result.withdrawn[i]=result.discharge[i]>0.?result.discharge[i]/point.outLeg:0.;
            const double ac=result.discharge[i]+result.capture[i]-result.charge[i];
            net+=ac;
            headroom-=ac;
        }
        result.bought=std::max(0.,-net);
        return result;
    }
    // At different load levels the same cell can both give and receive
    // energy within one interval. At either bound, admit only the share
    // supported by the opposite flow. Pass the unused power downstream.
    bool balance(int i,const Flow& f)
    {
        auto& b=bank[i];
        if(b.wh<=0.) return false;
        if(b.stored>=b.wh-tolerance && f.accepted[i]>f.withdrawn[i])
            b.chargeShare=f.withdrawn[i]/f.accepted[i];
        else if(b.stored<=b.reserve+tolerance && f.withdrawn[i]>f.accepted[i])
            b.dischargeShare=f.accepted[i]/f.withdrawn[i];
        else return false;
        return true;
    }
    // Stop at the first device boundary. Re-evaluating the whole meter
    // there lets the next store pick up the rest of the same interval.
    double untilBoundary() const
    {
        double span=24.;
        for(const auto& b:bank)
        {
            const double rate=b.accepted-b.withdrawn;
            if(rate>0. && b.stored<b.wh-tolerance)
            {
                double target=b.stored<b.reserve-tolerance?b.reserve:b.wh;
                if(b.profile.docked()) target=std::min(target,b.profile.nextDockEdge(b.stored,b.reserve/b.wh));
                span=std::min(span,(target-b.stored)/rate);
            }
            if(rate<0. && b.stored>b.reserve+tolerance)
                span=std::min(span,(b.stored-b.reserve)/-rate);
        }
        return span;
    }
};
}
