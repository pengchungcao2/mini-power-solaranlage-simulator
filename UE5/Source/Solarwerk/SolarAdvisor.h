#pragma once
#include "SolarFront.h"
#include "SolarContract.h"
#include "SolarUsage.h"
#include "SolarUsageCsv.h"
#include "SolarRecommendation.h"
#include <atomic>
#include <memory>

// Volatile, like the configuration dialog. Neither customer measurements
// nor drafts are serialized with a house, quote or game preferences.
namespace solaradvice
{
using solarfront::Rect;
enum class Screen { Off, Mode, Usage, List, Edit, File, Busy, Results, Months };
constexpr Rect previous{94,688,164,54}, next{1046,688,300,54}, cancel{272,688,196,54},
    guided{94,330,450,62}, manual{94,535,450,56}, rate{1106,80,240,50},
    known{508,80,269,50}, estimate{790,80,303,50}, custom{1046,80,300,50},
    included{94,584,388,42}, append{494,584,181,42}, file{687,584,193,42},
    width{892,584,149,42}, up{994,601,166,45}, down{1176,601,170,45},
    more{736,688,292,54}, start{486,688,228,54}, undo{1053,584,124,42},
    pageLeft{1189,584,44,42}, pageRight{1302,584,44,42},
    alternate{273,688,199,54};
constexpr Rect field(int i,bool edit)
{
    return edit?Rect{94+(i%3)*426.f,225+(i/3)*130.f,398,96}:
        Rect{94+i*426.f,150,398,86};
}
constexpr Rect catalogCell(int i) {return {94+(i/5)*424.f,164+(i%5)*84.f,404,68};}
constexpr Rect entry(int i) {return {94,272+51.f*i,298,44};}
constexpr Rect toggle(int i) {return {1015,entry(i).y,92,44};}
constexpr Rect adjustBox(int i,int column)
{
    constexpr float x[]={402,532,705,878},w[]={120,163,163,127};
    return {x[column],entry(i).y,w[column],44};
}
constexpr Rect adjustButton(int i,int column,int direction)
{
    const auto r=adjustBox(i,column);
    return {direction<0?r.x:r.x+r.w-36,r.y,36,r.h};
}
constexpr Rect shortlistRow(int i) {return {94,264+76.f*i,1252,68};}
constexpr Rect filterBox(int i) {return {94+426.f*i,145,400,65};}
constexpr Rect rearOption{94,595,450,44};
inline bool rearSite(const solar::Build& b)
{
    return b.balcony() || b.site==solar::Site::Garden || b.site==solar::Site::Flat;
}
constexpr Rect resultPages{1082,80,264,46};
constexpr Rect resetFilters{736,636,242,42};
constexpr Rect mathOpen{508,78,196,46},mathCosts{806,78,248,46},mathEnergy{1069,78,277,46};
constexpr int rows=6,kinds=15;
struct Job
{
    std::atomic<bool> done{false},cancelled{false};
    std::atomic<int> progress{0};
    std::shared_ptr<const solar::usage::Timeline> loads;
    const solar::contract::Terms terms=solar::contract::applied;
    static constexpr int horizon=10;
    solar::recommend::Result result;
};
struct State
{
    Screen view=Screen::Off;
    int focus=-1,page=0,group=0,editing=-1,selection=-1;
    bool overview=false;
    int mathPage=0; // 1 invoice, 2 energy. Overlay retains the originating selection.
    int cursorPick=0,panelFilter=0,capacityFilter=-1,yearFilter=0;
    unsigned revision=0,powerRevision=0;
    bool rear=true;
    int market=-1;
    bool useCsv=false,byDevices=false,anotherTime=false,suggested=false;
    bool applied=false,thermal=solar::storagecycle::temperatureEnabled();
    FString digits;
    solar::usage::Schedule schedule;
    solar::usage::Entry draft;
    solar::usage::Result profile;
    solar::usagecsv::Result csv,preview;
    TSharedPtr<Job,ESPMode::ThreadSafe> pending;
    void change(Screen to)
    {
        // A one-minute year can take several seconds per search. Returning
        // to edit the inputs or restarting releases the old worker promptly.
        if(view==Screen::Busy && pending && to!=Screen::Results)
            pending->cancelled.store(true,std::memory_order_relaxed);
        applied=false;
        if(to==Screen::Usage && !suggested) { schedule.suggest(); suggested=true; }
        view=to; focus=-1; mathPage=0; digits.Reset();
    }
    bool canReturnToPicks(const solar::Build& home) const
    {
        if(view!=Screen::Off || !pending || selection<0 || selection>=int(pending->result.options.size())) return false;
        const auto& original=pending->result.options[selection].build;
        return original.city==home.city && original.localWeather==home.localWeather;
    }
    bool deviceTotal() const {return byDevices || schedule.annualKWh==0.;}
    void refresh() {profile=solar::usage::calculate(schedule,deviceTotal());}
    std::shared_ptr<const solar::usage::Timeline> planLoads(const solar::Build& b) const
    {
        if(!applied || !pending || b.park() || b.hasAuxiliary() || b.hasACStore() ||
           selection<0 || selection>=int(pending->result.options.size()) ||
           pending->result.options[selection].build.city!=b.city) return {};
        return pending->loads;
    }
    double demand() const {return useCsv?csv.totalKWh:profile.totalKWh;}
    double annualCost() const {return demand()*solar::contract::price()+solar::contract::fixedAnnual();}
    void source(bool devices)
    {
        byDevices=devices;
        change(Screen::Usage);
        if(!byDevices) focus=0;
        refresh();
    }
    void addDevice(int kind)
    {
        change(Screen::Edit);
        focus=0;
        // Reuse a quick row. Only the explicit extra time action creates
        // a second schedule for an appliance already shown in the list.
        editing=kind==solar::usage::customKind?-1:schedule.first(kind);
        anotherTime=false;
        draft=editing>=0?schedule.items[editing]:solar::usage::example(kind);
        draft.enabled=true;
    }
    void open(int)
    {
        change(Screen::Mode); focus=0;
        pending.Reset();
        clearFilters();
        refresh();
    }
    bool filtered() const {return capacityFilter!=-1 || panelFilter!=0 || yearFilter!=0;}
    void clearFilters()
    {
        panelFilter=0;
        capacityFilter=-1;
        yearFilter=0;
    }
    int entries() const {return int(schedule.items.size());}
    // Keep the original result and its stable indices. Changing a filter
    // only revisits quotes, never the meter readings.
    bool matches(const solar::recommend::Option& option) const
    {
        return solar::recommend::detail::matches(option,capacityFilter,panelFilter,yearFilter);
    }
    void filter()
    {
        auto& report=pending->result;
        solar::recommend::detail::shortlist(report,[this](const auto& option){return matches(option);});
        selection=report.best;
        cursorPick=0;
    }
    void cycleFilter(int fieldIndex,int by)
    {
        digits.Reset();
        if(fieldIndex==0)
        {
            // All, with storage, without storage, then exact available Wh.
            std::vector<int> available{-1,-2,0};
            for(const auto& row:pending->result.options)
                if(solar::recommend::detail::eligible(row) && row.build.storage()>0.)
                    available.push_back(int(std::lround(row.build.storage())));
            std::sort(available.begin()+3,available.end());
            available.erase(std::unique(available.begin(),available.end()),available.end());
            const int pos=int(std::find(available.begin(),available.end(),capacityFilter)-available.begin());
            const int count=int(available.size());
            capacityFilter=available[((pos+by)%count+count)%count];
        }
        else if(fieldIndex==1) panelFilter=((panelFilter+by)%5+5)%5;
        else
        {
            int longest=1;
            for(const auto& row:pending->result.options)
                if(solar::recommend::detail::eligible(row))
                    longest=std::max(longest,int(std::ceil(std::min(9999.,row.years))));
            const int count=longest+1;
            yearFilter=((yearFilter+by)%count+count)%count;
        }
        filter();
    }
    void showPicks()
    {
        overview=true;
        change(Screen::Results);
    }
    void turnPage(int by)
    {
        auto& report=pending->result;
        report.showPage(report.page+by);
        focus=-1;
        cursorPick=0;
        selection=report.picks[0];
    }
    int rankOf(int index) const
    {
        const auto& ranked=pending->result.ranked;
        const auto found=std::find(ranked.begin(),ranked.end(),index);
        return found==ranked.end()?-1:int(found-ranked.begin());
    }
    void choosePick(int index)
    {
        if(index<0 || index>=pending->result.pickCount) return;
        cursorPick=index;
        selection=pending->result.picks[index];
        overview=false;
        change(Screen::Results);
    }
    void chooseRank(int index)
    {
        auto& report=pending->result;
        if(index<0 || index>=int(report.ranked.size())) return;
        report.showPage(index/int(report.picks.size()));
        choosePick(index%int(report.picks.size()));
    }
    int alternative() const
    {
        if(view!=Screen::Results || !pending || selection<0) return -1;
        const auto& choices=pending->result.options;
        const auto& chosen=choices[selection].build;
        if(chosen.unit!=2 && chosen.unit!=4) return -1;
        for(int i=0;i<int(choices.size());++i)
        {
            const auto& other=choices[i].build;
            if(other.unit==6-chosen.unit && other.count==chosen.count && other.panel==chosen.panel) return i;
        }
        return -1;
    }
    bool ready() const {return useCsv?csv.valid:profile.valid;}
    int amount(int i) const
    {
        if(view!=Screen::Edit) return i==0?int(schedule.annualKWh):int(schedule.nightW);
        const int fields[]={draft.watts,draft.quantity,draft.days,draft.begin,draft.end};
        return fields[i];
    }
    // Time digits are HHMM. Preserve bad minutes as an invalid field
    // instead of rolling 18:75 forward to 19:15.
    void assign(int i,int value)
    {
        if(view==Screen::Edit)
        {
            int* fields[]={&draft.watts,&draft.quantity,&draft.days,&draft.begin,&draft.end};
            *fields[i]=value;
            return;
        }
        if(i==0) schedule.annualKWh=value;
        else schedule.nightW=value;
        refresh();
    }
    bool legal(int i) const
    {
        const int x=amount(i);
        if(view!=Screen::Edit) return x>=0;
        constexpr int limits[]={100000,99,7,1439,1440};
        return x>=(i<3?1:0) && x<=limits[i] && (i<3 || draft.begin!=draft.end);
    }
    void step(int by)
    {
        const bool edit=view==Screen::Edit;
        const int inc=edit?(focus>=3?15:focus?1:10):focus==1?10:100;
        const int upper[]={100000,99,7,1439,1440};
        const int limit=edit?upper[focus]:99999;
        const int before=amount(focus);
        const int after=FMath::Clamp(before+by*inc,int(edit&&focus<3),limit);
        if(before!=after) assign(focus,after);
        digits.Reset();
    }
    void input(int n)
    {
        const bool edit=view==Screen::Edit,time=edit && focus>=3;
        if(n<0)
        {
            if(digits.IsEmpty())
            {
                const int v=FMath::Max(0,amount(focus));
                digits=FString::FromInt(time?v/60*100+v%60:v);
            }
            digits.LeftChopInline(1);
        }
        else
        {
            const int length=time?4:edit?(focus==0?6:focus==1?2:1):5;
            if(digits.Len()>=length) return;
            digits.AppendChar(TCHAR('0'+n));
        }
        int v=FCString::Atoi(*digits);
        if(time) v=(v%100<60)?v/100*60+v%100:-1;
        assign(focus,v);
    }
    void begin(const solar::Build& house,std::uint64_t enabledUnits);
    bool poll();
    void readFile(const FString& path);
    void browse();
};
inline State ui;
}
