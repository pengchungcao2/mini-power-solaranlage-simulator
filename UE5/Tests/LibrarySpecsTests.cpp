#include "../Source/Solarwerk/SolarLibrarySpecs.h"
#include <cassert>
#include <chrono>
#include <cstdio>

using namespace solar;

static bool contains(std::string_view key,std::string_view label,std::string_view text={})
{
    const int index=Selection::index(key);
    assert(index>=0);
    for(const auto& row:libraryspecs::rows(index))
        if(row.label==label && row.value.find(text)!=std::string::npos) return true;
    return false;
}

int main()
{
    using namespace libraryspecs;
    assert(rows(-1).empty() && rowCount(Selection::count())==0);
    const auto start=std::chrono::steady_clock::now();
    int total=0,estimates=0,longest=0;
    for(int i=0;i<Selection::count();++i)
    {
        const auto& card=rows(i);
        assert(&card==&rows(i) && int(card.size())==rowCount(i));
        if(card.size()<2) std::fprintf(stderr,"Incomplete card %s\n",Selection::key(i).c_str());
        assert(card.size()>=2);
        longest=std::max(longest,int(card.size()));
        const auto key=Selection::key(i);
        assert(contains(key,"Standby") || contains(key,"Nachtverbrauch") ||
               contains(key,labspecs::lines[44].label) || contains(key,labspecs::lines[45].label));
        for(const auto& row:card)
        {
            assert(row.label && *row.label && !row.value.empty());
            assert(row.value!="0 W" && row.value!="0 Wh" && row.value!="0 %" && row.value!="0 V");
            if(row.meanBasis>=2) assert(row.estimated && row.meanBasis<=3);
            if(row.value.find("(n=")!=std::string::npos) assert(row.meanBasis==2 || row.meanBasis==3);
            ++total;
            estimates+=row.estimated;
        }
    }
    const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start);
    std::printf("%d cards, %d rows, %d estimates, max %d rows, %lld ms cold\n",
        Selection::count(),total,estimates,longest,(long long)elapsed.count());
    assert(estimates>0);
    const auto label=[](int row){return labspecs::lines[row].label;};
    assert(contains("unit-31","Nachtverbrauch","< 50 mW"));
    assert(contains("unit-25","Nachtverbrauch","110 mW"));
    assert(contains("neo800mx","Nachtverbrauch","30 mW"));
    assert(contains("dock-0","Standby","Nicht separat erfasst") && contains("dock-2","Standby","Passiv"));
    assert(contains("unit-31",label(9),"400 W") && !contains("unit-31",label(12)));
    assert(contains("unit-1",label(9),"1600 W") && contains("unit-1","Netzlimit im Spiel","800 W"));
    assert(contains("unit-2",label(13),"10–100 %") && contains("unit-2",label(14),"5 %"));
    assert(contains("solmate3",label(14),"12 %") && !contains("sb1",label(14)));
    assert(contains("unit-2",label(12),"2688 Wh") && contains("unit-2","Zusatzakku","BP2700"));
    assert(contains("unit-2","Zusatzakku","BP5000") && !contains("unit-2","Zusatzakku","BP7000"));
    assert(contains("unit-5",label(1)) && !contains("unit-6",label(1)));
    assert(contains("unit-6",label(9),"2500 W") && contains("unit-6",label(16),"2000 W"));
    assert(contains("hb1920ac",label(16),"1000 W"));
    assert(!contains("pvhub1200",label(9)) && contains("pvhub1200","Verbindung"));
    assert(contains("sf2400ac4",label(12),"11520 Wh") && contains("sf2400ac4","Zusatzakku","AB3000X"));
    assert(!contains("sf2400ac4","Zusatzakku","AB3000L"));
    assert(contains("sf2400acplus","Zusatzakku","AB3000L") && !contains("sf2400acplus","Zusatzakku","AB3000X"));
    for(const auto key:{"sf3000mixacplus","sf4000mixacplus","sf2400ac","sbmaxac","streamac5000"})
        assert(!contains(key,label(0)) && !contains(key,label(17)) && contains(key,label(18)));
    assert(contains("streamac5000","Verbund","Gateway") && !contains("streamac5000","Verbund","Dock"));
    assert(contains("msa2","Zusatzakku","MS-A2") && contains("msa2","Erweiterte Kapazität","4480 Wh"));
    assert(contains("venusd","Zusatzakku","MST-E2.5ST-D") && contains("venusd","Erweiterte Kapazität","15360 Wh"));
    assert(contains("pack-10","Kompatibilität","VENUS D") && !contains("pack-10","Kompatibilität","MS-A2"));
    assert(contains("map-4",label(9),"12000 W") && contains("map-4","Erweiterte Kapazität","20700 Wh"));
    assert(contains("dock-0","Verbund","4 Pro + MAX") && !contains("dock-1","Verbund","4 Pro + MAX"));
    std::puts("PASS product library details");
}
