#pragma once

#include "SolarTestBench.h"

namespace solartestui
{
// The editor owns a draft, never the active Life or a mutable save. The EV is
// the last model row but remains at the top of every page in the editor.
struct Schedule
{
    using Load=solar::TestBench::Load;
    static constexpr int pageSize=9;
    std::vector<Load> rows;
    int page=0;
    bool open() const { return !rows.empty(); }
    int pages() const { return std::max(1,(int(rows.size())-1+pageSize-1)/pageSize); }
    int index(int line) const
    {
        const int car=int(rows.size())-1;
        if(!line) return car;
        const int i=page*pageSize+line-1;
        return line>0 && line<=pageSize && i<car?i:-1;
    }
    bool blocked(int i) const { return rows[i].wallbox && rows.back().enabled(); }
    void show(const solar::TestBench& test,bool original=false)
    {
        page=0;
        rows.clear();
        for(int i=0;i<test.loadCount();++i)
            rows.push_back(original?test.originalLoadAt(i):test.loadAt(i));
    }
    void close() { rows.clear(); page=0; }
    void turn(int delta) { page=std::clamp(page+delta,0,pages()-1); }
    void mode(int line,int value)
    {
        const int i=index(line);
        if(i>=0 && !blocked(i)) rows[i].mode=std::clamp(value,-1,1);
    }
    static int minutes(const Load& row,int field)
    {
        if(field==0) return row.start;
        if(field==1) return row.mode==1?row.start:row.end;
        return row.mode==1?1440:row.duration();
    }
    void adjust(int line,int field,int delta)
    {
        const int i=index(line);
        if(i<0 || blocked(i)) return;
        auto& row=rows[i];
        // Edit the displayed all-day window, not a hidden old end time.
        row.end=minutes(row,1);
        row.mode=0;
        if(field==0) row.start=(row.start+1440+delta)%1440;
        else if(field==1) row.end=(row.end+1440+delta)%1440;
        else row.end=(row.start+std::clamp(row.duration()+delta,1,1440))%1440;
    }
};
}
