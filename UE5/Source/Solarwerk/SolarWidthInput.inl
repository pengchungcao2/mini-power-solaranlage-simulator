using WidthLayout=solarwidth::Layout<solarfront::Rect>;
auto& WidthForm=solarwidth::form;
auto WidthHit=[&](solarfront::Rect Area){ return Click && Area.hit(X,Y); };
if(Press(EKeys::Escape) || WidthHit(WidthLayout::back))
{
    solarwidth::active=false;
    return;
}
for(int I=0;I<2;++I)
    if(WidthHit(WidthLayout::sample(I))) { WidthForm.choose(I); return; }
int WidthIndex=-1,WidthDir=0;
for(int I=0;I<4;++I)
{
    if(WidthHit(WidthLayout::input(I))) { WidthForm.select(I); return; }
    for(int D:{-1,1})
        if(Cursor && WidthLayout::step(I,D).hit(X,Y)) { WidthIndex=I; WidthDir=D; }
}
const int WidthBy=WidthDir*ParameterHold.poll(WidthDir*(2030+WidthIndex),Click,
    PC->IsInputKeyDown(EKeys::LeftMouseButton),PC->GetInputKeyTimeDown(EKeys::LeftMouseButton),
    WidthIndex==0?100:WidthIndex==1?3:10);
if(WidthBy)
{
    WidthForm.step(WidthIndex,WidthBy);
    return;
}
if(Vertical || Accept || Press(EKeys::Tab))
{
    WidthForm.select((WidthForm.focus+4+(Vertical?Vertical:1))%4);
    return;
}
if(By) { WidthForm.step(WidthForm.focus,By); return; }
if(Press(EKeys::Delete)) { WidthForm.field[WidthForm.focus].clear(); WidthForm.replace=false; return; }
if(Press(EKeys::BackSpace)) { WidthForm.type('\b'); return; }
if(Press(EKeys::Period) || Press(EKeys::Decimal) || Press(EKeys::Comma)) { WidthForm.type(','); return; }
static const FKey WidthDigits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
    EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::NumPadZero,EKeys::NumPadOne,
    EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,
    EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
for(int I=0;I<20;++I)
    if(Press(WidthDigits[I])) { WidthForm.type(char('0'+I%10)); return; }
