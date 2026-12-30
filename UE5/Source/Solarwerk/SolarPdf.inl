#pragma once
#include <algorithm>
#include <charconv>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>
#include "SolarLanguage.h"

// A4 vector pages. Only the two built-in PDF Helvetica faces are needed.
// Inputs are the game's fixed German strings, with no external assets,
// scripting, remote fonts or platform print dialog.
namespace solar::report::paper
{
using Text=std::string;
// Language of the report being written on this thread, 0 is German. The two
// built-in faces carry WinAnsi only: German, English, Danish, Spanish,
// French, Italian, Dutch and Portuguese print in their own language.
// Hungarian, Polish, Romanian and Ukrainian need letters outside WinAnsi and
// an embedded font, so those reports are written in English.
inline thread_local int tongue=0;
inline int printable(int locale)
{
    if(!solartext::valid(locale)) return 0;
    const std::string_view code=solartext::codes[locale];
    return code=="hu" || code=="pl" || code=="ro" || code=="uk"?solartext::index("en"):locale;
}
struct Tongue
{
    explicit Tongue(int locale):before(tongue) { tongue=printable(locale); }
    ~Tongue() { tongue=before; }
    Tongue(const Tongue&)=delete;
    Tongue& operator=(const Tongue&)=delete;
private:
    int before;
};
// Every label passes here before it is measured and encoded, so fitting
// works on the words that are printed. German stays as written.
inline Text spoken(const Text& label) { return tongue?solartext::translate(label,tongue):label; }
// Typographic marks of the translations that WinAnsi has above 127.
inline unsigned winAnsi(unsigned c)
{
    switch(c)
    {
        case 0x2018: return 145; case 0x2019: return 146; case 0x201c: return 147; case 0x201d: return 148;
        case 0x201e: return 132; case 0x2013: return 150; case 0x2014: return 151; case 0x2026: return 133;
        case 0x2022: return 149; case 0x0152: return 140; case 0x0153: return 156; case 0x2030: return 137;
        default: return '-';
    }
}
constexpr const char* ink="0.055 0.165 0.196";
constexpr const char* slate="0.29 0.38 0.41";
constexpr const char* green="0.018 0.415 0.331";
constexpr const char* mint="0.65 0.94 0.829";
constexpr const char* fog="0.947 0.968 0.965";
constexpr const char* edge="0.822 0.875 0.873";
constexpr const char* gold="1 0.777 0.314";
constexpr const char* white="1 1 1";

inline Text decimal(double value,int places=2)
{
    char buffer[96];
    const auto end=std::to_chars(buffer,buffer+sizeof(buffer),value,std::chars_format::fixed,places);
    return end.ec==std::errc()?Text(buffer,end.ptr):Text("0");
}
inline Text num(double value,int precision=2)
{
    if(!std::isfinite(value)) return "k. A.";
    auto s=decimal(value,precision);
    auto point=s.find('.');
    if(point==Text::npos) point=s.size();
    else s[point]=',';
    const auto sign=s[0]=='-'?1u:0u;
    while(point>3+sign) { point-=3; s.insert(point,1,'.'); }
    return s;
}
inline Text pad(int n,int width=2)
{
    auto s=std::to_string(n);
    return Text(std::max(0,width-int(s.size())),'0')+s;
}
// Convert and escape in one pass. Sum advance widths in thousandths of
// an em so numbers align on the right, even with German separators.
inline Text literal(std::string_view input,bool bold,double& em)
{
    constexpr int widths[2][95]={
        {278,278,355,556,556,889,667,191,333,333,389,584,278,333,278,278,
         556,556,556,556,556,556,556,556,556,556,278,278,584,584,584,556,
         1015,667,667,722,722,667,611,778,722,278,500,667,556,833,722,778,
         667,778,722,667,611,722,667,944,667,667,611,278,278,278,469,556,
         333,556,556,500,556,556,278,556,556,222,222,500,222,833,556,556,
         556,556,333,500,278,556,500,722,500,500,500,334,260,334,584},
        {278,333,474,556,556,889,722,238,333,333,389,584,278,333,278,278,
         556,556,556,556,556,556,556,556,556,556,333,333,584,584,584,611,
         975,722,722,722,722,667,611,778,722,278,556,722,611,833,722,778,
         667,778,722,667,611,722,667,944,667,667,611,333,278,333,584,556,
         333,556,611,556,611,556,333,611,611,278,278,556,278,889,611,611,
         611,611,389,556,333,611,556,778,556,556,500,389,280,389,584}};
    Text result;
    int units=0;
    for(std::size_t i=0;i<input.size();++i)
    {
        unsigned c=static_cast<unsigned char>(input[i]);
        if(c>=192)
        {
            int rest=c<224?1:2;
            c&=rest==1?31u:15u;
            while(rest-- && i+1<input.size())
                c=(c<<6)|(static_cast<unsigned char>(input[++i])&63u);
        }
        if(c==0x20ac) c=128;
        if(c>255) c=tongue?winAnsi(c):unsigned('-');
        if(c<32) c=' ';
        if(c=='\\' || c=='(' || c==')') result+='\\';
        result+=static_cast<char>(c);
        if(c<127) units+=widths[int(bold)][c-32];
        else if(c==183) units+=278;
        else if(c==176) units+=400;
        else if(c==215) units+=584;
        else if(c==178) units+=333;
        else if(c==196 || c==214 || c==220) units+=778;
        else if(c==145 || c==146) units+=bold?278:222;
        else if(c==147 || c==148 || c==132) units+=bold?500:333;
        else if(c==151 || c==133 || c==140 || c==137) units+=1000;
        else if(c==156) units+=944;
        else if(c==149) units+=350;
        else units+=bold && c!=128?611:556;
    }
    em=units*.001;
    return result;
}
struct Page
{
    Text code;
    void box(double x,double y,double w,double h,const char* tint)
    {
        if(w<=0. || h<=0.) return;
        code+=Text(tint)+" rg "+decimal(x)+" "+decimal(842.-y-h)+" "+decimal(w)+" "+decimal(h)+" re f\n";
    }
    void text(double x,double baseline,const Text& label,double pt,double width,
              const char* color=ink,bool bold=false,bool right=false)
    {
        if(label.empty()) return;
        double em=0.;
        const auto escaped=literal(spoken(label),bold,em);
        if(em<=0.) return;
        const double size=std::min(pt,width/em);
        if(right) x-=em*size;
        code+="BT /"+Text(bold?"B":"R")+" "+decimal(size)+" Tf "+color+" rg "+
              decimal(x)+" "+decimal(842.-baseline)+" Td ("+escaped+") Tj ET\n";
    }
    void amount(double right,double baseline,const Text& value,double width=88,
                const char* color=ink,bool bold=false,double pt=10.)
    {
        text(right,baseline,value,pt,width,color,bold,true);
    }
    void line(double y){ box(38,y,519,.65,edge); }
    void stroke(double x,double y,double x2,double y2,double width,const char* color)
    {
        code+=Text(color)+" RG "+decimal(width)+" w "+decimal(x)+" "+decimal(842.-y)+
            " m "+decimal(x2)+" "+decimal(842.-y2)+" l S\n";
    }
    void caption(double x,double y,const Text& value,double size,const char* color,bool vertical=false)
    {
        double em=0.;
        const auto label=literal(spoken(value),true,em);
        const double half=.5*size*em;
        if(vertical) y+=half;
        else x-=half;
        code+="BT /B "+decimal(size)+" Tf "+color+" rg "+(vertical?"0 1 -1 0 ":"1 0 0 1 ")+
            decimal(x)+" "+decimal(842.-y)+" Tm ("+label+") Tj ET\n";
    }
};
// A 12,000-byte UTF-8 budget also fits the importer’s 12,000 UTF-16 code
// units and 65,536 Base64 characters. Never send a partial list as a cart.
inline Text quoteBody(Text rows,std::string_view cart)
{
    constexpr std::size_t limit=12000;
    constexpr std::string_view omitted="Weitere Positionen siehe PDF.\nMPBLOCK1|TRUNCATED\n";
    if(rows.size()+cart.size()<=limit) return rows.append(cart);
    const auto end=rows.rfind('\n',limit-omitted.size()-1);
    rows.resize(end==Text::npos?0:end+1);
    return rows.append(omitted);
}
// The optional material list is plain UTF-8, independent of the WinAnsi
// text drawn on the page. Store it as a single inert ASCII comment.
inline Text quoteComment(std::string_view input)
{
    constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    Text result="%MPQUOTE1:";
    result.reserve(result.size()+4*((input.size()+2)/3)+1);
    for(std::size_t i=0;i<input.size();i+=3)
    {
        const auto first=static_cast<unsigned char>(input[i]);
        const auto second=i+1<input.size()?static_cast<unsigned char>(input[i+1]):0;
        const auto third=i+2<input.size()?static_cast<unsigned char>(input[i+2]):0;
        result+=alphabet[first>>2];
        result+=alphabet[((first&3)<<4)|(second>>4)];
        result+=i+1<input.size()?alphabet[((second&15)<<2)|(third>>6)]:'=';
        result+=i+2<input.size()?alphabet[third&63]:'=';
    }
    return result+'\n';
}
inline Text assemble(std::vector<Page>& pages,std::string_view materials={})
{
    Text data="%PDF-1.4\n%\xe2\xe3\xcf\xd3\n";
    if(!materials.empty()) data+=quoteComment(materials);
    std::vector<std::size_t> offsets;
    const auto n=int(pages.size());
    auto add=[&](const Text& object)
    {
        offsets.push_back(data.size());
        data+=std::to_string(offsets.size())+" 0 obj\n"+object+"\nendobj\n";
    };
    add(tongue?"<< /Type /Catalog /Pages 2 0 R /Lang ("+Text(solartext::codes[tongue])+") >>":
        Text("<< /Type /Catalog /Pages 2 0 R /Lang (de-DE) >>"));
    Text kids;
    for(int i=0;i<n;++i) kids+=std::to_string(6+2*i)+" 0 R ";
    add("<< /Type /Pages /Count "+std::to_string(n)+" /Kids ["+kids+"] >>");
    add("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>");
    add("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold /Encoding /WinAnsiEncoding >>");
    add(!materials.empty()?"<< /Title (Materialliste - Simulation) /Creator (Solarwerk) >>":
        "<< /Title (Anlagenbericht) /Author (Mini Power) /Creator (Solarwerk) >>");
    for(int i=0;i<n;++i)
    {
        auto& p=pages[i];
        p.line(792);
        p.text(38,811,"SOLARWERK    /    Simulation im Spiel",9,350,slate);
        p.amount(557,811,pad(i+1)+"   /   "+pad(n),80,green,true,9);
        add("<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Resources << /Font << /R 3 0 R /B 4 0 R >> >> /Contents "+
            std::to_string(7+2*i)+" 0 R >>");
        add("<< /Length "+std::to_string(p.code.size())+" >>\nstream\n"+p.code+"endstream");
    }
    const auto xref=data.size();
    const auto total=std::to_string(offsets.size()+1);
    data+="xref\n0 "+total+"\n0000000000 65535 f \n";
    for(auto offset:offsets) data+=pad(int(offset),10)+" 00000 n \n";
    data+="trailer\n<< /Size "+total+" /Root 1 0 R /Info 5 0 R >>\nstartxref\n"+std::to_string(xref)+"\n%%EOF\n";
    return data;
}
}
