#pragma once
#include "CoreMinimal.h"

// Ephemeral, read-only snapshot. A comparison run never imports device settings.
struct FSolarDTU
{
    enum class EState { Empty, Waiting, InvalidAddress, Network, Format, Stale, Valid };
    struct FSample
    {
        EState State=EState::Empty;
        double Watts=0., TodayWh=0.;
        int32 Devices=0, Oldest=0;
        bool File=false;
        FString At;
    };
    bool Visible=false;
    FString Host;
    TSharedPtr<FSample,ESPMode::ThreadSafe> Result;
    static bool Allowed(const FString& Address);
    static FSample Parse(const FString& Body);
    bool CheckExamples();
    void Browse();
    void Read();
    void Clear() { Result.Reset(); }
    void Close() { Visible=false; Clear(); Host.Reset(); }
};
