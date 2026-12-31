#pragma once

// Application preference, deliberately independent of household saves.
namespace solarintro
{
enum class Page : int
{
    None=-1, Welcome, Goal, Stages, Choice, LibraryTip,
    Location, Furniture, Search, Filters, Live, Upgrade, Compare, Shade, Panel, Appliances,
    // Append only. Existing GuideTips bits must keep their meaning.
    Equipment, Layout, Phone, Savings, Car, Service, Usage, Tariff, StartLive, Count
};
enum class Mode : int { New, Guided, Expert };
static constexpr int tips=int(Page::Count)-int(Page::Location);
static constexpr int mask=(1<<tips)-1;
struct Progress
{
    Mode mode=Mode::New;
    int seen=0;
    bool operator==(const Progress&) const=default;
    static Progress restore(int value,int bits)
    {
        if(value!=int(Mode::Guided) && value!=int(Mode::Expert)) return {};
        return {Mode(value),bits<0?0:bits&mask};
    }
};
struct Guide
{
    Progress saved;
    Page page=Page::None;
    bool expertFocus=false, replay=false;
    int point=0;
    bool open() const { return page!=Page::None; }
    bool tour() const { return open() && page<=Page::LibraryTip; }
    void start(bool again=false)
    {
        if(again || saved.mode==Mode::New)
        {
            replay=again;
            page=Page::Welcome;
            expertFocus=again && saved.mode==Mode::Expert;
        }
    }
    void back()
    {
        if(page==Page::LibraryTip) page=Page::None;
        else if(tour() && page>Page::Welcome) page=Page(int(page)-1);
        else if(page==Page::Welcome && replay) page=Page::None;
    }
    void next()
    {
        if(page==Page::LibraryTip) page=Page::None;
        else if(tour() && page<Page::Choice) page=Page(int(page)+1);
    }
    // Only the first guided visit gets a read-only illustration. A tour
    // must not open the editor, alter a selection or interrupt a replay.
    void choose(bool isExpert)
    {
        const bool tip=page==Page::Choice && saved.mode==Mode::New && !replay && !isExpert;
        saved={isExpert?Mode::Expert:Mode::Guided,0};
        page=tip?Page::LibraryTip:Page::None;
    }
    static int bit(Page p)
    {
        return p>=Page::Location && p<Page::Count?1<<(int(p)-int(Page::Location)):0;
    }
    static Page scoreTopic(bool freePlay,bool career,bool park,bool scoreVisible)
    {
        return freePlay && !career && !park && scoreVisible?Page::StartLive:Page::None;
    }
    bool show(Page topic)
    {
        if(open() || saved.mode!=Mode::Guided || !bit(topic) || (saved.seen&bit(topic))) return false;
        page=topic;
        point=0;
        return true;
    }
    void dismiss(bool silence=false)
    {
        if(!bit(page)) return;
        saved.seen|=bit(page);
        if(silence) saved.mode=Mode::Expert;
        page=Page::None;
    }
    // On the comparison screen a change in B or C is a rehearsal. Keep
    // the annual result hint visible until the user actually opens it.
    bool trialInput(bool paired,bool choices,bool change,bool navigate)
    {
        if(page!=Page::Compare || paired) return false;
        if(navigate) dismiss();
        else if(choices && change) point=1;
        else return false;
        return true;
    }
    // "To end" only completes the selected interval. Never label a
    // month or a multi-period trial as an annual result.
    static bool oneYear(int days,int intervals) { return days==365 && intervals==1; }
    bool yearStep(bool choices,bool selectYear,bool fullYear)
    {
        if(page!=Page::Compare) return false;
        const int periodIndex=int(choices);
        point=periodIndex+(selectYear?1:fullYear?2:0);
        return selectYear || fullYear;
    }
};
// In the same 1440x810 coordinates as the HUD after docking. The target
// stays uncovered, including on narrow letterboxed and ultrawide screens.
struct Area
{
    float x=0,y=0,w=0,h=0;
    bool hit(float u,float v) const { return u>=x && u<x+w && v>=y && v<y+h; }
    float mid() const { return y+h*.5f; }
    float center() const { return x+w*.5f; }
};
struct Stop { Area target; int text=0; bool actionable=true; };
struct Path
{
    Stop stops[12]{};
    int count=0;
    // Both the title (place manually) and the plus (place directly in
    // the cutaway) are active parts of a single catalogue row.
    template<class Row> static Stop furnitureItem(Row row)
    {
        return {{row.x,row.y,row.w,row.h},2,true};
    }
    Area sheet(int index) const
    {
        const auto& a=stops[index].target;
        constexpr float width=466,height=215,gap=32;
        const auto fit=[](float v,float hi){ return v<16?16:v>hi?hi:v; };
        // Leave the other controls and the live shadow readout in the
        // top toolbar visible when moving between adjacent explanations.
        if(a.y<180 && a.h<90 && a.center()>=32 && a.center()<=1408)
            return {fit(a.center()-width*.5f,1440-width-16),fit(a.y+a.h+gap,810-height-16),width,height};
        const float y=fit(a.mid()-height*.5f,810-height-16);
        if(a.x+a.w+gap+width<=1424) return {a.x+a.w+gap,y,width,height};
        if(a.x-gap-width>=16) return {a.x-gap-width,y,width,height};
        return {fit(a.center()-width*.5f,1440-width-16),
            a.y>405?a.y-height-gap:a.y+a.h+gap,width,height};
    }
    static Area next(Area a){ return {a.x+a.w-174,a.y+a.h-58,154,42}; }
    static Area back(Area a){ return {a.x+20,a.y+a.h-58,92,42}; }
    static Area close(Area a){ return {a.x+a.w-57,a.y+11,40,40}; }
    static Area mute(Area a){ return {a.x+123,a.y+a.h-58,156,42}; }
};
}
