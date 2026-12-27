// This branch takes priority over Enter (next page), Backspace (back)
// and the number shortcuts used for roof objects.
const bool Rooms=SiteEdit.page==2;
const bool RoofInput=SiteEdit.page==0 && SiteEdit.roofObject(B);
if(Press(EKeys::Escape) || (RoofInput?Tapped(homeRemove):Tapped(hp::remove))) { Editor.cancel(); return; }
if(Press(EKeys::Enter) || (RoofInput?Tapped(homePick):Tapped(hp::turn)))
{
    if(RoofInput)
    {
        const auto& Object=B.decor[SiteEdit.selected];
        const int Cm=Editor.exactValue(true);
        if(Editor.replaceDigits || Cm==(Editor.number?Object.roofLength():Object.roofWidth()) ||
           ChangeHouse([&](){return SiteEdit.resizeObject(B,Editor.number,Cm);},nullptr)) Editor.cancel();
        else Editor.numberError=true;
        return;
    }
    const bool SameSize=Rooms && Editor.selected<0 &&
        Editor.exactValue(true)==(Editor.number==0?Plan.roomWidth:Plan.roomDepth);
    if(Editor.replaceDigits || SameSize || ChangeHouse([&](){return Editor.writeNumber(B,Rooms);},nullptr))
        Editor.cancel();
    else Editor.numberError=true;
    return;
}
if(Press(EKeys::BackSpace) || Press(EKeys::Delete))
{
    if(Press(EKeys::Delete)) Editor.digits.clear();
    else if(!Editor.digits.empty()) Editor.digits.pop_back();
    Editor.replaceDigits=Editor.numberError=false;
    return;
}
if(Click)
{
    if(RoofInput?Tapped(hp::roofSize(Editor.number)):Tapped(hp::prop(Editor.number))) Editor.replaceDigits=true;
    else Editor.cancel();
    return;
}
if(Press(EKeys::Comma) || Press(EKeys::Decimal) || Press(EKeys::Period)) { Editor.character(','); return; }
if(Press(EKeys::Hyphen) || Press(EKeys::Subtract)) { Editor.character('-'); return; }
static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
    EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
static const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,
    EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
for(int I=0;I<10;++I)
    if(Press(Digits[I]) || Press(Pad[I])) { Editor.character(char('0'+I)); return; }
