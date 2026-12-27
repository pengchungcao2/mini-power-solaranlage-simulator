// Only 3D rendering is scaled. Leave window dimensions, Slate/HUD scale
// and the engine's own saved scalability groups intact.
struct FSolarGraphics
{
    struct FLimit
    {
        const TCHAR* Name;
        const TCHAR* Values[5];
        bool HigherIsCheaper=false;
    };
    static constexpr FLimit Limits[]={
        // Low is the existing Sparsam budget. Auto restores the platform baseline.
        {TEXT("r.ScreenPercentage"),{}},
        {TEXT("r.TSR.History.ScreenPercentage"),{TEXT("100"),TEXT("100"),TEXT("150"),nullptr,TEXT("200")}},
        {TEXT("r.ShadowQuality"),{TEXT("3"),TEXT("4"),TEXT("5"),nullptr,TEXT("5")}},
        {TEXT("r.Shadow.CSM.MaxCascades"),{TEXT("1"),TEXT("2"),TEXT("3"),nullptr,TEXT("4")}},
        {TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),{TEXT("0.5"),TEXT("0"),TEXT("-1"),nullptr,TEXT("-1.5")},true},
        {TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"),{TEXT("0.5"),TEXT("0"),TEXT("-0.5"),nullptr,TEXT("-1.0")},true},
        {TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),{TEXT("4"),TEXT("6"),TEXT("8"),nullptr,TEXT("12")}},
        {TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),{TEXT("2"),TEXT("3"),TEXT("4"),nullptr,TEXT("6")}},
        {TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),{TEXT("32"),TEXT("32"),TEXT("16"),nullptr,TEXT("16")},true},
        {TEXT("r.Lumen.Reflections.Allow"),{TEXT("0"),TEXT("0"),TEXT("1"),nullptr,TEXT("1")}},
        {TEXT("r.SSR.Quality"),{TEXT("1"),TEXT("2"),TEXT("3"),nullptr,TEXT("4")}},
        {TEXT("r.VolumetricFog"),{TEXT("0"),TEXT("0"),TEXT("1"),nullptr,TEXT("1")}},
        {TEXT("r.BloomQuality"),{TEXT("3"),TEXT("4"),TEXT("5"),nullptr,TEXT("5")}}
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
    int32 AdaptivePct=0, SampleCount=0, FastWindows=0;
    double LastFrame=0., SampleMs=0.;

    // Real display time only. Neither simulation speed nor pausing can
    // change the measured cost. Only the 3D render target changes size.
    void Sample(bool Active)
    {
        if(!AdaptivePct || Changes.IsEmpty()) return;
        const double Now=FPlatformTime::Seconds(),Ms=(Now-LastFrame)*1000.;
        LastFrame=Now;
        if(!Active || Ms<=0. || Ms>400.)
        {
            SampleMs=0.; SampleCount=FastWindows=0;
            return;
        }
        SampleMs+=Ms;
        if(++SampleCount<5 || SampleMs<750.) return;
        const double Mean=SampleMs/double(SampleCount);
        SampleMs=0.; SampleCount=0;
        FastWindows=Mean<21.?FastWindows+1:0;
        const int32 Target=Mean>35.?FMath::Max(50,AdaptivePct-12):
            FastWindows>=3?FMath::Min(120,AdaptivePct+6):AdaptivePct;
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
        AdaptivePct=Target; FastWindows=0; LastFrame=0.;
        UE_LOG(LogTemp,Verbose,TEXT("SolarAdaptive frame=%.1f scale=%d"),Mean,Target);
    }

    static EConsoleVariableFlags PriorityOf(const IConsoleVariable& Var)
    {
        return EConsoleVariableFlags(Var.GetFlags()&ECVF_SetByMask);
    }

    void Apply(const solarsettings::Preferences& Options)
    {
        const bool Adaptive=Options.quality==4 && !Options.scale;
        const int32 Pct=Adaptive?80:Options.scale?solarsettings::Percent[Options.scale]:solarsettings::Preset[Options.quality];
        const FString Scale=FString::FromInt(Pct);
        for(const auto& Rule:Limits)
        {
            const bool Primary=&Rule==Limits;
            // A 2x TSR history multiplies GPU memory even at a low internal scale.
            const TCHAR* Value=Adaptive && &Rule==Limits+1?TEXT("100"):Primary?(Pct?*Scale:nullptr):Rule.Values[Options.quality];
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
