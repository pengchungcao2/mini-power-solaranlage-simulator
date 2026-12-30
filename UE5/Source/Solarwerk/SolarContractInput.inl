// SettingsInput has already mapped the pointer and reserved all input.
if(SettingsOpen && solar::contract::editor.visible)
{
    namespace Layout=solarcontractui;
    auto& Tariff=solar::contract::editor;
    const bool CancelTariff=Key || Press(EKeys::Escape) || Hit(solarsettings::close) || Hit(Layout::cancel);
    if(CancelTariff || Press(EKeys::Enter) || Hit(done))
    {
        if(!CancelTariff && !Tariff.apply()) return true;
        Tariff.visible=false;
        if(Tariff.direct)
        {
            SettingsOpen=false;
            SettingsGuard=Mouse || Held || PC->IsInputKeyDown(EKeys::Enter);
            if(!SettingsCursor)
            {
                PC->bShowMouseCursor=false;
                PC->SetInputMode(FInputModeGameOnly());
            }
        }
        return true;
    }
    if(Hit(reset)) { Tariff.load(solar::contract::defaults); return true; }
    for(int I=0;I<3;++I)
        if(Hit(Layout::field(I)) || Hit(Layout::caption(I))) { Tariff.select(I); return true; }
    const int Move=int(Press(EKeys::Down))-int(Press(EKeys::Up))+(Press(EKeys::Tab)?(Shift?-1:1):0);
    if(Move) Tariff.select((Tariff.focus+Move+3)%3);
    if(Press(EKeys::Delete) || Press(EKeys::BackSpace) || Hit(Layout::keypad(11)))
        Tariff.erase(Press(EKeys::Delete));
    else if(Press(EKeys::Comma) || Press(EKeys::Period) || Press(EKeys::Decimal) || Hit(Layout::keypad(9)))
        Tariff.type(',');
    else if(Press(EKeys::Hyphen) || Press(EKeys::Subtract)) Tariff.type('-');
    else
    {
        static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
            EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        static const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,
            EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        for(int I=0;I<10;++I)
            if(Press(Digits[I]) || Press(Pad[I]) || Hit(Layout::keypad(I?I-1:10))) Tariff.type(char('0'+I));
    }
    return true;
}
