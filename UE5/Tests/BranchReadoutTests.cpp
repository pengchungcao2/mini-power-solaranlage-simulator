#include "../Source/Solarwerk/SolarBranchReadout.h"
#include <cassert>
#include <cstdio>

namespace
{
void project(int count,int unit)
{
    using namespace solar;
    Game g;
    auto& b=g.cfg;
    b.assignJob(int(Site::Tile));
    b.panel=0;
    b.count=count;
    b.unit=unit;
    b.configureStations();
    g.plan(true);
    b.optimize(false);
    g.receipt=quote(b,baseBudget);
    assert(g.receipt.valid() && g.receipt.schedule.runs==4);
    int extra=0;
    for(int i=0;i<count;++i)
        if(b.branchCount(g.leadPort(i))>1 && b.route(i).cm>Build::suppliedBranchCm)++extra;
    const int pairs=solarbranch::connectors(g.receipt);
    assert(pairs==2*(4+extra));
    if(count==4)assert(pairs==8);
    g.stage=Stage::Work;g.step=Step::Link;g.editing=false;
    g.index=b.count;
    g.links=0;
    for(int i=0;i<count;++i){
        assert(g.chooseLead(i));
        assert(solarbranch::routingModule(g)==(count>4?i+1:count));
        assert(g.branchView()==(b.branchCount(g.leadPort(i))>1));
    }
    g.links=b.count;
    assert(!g.branchView());
    std::printf("unit=%d modules=%d runs=4 extensions=%d pairs=%d\n",unit,count,extra,pairs);
}
void tags()
{
    // Recorded 1280 × 720 frame 510, scaled to 1440 × 810. The three
    // single-row junctions fall almost exactly under their module labels.
    using Tags=solarbranch::WireTags;
    constexpr float scale=1440.f/1280.f;
    const Tags::Point junctions[]={{721,479},{823,479},{928,479},{665,443}};
    for(int first=0;first<4;++first){
        Tags layout;
        for(int i=0;i<10;++i) layout.add((651.f+i*34.8f)*scale,477.f*scale);
        layout.add(654.f*scale,417.f*scale);
        layout.add(688.f*scale,417.f*scale);
        layout.add(740.f*scale,704.f*scale);
        for(int k=0;k<4;++k){
            const auto p=junctions[(first+k)%4];
            Tags::Point label{};
            assert(layout.place({p.x*scale,p.y*scale},label));
            for(int j=0;j<layout.count-1;++j){
                const auto q=layout.taken[j];
                assert(std::abs(label.x-q.x)>=39.f || std::abs(label.y-q.y)>=38.f);
            }
        }
        assert(layout.count==17);
    }
    std::puts("frame 510: four selections, all Y tags clear of module labels");
}
}

int main()
{
    tags();
    for(int unit:{2,4,16})for(int count:{4,5,8,9,12})
        if(unit!=2 || count<=8)project(count,unit);
    // A saved invoice can reflect earlier pricing and a different cutting
    // schedule. Its paid quantities, including split line items, win.
    solar::Order old;
    old.schedule.runs=12;
    assert(solarbranch::connectors(old)==0);
    old.add(3,solar::Supply::Connector,8,279);
    old.add(3,solar::Supply::YBranch,4,1490,3);
    old.add(3,solar::Supply::Connector,12,279);
    assert(solarbranch::connectors(old)==20);
    std::puts("old invoice and missing connector rows OK");
}
