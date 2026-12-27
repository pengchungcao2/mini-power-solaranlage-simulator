#pragma once

#include "SolarModel.h"
#include <cstdint>

namespace solar::sounds
{
constexpr float gain(int mainVolume,int channel)
{
    return float(std::clamp(mainVolume,0,100)*std::clamp(channel,0,100))/10000.f;
}

enum class Cue { Quiet, Tap, Stamp, Brake, Carton, Lift, Seat, Foot, Drill, Ratchet, Lock, Cut, Strip, Plug, Relay, Reject, Unlock, Credit, Count };

constexpr int priority(Cue cue)
{
    switch(cue)
    {
        case Cue::Quiet: return 0;
        case Cue::Tap: case Cue::Foot: return 1;
        case Cue::Seat: case Cue::Lock: case Cue::Plug: case Cue::Relay:
        case Cue::Stamp: case Cue::Brake: case Cue::Carton: return 3;
        case Cue::Reject: case Cue::Unlock: case Cue::Credit: return 4;
        default: return 2;
    }
}

// A completed action can interrupt a lighter click, never queue behind it.
constexpr bool allow(Cue previous,Cue next,double elapsed,bool busy)
{
    if(next==Cue::Quiet) return false;
    if(previous==Cue::Quiet) return true;
    if(previous==next)
        return !busy && elapsed>=(next==Cue::Reject?.26:next==Cue::Tap?.095:.065);
    if(priority(next)>priority(previous)) return true;
    return !busy && elapsed>=(next==Cue::Tap?.095:.035);
}

// Keep only discrete values for one tick. No copying the house, orders or timeline.
struct Frame
{
    explicit Frame(const Game& g):
        stage(g.stage),step(g.step),upgrade(g.upgrade.phase),serviceLinks(g.upgrade.links),
        boxes(g.boxes),piece(g.rig.cursor),joint(g.fastener),links(g.links),ports(g.seatedPorts),
        bench(g.bench.phase),die(g.bench.die),smart(g.smartPage),rung(int(g.rung)),
        deductions(g.deductions),driver(g.driver),turning(g.torque>0.),compressing(g.bench.pressure>0.),
        ladder(g.holdingLadder),set(g.ladderSet),stone(g.holdingStone),ac(g.ac.seated()),
        failed(g.ac.failed || g.wrongReading),editing(g.editing),items(g.cfg.items),
        site(g.cfg.site),unit(g.cfg.unit),panel(g.cfg.panel),count(g.cfg.count),city(g.cfg.city),
        home(g.cfg.homeStyle),studio(g.houseEdit.active),page(g.houseEdit.page),floor(g.houseEdit.floor),
        selected(g.selected),wiring(g.wiring),meterId(g.cfg.meterId),phone(g.phone),policy(g.meter.policy),
        groups(g.farm.groups),cabinets(g.farm.cabinets),containers(g.farm.containers),month(g.farm.month) {}
    Stage stage;
    Step step;
    UpgradePhase upgrade;
    int serviceLinks,boxes,piece,joint,links;
    unsigned ports;
    int bench,die,smart,rung,deductions;
    bool driver,turning,compressing,ladder,set,stone,ac,failed,editing;
    int items;
    Site site;
    int unit,panel,count,city,home;
    bool studio;
    int page,floor,selected;
    bool wiring;
    meterchoice::Id meterId;
    bool phone;
    Policy policy;
    int groups,cabinets,containers,month;
    bool settings=false,paused=false,radio=false,list=false,drag=false,life=false,running=false,dialog=false,volumeDrag=false;
    int front=0,app=0,track=0,speed=0,master=0,effects=0,quality=0,scale=0;
    int coins=0,tools=0;
    bool wallet=false,blocked=false;
    float notice=0.f;
    Cue placement=Cue::Quiet;
};

inline Cue transition(const Frame& a,const Frame& b)
{
    if(a.settings!=b.settings || a.paused!=b.paused || a.dialog!=b.dialog || a.list!=b.list ||
       a.radio!=b.radio || a.track!=b.track || a.quality!=b.quality || a.scale!=b.scale) return Cue::Tap;
    if(b.settings)
        return !b.volumeDrag && (a.volumeDrag || a.master!=b.master || a.effects!=b.effects) ? Cue::Tap : Cue::Quiet;
    if(a.paused || b.paused) return Cue::Quiet;
    if(b.tools & ~a.tools) return Cue::Unlock;
    if(b.coins>a.coins) return Cue::Credit;
    if(a.wallet && b.wallet && b.notice>a.notice) return Cue::Reject;
    if(b.placement!=a.placement && b.placement!=Cue::Quiet) return b.placement;
    if(a.front!=b.front || a.app!=b.app || (b.step==Step::Select && a.step!=Step::Select)) return Cue::Tap;
    if(a.stage!=b.stage)
    {
        if(b.stage==Stage::Delivery) return Cue::Stamp;
        if(b.stage==Stage::Unpack) return Cue::Brake;
        return Cue::Tap;
    }
    if(b.stage==Stage::Unpack) return b.boxes>a.boxes ? Cue::Carton : Cue::Quiet;
    if(a.editing!=b.editing || a.studio!=b.studio || a.page!=b.page || a.floor!=b.floor ||
       a.wiring!=b.wiring || a.selected!=b.selected || a.meterId!=b.meterId) return Cue::Tap;
    if(b.editing || b.step==Step::Select || b.stage!=Stage::Work)
    {
        if(a.drag && !b.drag && a.blocked) return Cue::Reject;
        if(a.items!=b.items || (a.drag && !b.drag)) return Cue::Seat;
        if(a.site!=b.site || a.unit!=b.unit || a.panel!=b.panel || a.count!=b.count ||
           a.city!=b.city || a.home!=b.home) return Cue::Tap;
        return Cue::Quiet;
    }
    if((!a.failed && b.failed) || (a.step==Step::Monitor && b.deductions>a.deductions)) return Cue::Reject;
    if((!a.ac && b.ac) || b.ports!=a.ports || b.links>a.links || b.serviceLinks>a.serviceLinks) return Cue::Plug;
    if(a.upgrade!=b.upgrade)
    {
        if(b.upgrade==UpgradePhase::Mail) return Cue::Stamp;
        if(a.upgrade==UpgradePhase::Delivery) return Cue::Brake;
        if(a.upgrade==UpgradePhase::Unpack) return Cue::Carton;
        if(a.upgrade==UpgradePhase::Isolate || b.upgrade==UpgradePhase::Done) return Cue::Relay;
        if(a.upgrade==UpgradePhase::Place) return Cue::Seat;
        if(a.upgrade==UpgradePhase::Remove) return Cue::Lift;
        return Cue::Tap;
    }
    if(b.bench!=a.bench)
    {
        switch(a.bench)
        {
            case CableBench::Cut: return Cue::Cut;
            case CableBench::Strip: return Cue::Strip;
            case CableBench::Crimp: return Cue::Lock;
            case CableBench::Housing: return Cue::Plug;
            case CableBench::Test: return Cue::Relay;
            default: return a.step==Step::Unit && a.bench==CableBench::Idle ? Cue::Seat : Cue::Tap;
        }
    }
    if(!a.compressing && b.compressing) return Cue::Ratchet;
    if(a.step!=b.step || a.joint!=b.joint || a.piece!=b.piece)
    {
        switch(a.step)
        {
            case Step::Bolts: case Step::Clamp: case Step::WallAnchor: case Step::Brace: return Cue::Lock;
            case Step::Receive: case Step::Call: return Cue::Lift;
            case Step::Check: case Step::Monitor: case Step::Manage: return Cue::Relay;
            case Step::Ladder: case Step::Climb: return Cue::Foot;
            case Step::Guard: case Step::Frame: return Cue::Tap;
            default: return Cue::Seat;
        }
    }
    if(!a.turning && b.turning) return b.step==Step::Bolts || b.step==Step::WallAnchor ? Cue::Drill : Cue::Ratchet;
    if((!a.ladder && b.ladder) || (!a.stone && b.stone)) return Cue::Lift;
    if((!a.set && b.set) || b.groups>a.groups || b.cabinets>a.cabinets || b.containers>a.containers) return Cue::Seat;
    if(b.step==Step::Climb && a.rung!=b.rung) return Cue::Foot;
    if(a.die!=b.die || a.smart!=b.smart || a.driver!=b.driver || a.month!=b.month || a.phone!=b.phone ||
       a.policy!=b.policy || a.life!=b.life || a.speed!=b.speed || a.running!=b.running) return Cue::Tap;
    return Cue::Quiet;
}
}
