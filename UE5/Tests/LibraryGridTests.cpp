#include "../Source/Solarwerk/SolarLibraryGrid.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace solarlibrary;

std::string normalBrand(int id)
{
    std::string text(brand(id));
    for(auto& c:text) if(c>='a' && c<='z') c=char(c-'a'+'A');
    return text;
}

void checkOrder(const Catalogue& items,int group)
{
    const View grid(first(group),items);
    bool chosen=true;
    std::string previous;
    std::set<int> seen;
    for(int pos=grid.begin;pos<grid.end;++pos)
    {
        const int id=grid.id(pos);
        assert(seen.insert(id).second);
        const bool current=items.has(id);
        if(current!=chosen)
        {
            assert(chosen && !current);
            chosen=false;
            previous.clear();
        }
        const auto label=normalBrand(id);
        assert(!label.empty() && previous<=label);
        previous=label;
    }
}

void firstPage()
{
    static_assert(columns==4 && perPage==12);
    Catalogue items;
    solar::Career plain;
    const View front(0,items);
    assert(front.group==0 && front.page==0 && front.pages==8 && front.offset==0);
    assert(front.id(-1)==-1 && front.id(front.end)==-1);
    const int expected[]={2,4,16,0,1,5,6,31,25,24,3,23};
    for(int i=0;i<perPage;++i)
    {
        assert(Catalogue::unit(front.id(i))==expected[i] && items.has(front.id(i)));
        assert(View(i,items).move(1,0)==i+4);
        assert(View(i+4,items).move(-1,0)==i);
        assert(View(i,items).move(0,1)==i+1);
        assert(View(i+1,items).move(0,-1)==i);
    }
    assert(front.move(-1,0)==0 && front.move(0,-1)==0);
    assert(front.turn(1)==12 && front.turn(-1)==84);
    const View last(front.turn(-1),items);
    assert(last.end==88 && last.turn(1)==0 && last.id(88)==-1);
    assert(last.move(1,0)==87);
    assert(brand(Catalogue::index("unit-17"))==brand(Catalogue::index("unit-31")));
    assert(brand(Catalogue::index("streamac5000x2"))==brand(Catalogue::index("dock-1")));
    for(auto key:{"streammicro","unit-17","pack-7","sf2400ac2","streamac5000x2","dock-1","unit-2"})
    {
        assert(items.toggle(Catalogue::index(key),plain));
        const auto original=items.keys;
        for(int g=0;g<=selectedGroup;++g) checkOrder(items,g);
        assert(original==items.keys);
    }
    assert(!items.has(Catalogue::index("unit-2")));
    const View selected(first(selectedGroup),items);
    assert(selected.end-selected.begin==17 && selected.pages==2);
}
void allPages()
{
    Catalogue items;
    solar::Career plain,all;
    all.tools=(1<<solar::Career::brandPass)|(1<<solar::Career::hallPass);
    items.restore({},plain);
    std::set<int> seen;
    constexpr int sizes[]={88,37,14,11,26};
    static_assert(selectedGroup==int(std::size(sizes)));
    for(int g=1;g<selectedGroup;++g)
    {
        int position=first(g);
        const auto initial=items;
        const int pages=View(position,initial).pages;
        for(int p=0;p<pages;++p)
        {
            const View grid(position,initial);
            assert(grid.end-grid.begin==sizes[g]);
            assert(grid.group==g && grid.page==p && grid.offset==position);
            for(int cell=0;cell<perPage;++cell)
            {
                const int id=grid.id(position+cell);
                if(position+cell>=grid.end) { assert(id==-1); continue; }
                assert(visualGroup(id)==g && seen.insert(id).second);
                if(g==2 || g==3) assert(!items.toggle(id,plain) && !items.has(id));
                if(g==4) assert(Catalogue::group(id)==(Catalogue::lab(id)>=0?0:3));
                assert(items.toggle(id,g==2 || g==3?all:plain) && items.has(id));
            }
            position=grid.turn(1);
        }
        assert(position==first(g));
    }
    assert(seen.size()==88 && items.keys.size()==seen.size());
    const int start=first(selectedGroup),count=Catalogue::count();
    const View selected(start,items);
    assert(selected.group==selectedGroup && selected.pages==(count+perPage-1)/perPage);
    for(int i=0;i<count;++i) assert(selected.id(start+i)==order()[i]);
    assert(selected.turn(-1)==start+(selected.pages-1)*perPage && selected.turn(1)==start+perPage);
    int cursor=start+count-1;
    for(int n=count;n>0;--n)
    {
        const View tail(cursor,items);
        assert(tail.cursor==start+n-1 && tail.pages==(n+perPage-1)/perPage);
        assert(tail.page==tail.pages-1 && tail.turn(1)==start);
        assert(tail.id(tail.end)==-1 && tail.id(tail.cursor)==order()[n-1]);
        cursor=tail.cursor;
        assert(items.toggle(tail.id(cursor),all));
    }
    const View empty(cursor,items);
    assert(items.keys.empty() && empty.group==selectedGroup && empty.pages==1 && empty.page==0);
    assert(empty.cursor==start && empty.offset==start && empty.id(start)==-1);
    assert(empty.turn(1)==start && empty.turn(-1)==start && empty.move(1,0)==start && empty.move(0,-1)==start);
    assert(!items.toggle(empty.id(start),all) && items.keys.empty());
}
}

int main()
{
    firstPage();
    allPages();
    std::puts("PASS 12 defaults, four columns, 37/14/11/26 groups, locks, 88 selections down to empty");
}
