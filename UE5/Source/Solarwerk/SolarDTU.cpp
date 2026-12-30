#include "SolarDTU.h"
#include "Async/Async.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformFile.h"
#include "Misc/DateTime.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <commdlg.h>
#include <winhttp.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
constexpr int MaxBody=512*1024;
FString DecodeSnapshot(const TArray<uint8>& Bytes)
{
    if(Bytes.IsEmpty() || Bytes.Num()>MaxBody || Bytes.Contains(0)) return {};
    const int Skip=Bytes.Num()>=3 && Bytes[0]==0xef && Bytes[1]==0xbb && Bytes[2]==0xbf?3:0;
    FUTF8ToTCHAR View(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()+Skip),Bytes.Num()-Skip);
    return FString(View.Length(),View.Get());
}
#if PLATFORM_WINDOWS
struct FRequestHandle
{
    HINTERNET H;
    ~FRequestHandle() { if(H) ::WinHttpCloseHandle(H); }
};
// Only an explicit GET to a numeric RFC1918 address on the standard port.
// No proxy, redirects, Windows identity, persisted credentials or cookies.
FString FetchSnapshot(const FString& Address)
{
    if(!FSolarDTU::Allowed(Address)) return {};
    FRequestHandle Client{::WinHttpOpen(L"Solarwerk",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0)};
    if(!Client.H || !::WinHttpSetTimeouts(Client.H,1500,2500,2500,3000)) return {};
    FRequestHandle Server{::WinHttpConnect(Client.H,*Address,INTERNET_DEFAULT_HTTP_PORT,0)};
    if(!Server.H) return {};
    FRequestHandle Request{::WinHttpOpenRequest(Server.H,L"GET",L"/api/livedata/status",nullptr,
        WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_REFRESH)};
    DWORD Block=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    if(!Request.H || !::WinHttpSetOption(Request.H,WINHTTP_OPTION_DISABLE_FEATURE,&Block,sizeof(Block)) ||
       !::WinHttpSendRequest(Request.H,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0) ||
       !::WinHttpReceiveResponse(Request.H,nullptr)) return {};
    DWORD Status=0,Size=sizeof(Status);
    if(!::WinHttpQueryHeaders(Request.H,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,&Status,&Size,WINHTTP_NO_HEADER_INDEX) || Status!=200) return {};
    TArray<uint8> Bytes;
    uint8 BlockData[8192];
    const double End=FPlatformTime::Seconds()+5.;
    while(FPlatformTime::Seconds()<End)
    {
        DWORD N=0;
        if(!::WinHttpReadData(Request.H,BlockData,sizeof(BlockData),&N)) return {};
        if(!N) return DecodeSnapshot(Bytes);
        if(int(N)>MaxBody-Bytes.Num()) return {};
        Bytes.Append(BlockData,int(N));
    }
    return {};
}
#endif
}
bool FSolarDTU::Allowed(const FString& Address)
{
    if(Address.Len()<7 || Address.Len()>15) return false;
    TArray<FString> Part;
    if(Address.ParseIntoArray(Part,TEXT("."),false)!=4) return false;
    int Octet[4]{};
    for(int I=0;I<4;++I)
    {
        const auto& S=Part[I];
        if(S.IsEmpty() || S.Len()>3 || (S.Len()>1 && S[0]=='0')) return false;
        for(TCHAR C:S)
        {
            if(C<'0' || C>'9') return false;
            Octet[I]=Octet[I]*10+(C-'0');
        }
        if(Octet[I]>255) return false;
    }
    return Octet[3]>0 && Octet[3]<255 && (Octet[0]==10 || (Octet[0]==192 && Octet[1]==168) ||
        (Octet[0]==172 && Octet[1]>=16 && Octet[1]<=31));
}

// OpenDTU WebApi_ws_live.cpp. AC power is W, the daily counter is Wh.
// The enabled total is unsafe for a live comparison if any contributor is stale.
FSolarDTU::FSample FSolarDTU::Parse(const FString& Body)
{
    FSample Sample;
    Sample.State=EState::Format;
    if(Body.IsEmpty() || Body.Len()>MaxBody) return Sample;
    int Depth=0;
    bool InString=false,Escaped=false;
    for(TCHAR C:Body)
    {
        if(Escaped) { Escaped=false; continue; }
        if(InString && C=='\\') { Escaped=true; continue; }
        if(C=='"') InString=!InString;
        if(InString) continue;
        if((C=='{' || C=='[') && ++Depth>32) return Sample;
        if((C=='}' || C==']') && --Depth<0) return Sample;
    }
    TSharedPtr<FJsonObject> Root;
    const auto Reader=TJsonReaderFactory<>::Create(Body);
    const TSharedPtr<FJsonObject>* Total=nullptr;
    const TArray<TSharedPtr<FJsonValue>>* Devices=nullptr;
    if(Depth || InString || !FJsonSerializer::Deserialize(Reader,Root) || !Root ||
       !Root->TryGetObjectField(TEXT("total"),Total) || !Total || !Total->IsValid() ||
       !Root->TryGetArrayField(TEXT("inverters"),Devices) || !Devices || Devices->Num()>256) return Sample;
    auto ReadValue=[&](const TCHAR* Field,const TCHAR* Unit,double& Value)
    {
        const TSharedPtr<FJsonObject>* Obj=nullptr;
        FString Symbol;
        return (*Total)->TryGetObjectField(Field,Obj) && Obj && Obj->IsValid() &&
            (*Obj)->TryGetStringField(TEXT("u"),Symbol) && Symbol==Unit &&
            (*Obj)->HasTypedField<EJson::Number>(TEXT("v")) && (*Obj)->TryGetNumberField(TEXT("v"),Value) &&
            FMath::IsFinite(Value) && Value>=0.;
    };
    double W=0.,Wh=0.;
    if(!ReadValue(TEXT("Power"),TEXT("W"),W) || !ReadValue(TEXT("YieldDay"),TEXT("Wh"),Wh)) return Sample;
    for(const auto& Item:*Devices)
    {
        const TSharedPtr<FJsonObject>* Device=nullptr;
        bool Enabled=false,Online=false;
        double Age=0.;
        if(!Item || !Item->TryGetObject(Device) || !Device || !Device->IsValid() ||
           !(*Device)->HasTypedField<EJson::Boolean>(TEXT("poll_enabled")) ||
           !(*Device)->TryGetBoolField(TEXT("poll_enabled"),Enabled)) return Sample;
        if(!Enabled) continue;
        if(!(*Device)->HasTypedField<EJson::Boolean>(TEXT("reachable")) ||
           !(*Device)->TryGetBoolField(TEXT("reachable"),Online) ||
           !(*Device)->HasTypedField<EJson::Number>(TEXT("data_age")) ||
           !(*Device)->TryGetNumberField(TEXT("data_age"),Age) || !FMath::IsFinite(Age) || Age<0.) return Sample;
        if(!Online || Age>120.) {Sample.State=EState::Stale; return Sample;}
        ++Sample.Devices;
        Sample.Oldest=FMath::Max(Sample.Oldest,FMath::CeilToInt(Age));
    }
    if(!Sample.Devices || W>Sample.Devices*100000. || Wh>Sample.Devices*2400000.) return Sample;
    Sample.State=EState::Valid;
    Sample.Watts=W; Sample.TodayWh=Wh;
    return Sample;
}

