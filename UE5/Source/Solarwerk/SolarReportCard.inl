// A 4:5 image that can be shared as-is, with no tracking, scripts or
// network fetches. Only public branding and aggregate forecast data enter
// this drawing. In particular, never render a PDF page as the share image:
// that would disclose the user's location, plan, invoice and daily routine.
#ifdef _WIN32
#include "SolarReadings.h"
#if __has_include("Windows/WindowsHWrapper.h")
#include "Windows/WindowsHWrapper.h"
THIRD_PARTY_INCLUDES_START
// Include the SDK typedefs before Unreal maps INT, UINT and DWORD.
#include <intsafe.h>
#include "Windows/AllowWindowsPlatformTypes.h"
#else
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <objbase.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <wrl/client.h>
#if __has_include("Windows/WindowsHWrapper.h")
#include "Windows/HideWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_END
#endif
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"dwrite.lib")
#pragma comment(lib,"windowscodecs.lib")
#pragma comment(lib,"ole32.lib")

namespace solar::report
{
namespace
{
using Microsoft::WRL::ComPtr;
using Tint=std::uint32_t;

// All drawing takes place on a software bitmap on the export thread. This
// path also works without a render device, window or running Unreal world.
struct Canvas
{
    ComPtr<IWICImagingFactory> images;
    ComPtr<ID2D1Factory> drawing;
    ComPtr<IDWriteFactory> type;
    ComPtr<IWICBitmap> bitmap;
    ComPtr<ID2D1RenderTarget> surface;
    ComPtr<ID2D1SolidColorBrush> brush;
    bool good=true;

