#include "SolarCadence.h"
// Only 3D rendering is scaled. Leave window dimensions, Slate/HUD scale
// and the engine's own saved scalability groups intact.
struct FSolarGraphics
{
    struct FLimit
    {
        const TCHAR* Name;
        const TCHAR* Values[5];
        bool HigherIsCheaper=false;
        const TCHAR* IntegratedAuto=nullptr;
    };
    static constexpr FLimit Limits[]={
        // Low is the existing Sparsam budget. Auto restores the platform baseline.
        {TEXT("r.ScreenPercentage"),{}},
        {TEXT("r.TSR.History.ScreenPercentage"),{TEXT("100"),TEXT("100"),TEXT("150"),nullptr,TEXT("200")}},
        // Keep the largest scene buffer across adaptive resolution steps.
        // The viewport and the number of shaded pixels still follow the
        // current request. Never change fixed-scale or discrete GPU modes.
        {TEXT("r.SceneRenderTargetResizeMethod"),{},false,TEXT("2")},
        {TEXT("r.ShadowQuality"),{TEXT("3"),TEXT("4"),TEXT("5"),nullptr,TEXT("5")}},
        {TEXT("r.Shadow.CSM.MaxCascades"),{TEXT("1"),TEXT("2"),TEXT("3"),nullptr,TEXT("4")},false,TEXT("2")},
        {TEXT("r.Shadow.MaxCSMResolution"),{},false,TEXT("1024")},
        {TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),{TEXT("0.5"),TEXT("0"),TEXT("-1"),nullptr,TEXT("-1.5")},true},
        {TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"),{TEXT("0.5"),TEXT("0"),TEXT("-0.5"),nullptr,TEXT("-1.0")},true},
        {TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),{TEXT("4"),TEXT("6"),TEXT("8"),nullptr,TEXT("12")}},
        {TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),{TEXT("2"),TEXT("3"),TEXT("4"),nullptr,TEXT("6")}},
        {TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),{TEXT("32"),TEXT("32"),TEXT("16"),nullptr,TEXT("16")},true,TEXT("32")},
        {TEXT("r.Lumen.Reflections.DownsampleFactor"),{},true,TEXT("2")},
        {TEXT("r.VolumetricFog.GridPixelSize"),{},true,TEXT("16")},
        {TEXT("r.Lumen.Reflections.Allow"),{TEXT("0"),TEXT("0"),TEXT("1"),nullptr,TEXT("1")}},
        {TEXT("r.SSR.Quality"),{TEXT("1"),TEXT("2"),TEXT("3"),nullptr,TEXT("4")},false,TEXT("3")},
        {TEXT("r.VolumetricFog"),{TEXT("0"),TEXT("0"),TEXT("1"),nullptr,TEXT("1")}},
        {TEXT("r.BloomQuality"),{TEXT("3"),TEXT("4"),TEXT("5"),nullptr,TEXT("5")},false,TEXT("4")}
    };
    struct FChange
    {
        const TCHAR* Name;
        FString Before,Applied;
        EConsoleVariableFlags Priority;
        bool Tagged;
    };
    TArray<FChange> Changes;
    const FName Tag=FName(TEXT("Solarwerk.Sparsam"));
    int CheckFrames=0;
    int32 AdaptivePct=0;
    bool SharedMemory=false;
    // Offscreen Slate renders to a texture, bypassing the normal D3D12
    // swap chain's wait for the previous frame. Keep the CPU at most two
    // submissions ahead here too. The game thread never polls or spins.
    struct FFrameQueue { FGPUFenceRHIRef Previous; };
    TSharedPtr<FFrameQueue,ESPMode::ThreadSafe> Offscreen;
    void PaceOffscreen()
    {
        if(!Offscreen)return;
        ENQUEUE_RENDER_COMMAND(SolarFrameBudget)(
            [Queue=Offscreen](FRHICommandListImmediate& List)
            {
                auto Tail=RHICreateGPUFence(TEXT("SolarFrameEnd"));
                List.WriteGPUFence(Tail);
                if(Queue->Previous && !Queue->Previous->Poll())
                    Queue->Previous->Wait(List,List.GetGPUMask());
                Queue->Previous=MoveTemp(Tail);
            });
    }
    double LastFrame=0.;
    solarsettings::Cadence Cadence;
    // Keep virtual shadows and GI enabled in Ultra. When resolution alone
    // cannot meet the budget, spend fewer rays on the directional penumbra.
    // These are only overrides this profile already owns, never fixed scales.
    void ShadowBudget(int32 Target)
    {
        if(Target>56 && Target<74)return;
        for(auto& Entry:Changes){
            const bool Rays=FCString::Strcmp(Entry.Name,TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"))==0;
            if(!Rays && FCString::Strcmp(Entry.Name,TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional")))continue;
            auto* Setting=IConsoleManager::Get().FindConsoleVariable(Entry.Name);
            if(!Setting || Setting->GetString()!=Entry.Applied ||
               PriorityOf(*Setting)!=(Entry.Tagged?ECVF_SetByTemp:Entry.Priority))continue;
            const int32 Count=Target<=56?(Rays?6:4):SharedMemory?(Rays?8:4):(Rays?12:6);
            if(Setting->GetInt()==Count)continue;
            Setting->ReplaceCurrentPriorityAndTag(*FString::FromInt(Count));
            Entry.Applied=Setting->GetString();
            UE_LOG(LogTemp,Verbose,TEXT("SolarAdaptive %s=%s"),Entry.Name,*Entry.Applied);
        }
    }
    void Sample(bool Active,bool Approach)
    {
        PaceOffscreen();
        if(!AdaptivePct || Changes.IsEmpty()) return;
        const double Now=FPlatformTime::Seconds();
        const double Ms=Active && LastFrame>0.?(Now-LastFrame)*1000.:0.;
        LastFrame=Active?Now:0.;
        static const auto* Cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
        static const bool Quick=!FParse::Param(FCommandLine::Get(),TEXT("SolarNoFastAdapt"));
        const int32 Next=Cadence.next(AdaptivePct,Ms,Cap?Cap->GetFloat():0.,SharedMemory,Quick);
        // An idle arrival card predicts neither the cost of the approaching
        // vehicle nor the first crew frame. Reserve headroom before motion.
        const int32 Target=SharedMemory?FMath::Min(Next,Approach?60:74):Next;
        if(Target==AdaptivePct) return;
        FChange& Change=Changes[0];
        auto* Var=IConsoleManager::Get().FindConsoleVariable(Change.Name);
        if(!Var || Change.Name!=Limits[0].Name || Var->GetString()!=Change.Applied ||
           PriorityOf(*Var)!=(Change.Tagged?ECVF_SetByTemp:Change.Priority))
        {
            AdaptivePct=0;
            return;
        }
        Var->ReplaceCurrentPriorityAndTag(*FString::FromInt(Target));
        Change.Applied=Var->GetString();
        ShadowBudget(Target);
        AdaptivePct=Target; LastFrame=0.;
        UE_LOG(LogTemp,Verbose,TEXT("SolarAdaptive frame=%.1f scale=%d"),Cadence.mean,Target);
    }

    static EConsoleVariableFlags PriorityOf(const IConsoleVariable& Var)
    {
        return EConsoleVariableFlags(Var.GetFlags()&ECVF_SetByMask);
    }

    void Apply(const solarsettings::Preferences& Options)
    {
        const bool Adaptive=Options.quality==4 && !Options.scale;
        SharedMemory=Adaptive && GRHIDeviceIsIntegrated;
        if(FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) && GDynamicRHI && !GUsingNullRHI)
            Offscreen=MakeShared<FFrameQueue,ESPMode::ThreadSafe>();
        const int32 Pct=Adaptive?solarsettings::Cadence::initialScale(SharedMemory):Options.scale?solarsettings::Percent[Options.scale]:solarsettings::Preset[Options.quality];
        const FString Scale=FString::FromInt(Pct);
        for(const auto& Rule:Limits)
        {
            const bool Primary=&Rule==Limits;
            // A 2x TSR history multiplies GPU memory even at a low internal scale.
            const TCHAR* Value=SharedMemory && Rule.IntegratedAuto?Rule.IntegratedAuto:
                Adaptive && &Rule==Limits+1?TEXT("100"):Primary?(Pct?*Scale:nullptr):Rule.Values[Options.quality];
            if(!Value) continue;
            auto* Var=IConsoleManager::Get().FindConsoleVariable(Rule.Name);
            if(!Var) continue;
            const auto Priority=PriorityOf(*Var);
            // Explicit launcher, debugger or console overrides take priority.
            if(Priority>=ECVF_SetByCommandline || Var->TestFlags(ECVF_ReadOnly)) continue;
            const float Current=Var->GetFloat(),Target=FCString::Atof(Value);
            // Non-positive primary percentage asks UE for its automatic scale.
            const bool Automatic=Primary && Current<=0.f;
            if(Current==Target && !(Adaptive && Primary)) continue;
            if(Options.quality==0 && !(Primary && Options.scale) && !Automatic &&
               (Rule.HigherIsCheaper?Current>=Target:Current<=Target)) continue;
            const FString Before=Var->GetString();
            // Unset requires CVar history. On builds without history, use the
            // existing priority and tag so restoring does not lock the variable.
            const bool Tagged=Var->GetHistorySize()!=0;
            if(Tagged) Var->Set(Value,ECVF_SetByTemp,Tag);
            else Var->ReplaceCurrentPriorityAndTag(Value);
            if(Primary && Adaptive && Var->GetFloat()==Target) AdaptivePct=Pct;
            Changes.Add(FChange{Rule.Name,Before,Var->GetString(),Priority,Tagged});
        }
        CheckFrames=30;
    }

    void Restore()
    {
        for(const auto& Change:Changes)
        {
            auto* Var=IConsoleManager::Get().FindConsoleVariable(Change.Name);
            if(!Var) continue;
            if(Change.Tagged) Var->Unset(ECVF_SetByTemp,Tag);
            else if(PriorityOf(*Var)==Change.Priority && Var->GetString()==Change.Applied)
                Var->ReplaceCurrentPriorityAndTag(*Change.Before);
            if(Var->GetString()!=Change.Before || PriorityOf(*Var)!=Change.Priority)
                UE_LOG(LogTemp,Display,TEXT("SolarGraphics retained %s previous=%s current=%s source=%s"),
                    Change.Name,*Change.Before,*Var->GetString(),GetConsoleVariableSetByName(PriorityOf(*Var)));
        }
    }

    static void Report(const TCHAR* Mode,const TCHAR* Trigger)
    {
        FString Snapshot;
        for(const auto& Rule:Limits)
        {
            const auto* Var=IConsoleManager::Get().FindConsoleVariable(Rule.Name);
            if(!Var) { Snapshot+=FString::Printf(TEXT(" %s=missing"),Rule.Name); continue; }
            Snapshot+=FString::Printf(TEXT(" %s=%s[%s]"),Rule.Name,*Var->GetString(),GetConsoleVariableSetByName(PriorityOf(*Var)));
        }
        // A dynamic resolution driver can select a different actual scale.
        const auto* Dynamic=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicRes.OperationMode"));
        UE_LOG(LogTemp,Display,TEXT("SolarGraphics mode=%s trigger=%s dynamicRes=%d cvars:%s"),
            Mode,Trigger,Dynamic?Dynamic->GetInt():-1,*Snapshot);
    }
};

void ASolarPawn::ApplyRendering(const TCHAR* Trigger)
{
    if(GraphicsProfile)
    {
        GraphicsProfile->Restore();
        GraphicsProfile.Reset();
    }
    if(Settings.quality!=3 || Settings.scale)
    {
        GraphicsProfile=MakeShared<FSolarGraphics>();
        GraphicsProfile->Apply(Settings);
    }
    FSolarGraphics::Report(EcoGraphics()?TEXT("Sparsam"):solarsettings::Names[Settings.quality],Trigger);
}
