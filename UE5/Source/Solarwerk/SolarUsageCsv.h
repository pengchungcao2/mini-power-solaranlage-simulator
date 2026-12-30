#pragma once

// Local, interval-start household energy exports. No system time zone, file
// access, persistent settings or locale-dependent conversions are involved.
#include <array>
#include <chrono>
#include <string>
#include <string_view>
#include <vector>

namespace solar::usagecsv
{
struct Result
{
    bool valid=false;
    std::vector<double> hourlyWh; // 365 local days x 24 model slots
    const char* error="";
    double totalKWh=0.;          // model total without leap day
    int year=0;
    int errorLine=0,intervalMinutes=0,sampleCount=0;
    double measuredKWh=0.,leapDayKWh=0.;
    std::vector<double> quarterWh; // measured timeline, including leap day
    std::vector<double> chronologicalWh; // consecutive hours, without leap day
    bool fixedClock=false;        // historic 24-hour Web template
};

namespace detail
{
using View=std::string_view;
using Cells=std::array<View,256>;
constexpr View trim(View v)
{
    while(!v.empty() && (v.front()==' ' || v.front()=='\t')) v.remove_prefix(1);
    while(!v.empty() && (v.back()==' ' || v.back()=='\t' || v.back()=='\r')) v.remove_suffix(1);
    return v;
}

// One physical row per record. Keep quoted fields (and their delimiters)
// together, even for columns we do not use. Malformed quotes fail closed.
inline int split(View row,char sep,Cells& cells)
{
    int n=0;
    for(;;)
    {
        if(n==int(cells.size())) return 0;
        size_t pos=0;
        if(row.starts_with('"'))
        {
            for(;;)
            {
                pos=row.find('"',pos+1);
                if(pos==View::npos) return 0;
                if(pos+1==row.size() || row[pos+1]!='"') break;
                ++pos;
            }
            cells[n++]=trim(row.substr(1,pos-1));
            ++pos;
            while(pos<row.size() && row[pos]==' ') ++pos;
            if(pos<row.size() && row[pos]!=sep) return 0;
        }
        else
        {
            pos=row.find(sep);
            if(pos==View::npos) pos=row.size();
            const auto part=row.substr(0,pos);
            if(part.find('"')!=View::npos) return 0;
            cells[n++]=trim(part);
        }
        if(pos==row.size()) return n;
        row.remove_prefix(pos+1);
    }
}

inline std::string key(View value)
{
    std::string name;
    for(char c:value)
    {
        if(c=='_' || c=='-' || c==' ' || c=='(' || c==')' || c=='[' || c==']') continue;
        name+=c>='A' && c<='Z'?char(c+32):c;
    }
    return name;
}

inline bool household(View name)
{
    // Exact channel names only. A substring match would accept grid import,
    // cumulative meter indexes, export, PV or unrelated appliance readings.
    return name=="haushaltsverbrauch" || name=="hausverbrauch" || name=="haushaltslast" ||
           name=="haushaltsgesamtverbrauch" || name=="gesamtverbrauchhaushalt" ||
           name=="householdconsumption" || name=="householdload" || name=="homeconsumption" ||
           name=="家庭用电" || name=="家庭总用电";
}

inline bool quantity(View cell,double& value)
{
    if(cell.empty() || cell.size()>24) return false;
    double scale=1.;
    value=0.;
    for(size_t i=0;i<cell.size();++i)
    {
        const char c=cell[i];
        if((c=='.' || c==',') && scale==1. && i && i+1<cell.size()) { scale=10.; continue; }
        if(c<'0' || c>'9') return false;
        if(scale==1.) value=value*10.+(c-'0');
        else { value+=(c-'0')/scale; scale*=10.; }
    }
    return true;
}

inline int digits(View v,size_t start,int length)
{
    int value=0;
    if(start+length>v.size()) return -1;
    for(int i=0;i<length;++i)
    {
        const char c=v[start+i];
        if(c<'0' || c>'9') return -1;
        value=value*10+c-'0';
    }
    return value;
}

// EU Directive 2000/84/EC, arts. 2–3. The hour changes at 01:00 UTC
// on the last Sundays of March and October. A plain Web series instead
// has exactly 24 local slots per day, with neither jump nor repetition.
struct Stamp { int absolute=0,civil=0,yr=0; bool fixed=false; };
inline bool timestamp(View v,bool legacy,bool utcColumn,Stamp& stamp)
{
    using namespace std::chrono;
    if(v.size()<16 || (v[10]!='T' && v[10]!=' ') || v[13]!=':') return false;
    const bool iso=v[4]=='-' && v[7]=='-';
    if(!iso && (v[2]!='.' || v[5]!='.')) return false;
    const int yy=digits(v,iso?0:6,4),mm=digits(v,iso?5:3,2),dd=digits(v,iso?8:0,2);
    const int hh=digits(v,11,2),mi=digits(v,14,2);
    if(yy<2001 || yy>2099 || mm<1 || dd<1 || hh<0 || hh>23 || mi<0 || mi>59) return false;
    const auto date=year{yy}/month{unsigned(mm)}/day{unsigned(dd)};
    if(!date.ok()) return false;
    v.remove_prefix(16);
    if(v.starts_with(":00"))
    {
        v.remove_prefix(3);
        if(v.starts_with(".000")) v.remove_prefix(4);
    }
    v=trim(v);
    stamp.fixed=v.empty() && legacy;
    int offset=0;
    if(stamp.fixed) offset=60;
    else if(v=="Z" || v=="+00:00" || v=="+0000" || (utcColumn && v.empty())) offset=0;
    else if(!utcColumn && (v=="+01:00" || v=="+0100")) offset=60;
    else if(!utcColumn && (v=="+02:00" || v=="+0200")) offset=120;
    else return false;
    const auto minute=[](sys_days d) { return int(d.time_since_epoch().count())*1440; };
    stamp.absolute=minute(sys_days(date))+hh*60+mi-offset;
    const int spring=minute(year{yy}/March/Sunday[last])+60;
    const int autumn=minute(year{yy}/October/Sunday[last])+60;
    const int zone=!stamp.fixed && stamp.absolute>=spring && stamp.absolute<autumn?120:60;
    if(offset && offset!=zone) return false;
    const int local=stamp.absolute+zone;
    stamp.yr=yy+int(local>=minute(year{yy+1}/January/1));
    stamp.civil=local-minute(year{stamp.yr}/January/1);
    return stamp.yr>=2002;
}
}

inline Result parse(std::string_view bytes)
{
    using namespace detail;
    constexpr auto format="CSV-Format oder Spaltenzahl prüfen";
    constexpr auto channel="Gesamten Haushaltsverbrauch je Intervall in Wh oder kWh wählen";
    constexpr auto badTime="Intervallbeginn mit UTC-Versatz prüfen";
    constexpr auto badValue="Verbrauch je Intervall fehlt oder ist ungültig";
    constexpr auto fullYear="Vollständiges Kalenderjahr ab Januar erforderlich";
    constexpr auto gap="Messlücke oder falscher Zeitabstand";
    int line=0;
    auto fail=[&](const char* reason)
    {
        Result rejected;
        rejected.error=reason;
        rejected.errorLine=line;
        return rejected;
    };
    if(bytes.size()>32*1024*1024 || bytes.find('\0')!=View::npos) return fail(format);
    if(bytes.starts_with("\xEF\xBB\xBF")) bytes.remove_prefix(3);
    auto nextLine=[&]()
    {
        ++line;
        const auto stop=bytes.find('\n');
        auto row=bytes.substr(0,stop);
        bytes.remove_prefix(stop==View::npos?bytes.size():stop+1);
        if(row.ends_with('\r')) row.remove_suffix(1);
        return row;
    };
    const auto header=nextLine();
    const char sep=header.find(';')!=View::npos?';':header.find('\t')!=View::npos?'\t':',';
    Cells fields;
    const int count=split(header,sep,fields);
    if(count<2) return fail(format);
    const bool legacy=count==2 && key(fields[0])=="zeit" &&
        (key(fields[1])=="verbrauchkwh" || key(fields[1])=="verbrauchwh");
    int timeColumn=-1,loadColumn=-1;
    bool utcColumn=false;
    double factor=1.;
    for(int col=0;col<count;++col)
    {
        const auto name=key(fields[col]);
        const bool utc=name=="timestamputc" || name=="zeitutc" || name=="datetimeutc";
        if(utc || name=="zeit" || name=="zeitstempel" || name=="timestamp" || name=="datetime" ||
           name=="intervallbeginn" || name=="intervalstart" || name=="德国当地时间含时区")
        {
            if(timeColumn!=-1) return fail(badTime);
            timeColumn=col;
            utcColumn=utc;
        }
        else if(name.ends_with("wh"))
        {
            const bool kilo=name.ends_with("kwh");
            if(!legacy && !household(View(name).substr(0,name.size()-(kilo?3:2)))) continue;
            if(loadColumn!=-1) return fail(channel);
            loadColumn=col;
            factor=kilo?1000.:1.;
        }
    }
    if(loadColumn<0) return fail(channel);
    if(timeColumn<0) return fail(badTime);

    struct Point { int minuteOfYear; double wh; };
    std::vector<Point> data;
    Result result;
    int previous=0;
    bool rising=true;
    while(!bytes.empty())
    {
        const auto row=nextLine();
        if(row.empty()) continue;
        if(split(row,sep,fields)!=count) return fail(format);
        Stamp point;
        if(!timestamp(fields[timeColumn],legacy,utcColumn,point)) return fail(badTime);
        if(data.empty())
        {
            if(point.civil!=0) return fail(fullYear);
            result.year=point.yr;
            result.fixedClock=point.fixed;
        }
        else
        {
            if(point.yr!=result.year) return fail(fullYear);
            if(point.fixed!=result.fixedClock) return fail(badTime);
            const int delta=point.absolute-previous;
            if(delta<=0) return fail("Messzeit doppelt oder Reihenfolge falsch");
            if(data.size()==1)
            {
                if(delta!=5 && delta!=15 && delta!=30 && delta!=60)
                    return fail("Nur 5, 15, 30 oder 60 Minuten pro Intervall");
                result.intervalMinutes=delta;
            }
            if(delta!=result.intervalMinutes) return fail(gap);
        }
        double amount=0.;
        if(!quantity(fields[loadColumn],amount)) return fail(badValue);
        amount*=factor;
        if(!data.empty() && data.back().wh>amount) rising=false;
        data.push_back({point.civil,amount});
        previous=point.absolute;
    }
    const bool leap=std::chrono::year{result.year}.is_leap();
    const int span=(leap?366:365)*1440;
    result.sampleCount=int(data.size());
    if(result.sampleCount*result.intervalMinutes!=span) return fail(fullYear);
    if(rising && data.back().wh>data.front().wh) return fail("Nur Intervallwerte, keine Zählerstände");

    result.hourlyWh.assign(8760,0.);
    result.chronologicalWh.assign(8760,0.);
    result.quarterWh.assign(span/15,0.);
    int elapsed=0;
    for(const auto& p:data)
    {
        // Same 250 kWh per quarter-hour sanity limit as lab-profiles.js.
        if(p.wh>250000.*result.intervalMinutes/15.) { line=elapsed/result.intervalMinutes+2; return fail(badValue); }
        const int parts=result.intervalMinutes<15?1:result.intervalMinutes/15;
        for(int k=0;k<parts;++k) result.quarterWh[elapsed/15+k]+=p.wh/parts;
        const bool feb29=leap && p.minuteOfYear/1440==59;
        const int omit=leap && p.minuteOfYear/1440>59?24:0;
        if(feb29) result.leapDayKWh+=p.wh/1000.;
        else
        {
            // A 23-hour day has no 02:00 slot; on a 25-hour day both 02:00
            // intervals contribute to the same slot. Preserve both separately
            // for chronological price replay as well as the raw quarter series.
            result.hourlyWh[p.minuteOfYear/60-omit]+=p.wh;
            result.chronologicalWh[elapsed/60-omit]+=p.wh;
        }
        elapsed+=result.intervalMinutes;
    }
    for(double wh:result.hourlyWh) result.totalKWh+=wh/1000.;
    result.measuredKWh=result.totalKWh+result.leapDayKWh;
    result.valid=true;
    return result;
}
}
