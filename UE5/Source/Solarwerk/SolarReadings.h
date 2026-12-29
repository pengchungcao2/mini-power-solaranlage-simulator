#pragma once
#include "SolarLanguage.h"

namespace solartext
{
// Only convert dates, prices and measured quantities. Saved values, technical
// product strings, free-form names and PDF data never go through this pass.
inline std::string readings(std::string label,std::string_view source,int language)
{
    using View=std::string_view;
    if(!valid(language) || !language || source.find_first_of("0123456789")==View::npos ||
       source.find("://")!=View::npos || source.find('@')!=View::npos) return label;
    const View lang=codes[language];
    const bool en=lang=="en", group=en || lang=="fr" || lang=="hu" || lang=="pl" || lang=="uk" || lang=="pt-PT";
    const bool calendar=en || lang=="es" || lang=="fr" || lang=="it" || lang=="pt-PT" || lang=="nl" || lang=="hu";
    if(!group && !calendar) return label;
    const auto digit=[](char c){return c>='0' && c<='9';};
    const auto alpha=[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z');};
    const View text=label;
    std::string out;
    size_t written=0;
    for(size_t i=0;i<text.size();)
    {
        if(!digit(text[i]) || (i && (alpha(text[i-1]) || digit(text[i-1]) || text[i-1]=='.' || text[i-1]==','))){++i;continue;}
        const size_t start=i;
        while(i<text.size() && digit(text[i])) ++i;
        if(calendar && i==start+2 && start+10<=text.size() && text[i]=='.' && text[i+3]=='.')
        {
            const auto part=text.substr(start,10);
            const auto d=part.substr(0,2),m=part.substr(3,2),y=part.substr(6,4);
            if(m>="01" && m<="12" && d>="01" && d<="31" && y>="1900" && y<="2199" &&
                digit(m[0]) && digit(m[1]) && y.find_first_not_of("0123456789")==View::npos &&
                (start+10==text.size() || !digit(text[start+10])) && source.find(part)!=View::npos)
            {
                out+=text.substr(written,start-written);
                if(lang=="hu"){out+=y;out+=". ";out+=m;out+=". ";out+=d;out+=".";}
                else {const char sep=lang=="nl"?'-':'/';out+=d;out+=sep;out+=m;out+=sep;out+=y;}
                written=i=start+10;continue;
            }
        }
        if(!group) continue;
        if(i-start<=3)
            while(i+4<=text.size() && text[i]=='.' && digit(text[i+1]) && digit(text[i+2]) && digit(text[i+3])) i+=4;
        if(i+1<text.size() && text[i]==',' && digit(text[i+1]))
            while(++i<text.size() && digit(text[i])){}
        const View number=text.substr(start,i-start);
        auto tail=text.substr(i);
        while(tail.starts_with(' '))tail.remove_prefix(1);
        const bool currency=tail.starts_with("€");
        const bool prefix=text.substr(0,start).ends_with("€");
        bool measured=currency || prefix || text==number || tail.starts_with('%') || tail.starts_with("°") ||
            tail.starts_with("×") || tail.starts_with("/ ");
        // MPPT shows actual/limit with a single trailing unit, e.g.
        // 81,00/60,00 V. Require the second value and unit to avoid model IDs.
        if(!measured && tail.size()>1 && tail.front()=='/' && digit(tail[1]))
        {
            const auto end=tail.find_first_not_of("0123456789.,",1);
            if(end!=View::npos)
            {
                const auto unit=tail.substr(end);
                measured=(unit.starts_with(" V") || unit.starts_with(" A") || unit.starts_with(" W")) &&
                         (unit.size()==2 || (!alpha(unit[2]) && !digit(unit[2])));
            }
        }
        if(!measured && en && source.find("Zyklen")!=View::npos)
            measured=tail.starts_with("cycles") || text.substr(0,start).ends_with("cycles ");
        if(!measured && number.find_first_of(".,")!=View::npos)
            for(View unit:{"kWh","MWh","Wh","kWp","Wp","kW","MW","W","mA","Ah","V","A","VA","kVA","kg","ct","EUR","km","cm","mm","m","h","min","s","Hz","FPS"})
                if(tail.starts_with(unit) && (unit.size()==tail.size() || (!alpha(tail[unit.size()]) && !digit(tail[unit.size()]))))
                {measured=true;break;}
        if(!measured || source.find(number)==View::npos)continue;
        out+=text.substr(written,start-written);
        if(currency && en)out+="€";
        for(char c:number)
            if(c=='.')out+=en?",":"\xC2\xA0";
            else out+=en && c==','?'.':c;
        if(currency)
        {
            if(!en)out+="\xC2\xA0€";
            i=text.size()-tail.size()+View("€").size();
        }
        written=i;
    }
    if(!written)return label;
    out+=text.substr(written);
    return out;
}
}
