// Local helpers for the existing planning and upgrade panels. Include in
// each drawing scope, including the two headless UI test harnesses.
const auto ACRoute=[](const solar::aclead::Result& Lead)
{
    if(Lead.state==solar::aclead::State::Invalid) return FString(TEXT("–"));
    // A sub-centimetre overrun must not round back to the allowed limit.
    const double Cm=Lead.shortenCm()?std::ceil(Lead.cm):Lead.cm;
    return Num(Cm*.01,2)+TEXT(" m");
};
const auto ACSummary=[](const solar::aclead::Result& Lead) -> FString
{
    using LeadState=solar::aclead::State;
    const auto Length=Num(Lead.metres,Lead.number()==150?1:0)+TEXT(" m");
    switch(Lead.state)
    {
        case LeadState::Supplied: return Length+TEXT(" inkl.");
        case LeadState::Owned: return Length+TEXT(" vorhanden");
        case LeadState::Purchase: return Length+TEXT(" +")+Num(.01*Lead.cents,2)+TEXT(" €");
        case LeadState::TooLong: return FString(TEXT("max. "))+Length+TEXT(" · ")+Num(Lead.shortenCm(),0)+TEXT(" cm zu lang");
        case LeadState::Unavailable: return TEXT("Keine fertige Leitung in dieser Länge");
        case LeadState::Pending: return TEXT("Länge zu prüfen");
        case LeadState::Fixed: return TEXT("Festanschluss");
        default: return TEXT("Weg prüfen");
    }
};