void FSolarDTU::Read()
{
    if(Result && Result->State==EState::Waiting) return;
    Result=MakeShared<FSample,ESPMode::ThreadSafe>();
    if(!Allowed(Host)) { Result->State=EState::InvalidAddress; return; }
#if PLATFORM_WINDOWS
    Result->State=EState::Waiting;
    Async(EAsyncExecution::ThreadPool,[Address=Host,Target=Result]()
    {
        const auto Body=FetchSnapshot(Address);
        auto Sample=Parse(Body);
        if(Body.IsEmpty()) Sample.State=EState::Network;
        Sample.At=FDateTime::Now().ToString(TEXT("%H:%M:%S"));
        // Closed panels drop their pointer. A late reply cannot touch another request.
        AsyncTask(ENamedThreads::GameThread,[Target,Sample](){ *Target=Sample; });
    });
#endif
}

void FSolarDTU::Browse()
{
#if PLATFORM_WINDOWS
    TArray<WCHAR> Path;
    Path.SetNumZeroed(32768);
    OPENFILENAMEW Dialog{};
    Dialog.lStructSize=sizeof(Dialog);
    Dialog.hwndOwner=::GetActiveWindow();
    Dialog.lpstrFilter=L"OpenDTU (*.json)\0*.json\0\0";
    Dialog.lpstrFile=Path.GetData();
    Dialog.nMaxFile=Path.Num();
    Dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY;
    if(!::GetOpenFileNameW(&Dialog)) return;
    Result=MakeShared<FSample,ESPMode::ThreadSafe>();
    Result->State=EState::Format;
    TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(Path.GetData()));
    if(!File || File->Size()<=0 || File->Size()>MaxBody) return;
    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(int32(File->Size()));
    if(!File->Read(Bytes.GetData(),Bytes.Num())) return;
    *Result=Parse(DecodeSnapshot(Bytes));
    Result->File=true;
#endif
}

bool FSolarDTU::CheckExamples()
{
    const FString Body=TEXT("{\"total\":{\"Power\":{\"v\":615.5,\"u\":\"W\"},\"YieldDay\":{\"v\":3204,\"u\":\"Wh\"}},\"inverters\":[{\"poll_enabled\":true,\"reachable\":true,\"data_age\":9},{\"poll_enabled\":false}]}");
    Result=MakeShared<FSample,ESPMode::ThreadSafe>(Parse(Body));
    Result->File=true;
    return Result->State==EState::Valid && Result->Devices==1 && Result->Watts==615.5 &&
        Result->TodayWh==3204 && Result->Oldest==9 &&
        Parse(Body.Replace(TEXT("9}"),TEXT("121}"))).State==EState::Stale &&
        Parse(Body.Replace(TEXT("reachable\":true"),TEXT("reachable\":false"))).State==EState::Stale &&
        Parse(Body.Replace(TEXT("\"Wh\""),TEXT("\"kWh\""))).State==EState::Format &&
        Parse(Body.Replace(TEXT("615.5"),TEXT("-1"))).State==EState::Format &&
        Parse(Body.Replace(TEXT("615.5"),TEXT("\"615.5\""))).State==EState::Format &&
        Parse(Body.Replace(TEXT("poll_enabled\":true"),TEXT("poll_enabled\":false"))).State==EState::Format &&
        Parse(Body.Left(40)).State==EState::Format && Parse(FString::ChrN(40,'[')).State==EState::Format &&
        Allowed(TEXT("192.168.10.10")) && Allowed(TEXT("172.31.0.1")) && Allowed(TEXT("10.0.1.2")) &&
        !Allowed(TEXT("127.0.0.1")) && !Allowed(TEXT("192.168.0.0001")) && !Allowed(TEXT("10.0.0.1:99")) &&
        !Allowed(TEXT("172.32.0.1")) && !Allowed(TEXT("192.168.1.255")) && !Allowed(TEXT("8.8.8.8"));
}