    bool begin(Tint panel)
    {
        if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(images.GetAddressOf()))) ||
           FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,drawing.GetAddressOf())) ||
           FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
                                      reinterpret_cast<IUnknown**>(type.GetAddressOf()))) ||
           FAILED(images->CreateBitmap(1080,1350,GUID_WICPixelFormat32bppPBGRA,WICBitmapCacheOnLoad,bitmap.GetAddressOf())) ||
           FAILED(drawing->CreateWicBitmapRenderTarget(bitmap.Get(),D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
               D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96.f,96.f),surface.GetAddressOf())) ||
           FAILED(surface->CreateSolidColorBrush(D2D1::ColorF(panel),brush.GetAddressOf()))) return false;
        surface->BeginDraw();
        surface->Clear(D2D1::ColorF(panel));
        surface->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        return true;
    }
    void box(float x,float y,float width,float height,Tint tint,float radius=0.f)
    {
        if(width<=0 || height<=0) return;
        const float r=std::min({radius,width*.5f,height*.5f});
        brush->SetColor(D2D1::ColorF(tint));
        const auto bounds=D2D1::RectF(x,y,x+width,y+height);
        if(r>0.f) surface->FillRoundedRectangle(D2D1::RoundedRect(bounds,r,r),brush.Get());
        else surface->FillRectangle(bounds,brush.Get());
    }
    void gauge(double share,const CardStyle& c)
    {
        const auto circle=D2D1::Ellipse(D2D1::Point2F(810,335),116,116);
        brush->SetColor(D2D1::ColorF(share>=1.?c.Gold:c.Sub));
        surface->DrawEllipse(circle,brush.Get(),24.f);
        if(share<=0. || share>=1.) return;
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> pen;
        if(FAILED(drawing->CreatePathGeometry(path.GetAddressOf())) || FAILED(path->Open(pen.GetAddressOf())))
        { good=false; return; }
        const double a=share*6.283185307179586;
        pen->BeginFigure(D2D1::Point2F(810,219),D2D1_FIGURE_BEGIN_HOLLOW);
        pen->AddArc(D2D1::ArcSegment(D2D1::Point2F(810+116*float(std::sin(a)),335-116*float(std::cos(a))),
                    D2D1::SizeF(116,116),0.f,D2D1_SWEEP_DIRECTION_CLOCKWISE,
                    share>.5?D2D1_ARC_SIZE_LARGE:D2D1_ARC_SIZE_SMALL));
        pen->EndFigure(D2D1_FIGURE_END_OPEN);
        if(FAILED(pen->Close())) { good=false; return; }
        brush->SetColor(D2D1::ColorF(c.Gold));
        surface->DrawGeometry(path.Get(),brush.Get(),24.f);
    }
    // Fit each locale by measuring the actual Unicode typeface. Coordinates
    // are the left and vertical centre of the text area, in output pixels.
    float label(float x,float mid,float width,const Text& input,float size,Tint tint,
                bool bold=false,DWRITE_TEXT_ALIGNMENT align=DWRITE_TEXT_ALIGNMENT_LEADING)
    {
        const int chars=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,input.data(),int(input.size()),nullptr,0);
        std::wstring word(std::size_t(chars),L'\0');
        ComPtr<IDWriteTextFormat> face;
        ComPtr<IDWriteTextLayout> line;
        DWRITE_TEXT_METRICS bounds{};
        if(!chars || !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,input.data(),int(input.size()),word.data(),chars) ||
           FAILED(type->CreateTextFormat(L"Segoe UI",nullptr,bold?DWRITE_FONT_WEIGHT_BOLD:DWRITE_FONT_WEIGHT_NORMAL,
               DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"",face.GetAddressOf())) ||
           FAILED(face->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP)) ||
           FAILED(face->SetTextAlignment(align)) ||
           FAILED(face->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER)) ||
           FAILED(type->CreateTextLayout(word.data(),chars,face.Get(),width,size*2.f,line.GetAddressOf())) ||
           FAILED(line->GetMetrics(&bounds))) { good=false; return 0.f; }
        if(bounds.width>width)
        {
            const DWRITE_TEXT_RANGE range{0,unsigned(chars)};
            if(FAILED(line->SetFontSize(size*(width-3.f)/bounds.width,range)) ||
               FAILED(line->GetMetrics(&bounds))) { good=false; return 0.f; }
        }
        brush->SetColor(D2D1::ColorF(tint));
        surface->DrawTextLayout(D2D1::Point2F(x,mid-size),line.Get(),brush.Get());
        return bounds.width;
    }
    void brand(const CardStyle& c)
    {
        const float miniWidth=label(64,68,155,"MINI",47,c.BrandInk,true);
        const float powerWidth=label(64+miniWidth,68,200,"POWER",47,c.BrandPower,true);
        if(c.logo.empty()) return;
        ComPtr<IWICBitmapDecoder> file;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICBitmapScaler> scaled;
        ComPtr<IWICBitmapSource> source;
        ComPtr<ID2D1Bitmap> mark;
        if(FAILED(images->CreateDecoderFromFilename(c.logo.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,file.GetAddressOf())) ||
           FAILED(file->GetFrame(0,frame.GetAddressOf())) ||
           FAILED(images->CreateBitmapScaler(scaled.GetAddressOf())) ||
           FAILED(scaled->Initialize(frame.Get(),137,62,WICBitmapInterpolationModeFant)) ||
           FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA,scaled.Get(),source.GetAddressOf())) ||
           FAILED(surface->CreateBitmapFromWicBitmap(source.Get(),nullptr,mark.GetAddressOf()))) return;
        const float x=106.f+miniWidth+powerWidth;
        surface->DrawBitmap(mark.Get(),D2D1::RectF(x,37,x+137,99));
    }

    // Encode into memory. The caller keeps exclusive creation and checks
    // the byte count for all three files in exactly one place.
    Text png()
    {
        ComPtr<IStream> stream;
        ComPtr<IWICBitmapEncoder> encoder;
        ComPtr<IWICBitmapFrameEncode> frame;
        ComPtr<IWICBitmapSource> source;
        auto format=GUID_WICPixelFormat32bppBGRA;
        STATSTG stat{};
        if(FAILED(surface->EndDraw()) || !good ||
           FAILED(CreateStreamOnHGlobal(nullptr,1,stream.GetAddressOf())) ||
           FAILED(images->CreateEncoder(GUID_ContainerFormatPng,nullptr,encoder.GetAddressOf())) ||
           FAILED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache)) ||
           FAILED(encoder->CreateNewFrame(frame.GetAddressOf(),nullptr)) ||
           FAILED(frame->Initialize(nullptr)) || FAILED(frame->SetSize(1080,1350)) ||
           FAILED(frame->SetPixelFormat(&format)) ||
           FAILED(WICConvertBitmapSource(format,bitmap.Get(),source.GetAddressOf())) ||
           FAILED(frame->WriteSource(source.Get(),nullptr)) || FAILED(frame->Commit()) || FAILED(encoder->Commit()) ||
           FAILED(stream->Stat(&stat,STATFLAG_NONAME)) || stat.cbSize.HighPart || !stat.cbSize.LowPart ||
           FAILED(stream->Seek({},STREAM_SEEK_SET,nullptr))) return {};
        Text result(stat.cbSize.LowPart,'\0');
        ULONG read=0;
        if(stream->Read(result.data(),stat.cbSize.LowPart,&read)!=S_OK || read!=stat.cbSize.LowPart) return {};
        return result;
    }
};

