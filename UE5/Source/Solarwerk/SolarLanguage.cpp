#include "SolarLanguage.h"
#include "SolarReadings.h"

#include <algorithm>
#include <array>
#include <unordered_map>
#include <vector>

namespace solartext
{
namespace
{
using Text=std::string_view;
using Row=const char*[count];
constexpr Row rows[]={
#if __has_include("SolarLexicon.inl")
#include "SolarLexicon.inl"
#endif
#include "SolarPlanningLexicon.inl"
#include "SolarAdvisorMathLexicon.inl"
#include "SolarAdvisorHints.inl"
#include "SolarJourneyLexicon.inl"
#include "SolarLibraryLexicon.inl"
#include "SolarCadLexicon.inl"
#include "SolarExportLexicon.inl"
#include "SolarGuideLexicon.inl"
#include "SolarSettingsLexicon.inl"
    {}
};

// Keep model tokens, mixed-case trademarks and measurement units intact
// even if a generic phrase (e.g. "Pro") occurs in a product description.
constexpr Text marks[]={"Mini Power","MINI POWER","MINI  POWER","New Power GmbH","Solarwerk","HUAWEI","Huawei",
    "SUN2000","LUNA2000","Anker","SOLIX","Solarbank","HMS-","HIT","Hoymiles","HiBattery","Zendure",
    "SolarFlow","EcoFlow","STREAM","NEP","BDM-","Jolywood","RENEPV","Ulica","AIKO","KSENG","LEVER",
    "SunEnergyXT","Tigo","Enphase","APsystems","Envertech","Growatt","Deye","SMA","Fronius","GoodWe",
    "Sungrow","Solplanet","Marstek","Shelly","EcoTracker","TSUN","SolaX","Jackery","KOSTAL","Solis",
    "Maxxisun","CONOW","Indevolt","EET","Solakon","priwatt","Avocado","HMT-","DTSU666",
    "Stäubli","NEUT","HomePower","LUNA","Lyra","Maxxicharge","SolMate","SolidFlex","PVHub","Smart Meter Gen 2",
    "Solarwerk/Saved","Config/SolarwerkPreferences.ini","NOTICES.txt","QUELLEN.txt","Yun Zhou",
    "Aschauer Straße 32","DE310927020","info@miniminipower.com"};
bool markIn(Text text,Text mark)
{
    const auto at=text.find(mark);
    if(at==Text::npos) return false;
    // In the wall-mount instruction "Anker" is a fastener. The inverter
    // brand and models such as Anker SOLIX remain literal everywhere else.
    if(mark=="Anker" && text.substr(at).starts_with("Anker setzen") &&
        text.find("Anker",at+mark.size())==Text::npos) return false;
    if(at && ((text[at-1]>='A' && text[at-1]<='Z') || (text[at-1]>='a' && text[at-1]<='z'))) return false;
    const auto after=at+mark.size();
    return after==text.size() || mark.back()=='-' || !((text[after]>='A' && text[after]<='Z') ||
        (text[after]>='a' && text[after]<='z'));
}
bool branded(Text source)
{
    for(auto brand:marks) if(markIn(source,brand)) return true;
    return false;
}
bool containsToken(Text result,Text token)
{
    const auto digit=[](char c){ return c>='0' && c<='9'; };
    const auto upper=[](char c){ return c>='A' && c<='Z'; };
    for(size_t at=result.find(token);at!=Text::npos;at=result.find(token,at+1))
    {
        const auto end=at+token.size();
        if(at && (digit(result[at-1]) || upper(result[at-1]))) continue;
        if(end<result.size() && (digit(result[end]) || upper(result[end]))) continue;
        // A shorter integer cannot stand in for part of a decimal or a model ID.
        if(at>=2 && (result[at-1]=='.' || result[at-1]==',') && digit(result[at-2])) continue;
        if(end+1<result.size() && (result[end]=='.' || result[end]==',') && digit(result[end+1])) continue;
        return true;
    }
    return false;
}
bool localizedNumber(Text token,Text result,int locale)
{
    // Apply the same formatting as the HUD to a complete number or date.
    // Never reformat product IDs, firmware revisions, or function keys.
    if(!locale || token.find_first_of(".,")==Text::npos ||
        token.find_first_not_of("0123456789.,")!=Text::npos) return false;
    const auto localized=readings(std::string(token),token,locale);
    if(containsToken(result,localized)) return true;
    // Catalogue typography also uses narrow and regular spaces for grouping.
    if(localized.find("\xC2\xA0")==Text::npos) return false;
    std::string spaced=localized;
    for(size_t i=spaced.find("\xC2\xA0");i!=Text::npos;i=spaced.find("\xC2\xA0",i+1))
        spaced.replace(i,2,locale==index("pl")?" ":"\xE2\x80\xAF");
    return containsToken(result,spaced);
}
bool intact(Text source,Text result,int locale=0)
{
    if(source==result) return true;
    if(source=="1. OG" && ((locale==index("en") && result=="First floor") ||
       (locale==index("uk") && result=="2-й поверх"))) return true;
    for(auto brand:marks)
        if(markIn(source,brand) && !markIn(result,brand)) return false;
    // Keep every original digit sequence, including model IDs, F-keys and
    // decimal amounts. Only the order of whole fields may change.
    for(size_t i=0;i<source.size();)
    {
        const auto digit=source.find_first_of("0123456789",i);
        if(digit==Text::npos) break;
        auto start=digit,end=digit+1;
        while(start && ((source[start-1]>='A' && source[start-1]<='Z') || source[start-1]=='-')) --start;
        if(start && start+1<digit && source[start]=='-' && source[start-1]>='a' && source[start-1]<='z')
            ++start; // Standard-G4-Pro can also be written as G4 Pro standard.
        while(end<source.size())
        {
            const char c=source[end];
            // German compounds attach translated nouns to a number or code
            // (3D-Ansicht, P1-Anschluss, 800-W-Limit). Preserve the full
            // hyphenated code where it really is a model, e.g. HMS-800-2WB.
            if(c=='-' && end+2<source.size())
            {
                const char a=source[end+1],b=source[end+2];
                const bool noun=a>='A' && a<='Z' && ((b>='a' && b<='z') || static_cast<unsigned char>(b)==0xc3);
                const bool unit=(a=='V' || a=='W') && b=='-' && start==digit;
                if((a>='a' && a<='z') || noun || unit) break;
            }
            if((c>='0' && c<='9') || (c>='A' && c<='Z') || c=='-'){ ++end;continue; }
            if((c=='.' || c==',') && end+1<source.size() && source[end+1]>='0' && source[end+1]<='9'){ ++end;continue; }
            break;
        }
        if(source.substr(end).starts_with("-Pro") && source.substr(start,end-start).find('-')!=Text::npos)
            end+=4; // e.g. BOS-G25-Pro
        const auto token=source.substr(start,end-start);
        const bool home=token=="1" && digit>=3 && source.substr(digit-3,3)=="Pos" &&
            result.find(locale==index("fr")?"Début":"Home")!=Text::npos;
        if(!home && !containsToken(result,token) && !localizedNumber(token,result,locale)) return false;
        i=end;
    }
    return true;
}
bool variant(Text word)
{
    for(Text name:{"Pro","PRO","Ultra","ONE","Orbit","Hybrid","Hub","Hyper","NEO","CCU","Gen","Smart","Meter","Insta"})
        if(word==name) return true;
    return false;
}
bool shortModel(Text input)
{
    // Abbreviated selector chips omit the manufacturer.
    for(Text name:{"Pro 4","500 PRO","2400 Pro","800 Pro 2","SXT 500","HIT + 10 kWh","MAP0"})
        if(input==name) return true;
    return false;
}
bool wordByte(char c)
{
    return (c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') ||
        c=='_' || c=='-' || static_cast<unsigned char>(c)>=128;
}
bool hasWords(Text value)
{
    for(char c:value) if((c>='a' && c<='z') || (c>='A' && c<='Z') || static_cast<unsigned char>(c)==0xc3) return true;
    return false;
}
bool measurement(Text value)
{
    const auto first=value.find_first_not_of(" 0123456789.,-+:/%€−");
    if(first==Text::npos) return true;
    const auto unit=value.substr(first);
    for(Text suffix:{"W","Wh","kW","kWh","kWp","Wp","VA","A","V","kg","mm","cm","m","s","min","h","Hz","FPS"})
        if(unit==suffix) return true;
    return false;
}
Text cell(const Row& row,int locale)
{
    return row[locale]?Text(row[locale]):Text();
}

// Parse only numbered placeholders. Braces in captured player data are never
// interpreted again during substitution. Unknown or dropped keys fail closed.
constexpr int slots=24;
using Values=std::array<Text,slots>;
int placeholder(Text text,size_t& pos)
{
    size_t i=pos;
    if(i>=text.size() || text[i++]!='{' || i>=text.size() || text[i]<'0' || text[i]>'9') return -1;
    int number=0;
    while(i<text.size() && text[i]>='0' && text[i]<='9')
    {
        number=10*number+(text[i++]-'0');
        if(number>=slots) return -1;
    }
    if(i>=text.size() || text[i]!='}') return -1;
    pos=i+1;
    return number;
}
struct Pattern
{
    const Row* row;
    std::vector<Text> parts;
    std::vector<int> keys;
    unsigned mask=0;
    size_t weight=0;
    Text anchor;
    explicit Pattern(const Row& source):row(&source)
    {
        const auto text=cell(source,0);
        auto literal=[&](Text part)
        {
            parts.push_back(part);
            weight+=part.size();
            const auto first=part.find_first_not_of(" \t·|/:%");
            if(first!=Text::npos && part.size()-first>anchor.size()) anchor=part.substr(first);
        };
        size_t start=0;
        for(size_t i=0;i<text.size();)
        {
            const auto before=i;
            const int key=placeholder(text,i);
            if(key<0){++i; continue;}
            literal(text.substr(start,before-start));
            keys.push_back(key);
            mask|=1u<<key;
            start=i;
        }
        literal(text.substr(start));
    }
    bool match(Text input,Values& values) const
    {
        if(input.size()<weight || !input.starts_with(parts.front()) || !input.ends_with(parts.back()) ||
            input.find(anchor)==Text::npos) return false;
        size_t start=parts.front().size();
        unsigned assigned=0;
        for(size_t i=0;i<keys.size();++i)
        {
            const auto delimiter=parts[i+1];
            const bool last=i+1==keys.size();
            if(!last && delimiter.empty()) return false;
            const auto end=last?input.size()-delimiter.size():input.find(delimiter,start);
            if(end==Text::npos || end<start) return false;
            const auto candidate=input.substr(start,end-start);
            // A length is one field, never the whole route caption. Languages
            // that put the verb first must keep it after the " · " separator.
            if(candidate.starts_with("· ")) return false;
            if(!i && parts.front().empty() && (delimiter.starts_with(" m ") || delimiter.starts_with(" cm ")) &&
               candidate.find(" · ")!=Text::npos) return false;
            const unsigned bit=1u<<keys[i];
            auto& field=values[keys[i]];
            if((assigned&bit) && field!=candidate) return false;
            field=candidate;
            assigned|=bit;
            start=end+delimiter.size();
        }
        return true;
    }
};

class Dictionary
{
    std::unordered_map<Text,const Row*> exact;
    // Index dynamic rows by up to three bytes from a fixed literal. A row
    // beginning with {0} is just as cheap to find as a fixed-prefix row.
    std::unordered_map<Text,std::vector<Pattern>> patterns;
    std::array<bool,4> lengths{};
    std::string fragments(Text input,int locale,int depth) const
    {
        // A composed label can contain a model, a number, a keyboard hint
        // and several independent captions. Never split inside a model.
        std::string result;
        for(size_t i=0;i<input.size();)
        {
            size_t end=input.size(),gap=0;
            for(Text sep:{" · "," / ","  "," | "," – ",": ","\n"})
            {
                const auto next=input.find(sep,i);
                if(next<end){end=next; gap=sep.size();}
            }
            auto part=input.substr(i,end-i);
            while(!part.empty() && part.front()==' '){result+=' '; part.remove_prefix(1);}
            if(gap || i) result+=render(part,locale,depth+1);
            else result+=words(part,locale);
            result+=input.substr(end,gap);
            i=end+gap;
        }
        return result;
    }
    std::string words(Text input,int locale) const
    {
        if(input.find('@')!=Text::npos || input.find("://")!=Text::npos ||
            input.find(".ini")!=Text::npos || input.find(".txt")!=Text::npos)
            return std::string(input);
        const bool product=branded(input);
        std::string result;
        for(size_t i=0;i<input.size();)
        {
            if(!wordByte(input[i])){result+=input[i++]; continue;}
            size_t end=i;
            while(end<input.size() && wordByte(input[end])) ++end;
            const auto word=input.substr(i,end-i);
            Text translation;
            if(word.size()>=3 && hasWords(word) && !measurement(word) && word!="MPPT" && word!="MC4" &&
                (!product || (!variant(word) && !branded(word))))
            {
                // Prefer a complete caption around a model over several
                // unrelated single-word translations.
                size_t probe=end;
                for(int n=0;n<6;++n)
                {
                    const auto candidate=input.substr(i,probe-i);
                    if(const auto found=exact.find(candidate);found!=exact.end())
                    {
                        const auto replacement=cell(*found->second,locale);
                        if(!replacement.empty() && intact(candidate,replacement,locale))
                        {
                            translation=replacement;
                            end=probe;
                        }
                    }
                    if(probe+1>=input.size() || input[probe]!=' ' || !wordByte(input[probe+1])) break;
                    const auto next=++probe;
                    while(probe<input.size() && wordByte(input[probe])) ++probe;
                    const auto token=input.substr(next,probe-next);
                    if(product && (branded(token) || variant(token))) break;
                }
            }
            result+=translation.empty()?word:translation;
            i=end;
        }
        return result;
    }
    std::string format(const Pattern& pattern,const Values& fields,int locale,int depth) const
    {
        const auto target=cell(*pattern.row,locale);
        std::string output;
        unsigned used=0;
        for(size_t i=0;i<target.size();)
        {
            if(target[i]!='{'){output+=target[i++]; continue;}
            const int field=placeholder(target,i);
            if(field<0 || !(pattern.mask&(1u<<field))) return {};
            used|=1u<<field;
            const auto value=fields[field];
            if(depth<2 && hasWords(value)) output+=render(value,locale,depth+1);
            else output+=value;
        }
        if(used!=pattern.mask) return {};
        return output;
    }
public:
    Dictionary(const Row* source,size_t size)
    {
        exact.reserve(size);
        for(size_t i=0;i<size;++i)
        {
            const auto key=cell(source[i],0);
            if(key.empty()) continue;
            if(key.find('{')==Text::npos) {exact.emplace(key,&source[i]);continue;}
            Pattern pattern(source[i]);
            if(!pattern.mask || !hasWords(pattern.anchor)) continue;
            const auto bucket=pattern.anchor.substr(0,3);
            lengths[bucket.size()]=true;
            patterns[bucket].push_back(std::move(pattern));
        }
    }
    std::string render(Text input,int locale,int depth=0) const
    {
        if(!locale || !valid(locale) || !hasWords(input) || measurement(input) || shortModel(input)) return std::string(input);
        if(const auto found=exact.find(input);found!=exact.end())
        {
            const auto output=cell(*found->second,locale);
            return std::string(!output.empty() && intact(input,output,locale)?output:input);
        }
        // The text catalogue normalizes white space. Original German strings
        // are left untouched when there is no corresponding translation.
        const auto original=input;
        std::string compact;
        if(input.find("  ")!=Text::npos || input.find_first_of("\t\n\r")!=Text::npos)
        {
            compact.reserve(input.size());
            for(char c:input)
            {
                if(c!=' ' && c!='\t' && c!='\n' && c!='\r') compact+=c;
                else if(!compact.empty() && compact.back()!=' ') compact+=' ';
            }
            if(!compact.empty() && compact.back()==' ') compact.pop_back();
            input=compact;
            if(const auto found=exact.find(input);found!=exact.end())
            {
                const auto output=cell(*found->second,locale);
                return std::string(!output.empty() && intact(original,output,locale)?output:original);
            }
        }
        const Pattern* best=nullptr;
        Values fields{};
        for(size_t n=1;n<lengths.size();++n) if(lengths[n])
        for(size_t i=0;i+n<=input.size();++i)
        {
            const auto candidates=patterns.find(input.substr(i,n));
            if(candidates==patterns.end()) continue;
            for(const auto& item:candidates->second)
            {
                if(best && best->weight>=item.weight) continue;
                Values values{};
                if(item.match(input,values))
                {
                    best=&item;
                    fields=values;
                }
            }
        }
        if(best)
        {
            auto output=format(*best,fields,locale,depth);
            if(!output.empty() && intact(input,output,locale)) return output;
        }
        // A device's MPPT detail may itself contain a connector reading,
        // a clipping percentage and a pending-data suffix.
        if(!depth || (depth==1 && original.find(" · ")!=Text::npos))
            return fragments(original,locale,depth);
        return words(original,locale);
    }
};
}

std::string translate(std::string_view text,int locale)
{
    if(!locale || !valid(locale)) return std::string(text);
    static const Dictionary lexicon(rows,sizeof(rows)/sizeof(rows[0]));
    return lexicon.render(text,locale);
}
}
