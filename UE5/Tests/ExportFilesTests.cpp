#include "../Source/Solarwerk/SolarExportFiles.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace
{
using namespace solar::report::output;
struct Disk
{
    bool fail=false,corrupt=false;
    int writes=0,reads=0;
    std::array<std::string,3> data;
    Result save(const solar::report::Files& files)
    {
        return publish(files,[&](Part kind,const std::string& bytes){
            auto& target=data[static_cast<size_t>(kind)];
            if(fail || !target.empty()) return false;
            ++writes;
            target=bytes;
            if(corrupt) target[1]='?';
            return true;
        },[&](Part kind)->std::string_view{
            ++reads;
            return data[static_cast<size_t>(kind)];
        });
    }
};
}

int main()
{
    const solar::report::Files all{"%PDF-1.4\n%%EOF\n","period,from_local\r\n","\x89PNG\r\n\x1a\n"};
    Disk disk;
    assert(disk.save({})==Result::Empty);
    assert(disk.save({"%PDF-1.4\n",all.csv,all.png})==Result::Malformed);
    assert(disk.writes==0 && disk.reads==0);
    disk.fail=true;
    assert(disk.save(all)==Result::Failed && disk.writes==0 && disk.reads==0);
    disk.fail=false;
    disk.corrupt=true;
    assert(disk.save(all)==Result::Failed && disk.writes==1 && disk.reads==1);
    // The old file-size check missed damage to the first byte after the %.
    assert(disk.data[0].size()==all.pdf.size() && disk.data[0]!=all.pdf);
    Disk good;
    assert(good.save(all)==Result::Saved && good.writes==3 && good.reads==3);
    assert(good.save(all)==Result::Failed && good.writes==3 && good.reads==3);
    for(const bool missingTable:{true,false})
    {
        Disk partial;
        auto two=all;
        (missingTable?two.csv:two.png).clear();
        assert(partial.save(two)==Result::Partial && partial.writes==2 && partial.reads==2);
        assert(partial.data[0]==all.pdf && partial.data[missingTable?2:1]==(missingTable?all.png:all.csv));
    }
    std::puts("Export verification OK: empty, truncated, denied, same-size corruption, complete, collision, missing CSV or PNG.");
}
