#pragma once

// Both live surfaces use the same terminology for the same meter condition.
namespace solarui
{
inline FString FlowReadout(solar::Life::FlowNotice Notice)
{
    using Why=solar::Life::FlowReason;
    switch(Notice.why)
    {
        case Why::Isolated: return TEXT("Anlage getrennt");
        case Why::Car: return TEXT("Netz → E-Auto");
        case Why::Phases: return TEXT("Netzbezug je Phase");
        case Why::Peaks: return TEXT("Netzbezug bei Lastspitzen");
        case Why::Direct: return TEXT("Direktversorgung   ·   Akku pausiert");
        case Why::Charging: return FString::Printf(TEXT("Nach Akkuladung · %d W AC"),int(std::lround(Notice.acW)));
        case Why::Reserve: return FString::Printf(TEXT("Entladegrenze erreicht · %d %%"),int(std::lround(Notice.percent)));
        case Why::Standby: return TEXT("Netz → Standby");
        case Why::Solar: return TEXT("PV deckt den Bedarf");
        case Why::Limit: return TEXT("Leistungsgrenze erreicht");
        default: return {};
    }
}
}
