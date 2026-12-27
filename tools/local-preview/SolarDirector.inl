// Included only in the isolated local-preview copy of SolarRuntime.cpp.
#include "HAL/PlatformMemory.h"
#include "UnrealClient.h"
namespace Live
{
#define TUNE(Key,Label,Unit,Min,Max,Step,Neutral,Default) inline float Key=float(Default);
#include "SolarLookFields.inl"
#undef TUNE
    inline bool Open=false, Frozen=false;
    static FPlatformMemory::FSharedMemoryRegion* Region=nullptr;
    static bool Connect=true;
    struct FPacket
    {
        int32 Sequence, Count, Show, Freeze, Beat, Acknowledge, Probe, Seen;
        float Values[128];
    };
    static_assert(sizeof(FPacket)==544);
    static void CloseLink()
    {
        if(Region) FPlatformMemory::UnmapNamedSharedMemoryRegion(Region);
        Region=nullptr;
        Connect=true;
        Open=Frozen=false;
    }
    static void Sync()
    {
        if(Connect)
        {
            Connect=false;
            const FString Name=FPlatformMisc::GetEnvironmentVariable(TEXT("MP_DIRECTOR_SESSION"));
            FGuid Id;
            if(FGuid::ParseExact(Name,EGuidFormats::DigitsWithHyphensInBraces,Id))
            {
                Region=FPlatformMemory::MapNamedSharedMemoryRegion(Name,false,
                    FPlatformMemory::ESharedMemoryAccess::Read|FPlatformMemory::ESharedMemoryAccess::Write,4096);
            }
        }
        if(!Region) return;
        auto* Shared=static_cast<volatile FPacket*>(Region->GetAddress());
        static int32 Beat=-1, LastSequence=-1;
        static double LastMessage=0.;
        const double Now=FPlatformTime::Seconds();
        if(Beat!=Shared->Beat){Beat=Shared->Beat;LastMessage=Now;}
        if(Now-LastMessage>3.){Open=Frozen=false;LastSequence=-1;return;}
        const int32 Current=Shared->Sequence;
        if(Current!=LastSequence && !(Current&1) && Current>0)
        {
            FPlatformMisc::MemoryBarrier();
            FPacket Copy;
            FMemory::Memcpy(&Copy,Region->GetAddress(),sizeof(Copy));
            FPlatformMisc::MemoryBarrier();
            if(Current!=Shared->Sequence || Current!=Copy.Sequence) return;
            int32 Index=0;
#define TUNE(Key,Label,Unit,Min,Max,Step,Neutral,Default) {const float V=Copy.Values[Index++]; if(!FMath::IsFinite(V)||V<float(Min)||V>float(Max)) return;}
#include "SolarLookFields.inl"
#undef TUNE
            if(Index!=Copy.Count || Index>128) return;
            Index=0;
#define TUNE(Key,Label,Unit,Min,Max,Step,Neutral,Default) Key=Copy.Values[Index++];
#include "SolarLookFields.inl"
#undef TUNE
            Open=Copy.Show==1;
            Frozen=Open && Copy.Freeze==1;
            LastSequence=Current;
            Shared->Acknowledge=Current;
        }
        // Capture at a fixed scene time only for the local, unattended test.
        if(Frozen && Shared->Probe!=Shared->Seen && FParse::Param(FCommandLine::Get(),TEXT("SolarDirectorQA")))
        {
            const int32 Shot=Shared->Probe;
            if(Shot==9){Shared->Seen=Shot; FPlatformMisc::RequestExit(false);return;}
            if(Shot>=1 && Shot<=3 && !FScreenshotRequest::IsScreenshotRequested())
            {
                const FString Filename=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Director-%d.png"),Shot);
                FScreenshotRequest::RequestScreenshot(Filename,false,false);
                Shared->Seen=Shot;
            }
        }
    }
}
#include "SolarTuning.inl"