void paintCard(Canvas& page,const Book& book,const CardStyle& c,int language)
{
    auto local=[&](const char* de) { return solartext::translate(de,language); };
    auto number=[&](double value,int places,const char* unit="")
    {
        const auto source=num(value,places)+unit;
        return solartext::readings(source,source,language);
    };
    const auto& months=book.forecast.months;
    const auto& period=book.forecast.annual;
    const auto& year=period.energy;
    const double supplied=year.load-year.unmet;
    const double share=supplied>0.?std::clamp(year.used/supplied,0.,1.):0.;
    page.box(0,0,1080,136,c.Ink);
    page.brand(c);
    page.label(550,68,465,local("Simulation im Spiel"),31,c.Soft,false,DWRITE_TEXT_ALIGNMENT_TRAILING);

    page.box(38,174,1004,508,c.Ink,38);
    page.label(82,233,524,local("Ersparnis pro Jahr"),43,c.Snow,true);
    page.label(78,340,553,number(year.savings,2," €"),100,c.Mint,true);
    page.label(82,433,560,local("Ersparnis ohne Anschaffungskosten"),28,c.Soft);

    page.gauge(share,c);
    page.label(702,334,216,supplied>0.?number(100.*share,1)+" %":"—",51,c.Snow,true,DWRITE_TEXT_ALIGNMENT_CENTER);
    page.label(640,494,340,local("Autarkiegrad"),29,c.Snow,true,DWRITE_TEXT_ALIGNMENT_CENTER);
    page.box(82,531,916,2,c.Sub);

    auto metric=[&](float x,float width,const char* key,const Text& amount)
    {
        page.label(x,578,width,local(key),27,c.Soft);
        page.label(x,625,width,amount,39,c.Snow,true);
    };
    metric(82,243,"Module",number(book.b.householdWp()*.001,2)+" kWp");
    metric(350,322,"Speicherkapazität",number(book.b.totalStorage()*.001,3)+" kWh");
    Text duration="—";
    if(book.cost.missingCost)
        duration=local("Kosten offen");
    else if(book.cost.valid && book.cost.years>=0.)
        duration=solartext::translate(number(book.cost.years,1)+" Jahre",language);
    metric(709,289,"Amortisationszeit",duration);

    page.box(38,714,1004,474,c.Ink,38);
    page.label(82,772,410,local("Jahresprognose"),36,c.Snow,true);
    page.label(492,772,505,period.from.substr(0,10)+" – "+period.until.substr(0,10),29,c.Soft,false,DWRITE_TEXT_ALIGNMENT_TRAILING);
    auto legend=[&](float x,Tint swatch,const char* key,double kwh)
    {
        page.box(x,830,23,23,swatch,5);
        page.label(x+36,840,404,local(key)+"   "+number(kwh,1)+" kWh",29,c.Snow,true);
    };
    legend(83,c.Gold,"Solarertrag",year.pv);
    legend(551,c.Snow,"Selbst genutzt",year.used);

    // Independent bars: discharge can make consumption exceed generation
    // in the first or last partial month. Both series share one axis.
    double peak=0.;
    for(const auto& part:months) peak=std::max({peak,part.energy.pv,part.energy.used});
    const double step=std::pow(10.,std::max(0.,std::floor(std::log10(std::max(1.,peak)))-1.));
    const double top=std::max(step,std::ceil(peak/(step*2.))*step*2.);
    page.label(66,888,100,"kWh",22,c.Soft,false,DWRITE_TEXT_ALIGNMENT_TRAILING);
    for(int tick=0;tick<=2;++tick)
    {
        const float mid=1106.f-91.f*tick;
        page.label(50,mid,116,number(top*.5*tick,0),24,c.Soft,false,DWRITE_TEXT_ALIGNMENT_TRAILING);
        page.box(186,mid,812,2,c.Sub);
    }
    const float pitch=812.f/float(months.size());
    int index=0;
    for(const auto& part:months)
    {
        const float mid=186.f+(index++ + .5f)*pitch;
        const float pv=float(part.energy.pv/top*182.),own=float(part.energy.used/top*182.);
        page.box(mid-21,1106-pv,19,pv,c.Gold,4);
        page.box(mid+2,1106-own,19,own,c.Snow,4);
        page.label(mid-30,1142,60,part.title.substr(0,2),24,c.Soft,false,DWRITE_TEXT_ALIGNMENT_CENTER);
    }

    page.label(67,1246,942,local("Prognose mit heutigen Einstellungen"),29,c.Snow,true);
    page.label(67,1291,636,local("Erster und letzter Monat ggf. anteilig"),26,c.Soft);
    page.label(720,1291,295,"miniminipower.com",27,c.Mint,true,DWRITE_TEXT_ALIGNMENT_TRAILING);
}

Text shareCard(const Book& book,const CardStyle& style,int locale)
{
    if(book.forecast.months.empty()) return {};
    // The game thread may already use an STA. Leave its apartment intact.
    struct Apartment
    {
        const HRESULT opened=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        ~Apartment() { if(SUCCEEDED(opened)) CoUninitialize(); }
    } apartment;
    if(FAILED(apartment.opened) && apartment.opened!=RPC_E_CHANGED_MODE) return {};
    Canvas page;
    if(!page.begin(style.Panel)) return {};
    paintCard(page,book,style,locale);
    return page.png();
}
}
}
#else
namespace solar::report
{
namespace
{
Text shareCard(const Book&,const CardStyle&,int) { return {}; }
}
}
#endif
