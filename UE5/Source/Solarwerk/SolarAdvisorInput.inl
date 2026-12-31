// ASolarPawn::Config — intercept the draft before normal equipment keys.
namespace adv=solaradvice;
using Flow=adv::Screen;
auto& A=adv::ui;
auto BeginSearch=[&]()
{
    // Snapshot the home selection on the game thread. The worker must
    // neither query mutable preferences nor run excluded hardware.
    A.begin(B,Library.equipmentMask());
};
auto HitAdvice=[&](adv::Rect R){return Click && R.hit(X,Y);};
const bool GoBack=Press(EKeys::Escape) || HitAdvice(adv::previous);
const bool Submit=Accept || HitAdvice(adv::next);
// Only an enabled stepper can own a hold. A centre click still focuses the
// number for typing, and a drag onto a different row cannot start repeating.
const bool Editing=A.view==Flow::Edit;
const bool Filtering=A.view==Flow::Results && A.overview;
int AdviceIndex=-1,AdviceDir=0,AdviceJump=1;
if(Cursor && (Editing || Filtering || A.view==Flow::Usage))
{
    constexpr int EditJumps[]={10,3,1,4,4};
    for(int I=0;I<(Editing?5:Filtering?3:2);++I)
    {
        if(!Editing && !Filtering && (A.useCsv || (A.byDevices && I==0))) continue;
        const auto R=Filtering?adv::filterBox(I):adv::field(I,Editing);
        if(!R.hit(X,Y)) continue;
        AdviceIndex=I;
        if(Filtering || X<R.x+54.f || X>R.x+R.w-54.f)
            AdviceDir=X<R.center()?-1:1;
        AdviceJump=Filtering?1:Editing?EditJumps[I]:5;
        break;
    }
}
int AdviceId=(Filtering?2020:Editing?2010:2000)+AdviceIndex;
int AdviceDevice=-1,AdviceColumn=-1;
if(Cursor && A.view==Flow::Usage && !A.useCsv && AdviceIndex<0)
{
    for(int I=0;I<adv::rows && A.page*adv::rows+I<A.entries();++I)
        for(int Column=0;Column<4;++Column)
            for(int Dir:{-1,1})
                if(adv::adjustButton(I,Column,Dir).hit(X,Y))
                {
                    AdviceDevice=A.page*adv::rows+I;
                    AdviceColumn=Column;
                    AdviceId=2100+4*AdviceDevice+Column;
                    AdviceDir=Dir;
                    AdviceJump=Column==0?3:Column==3?1:4;
                }
}
const int AdviceBy=AdviceDir*ParameterHold.poll(AdviceDir*AdviceId,
    Click,PC->IsInputKeyDown(EKeys::LeftMouseButton),PC->GetInputKeyTimeDown(EKeys::LeftMouseButton),AdviceJump);
const FKey Numbers[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
    EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,
    EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,
    EKeys::NumPadEight,EKeys::NumPadNine};
const bool UsagePage=A.view==Flow::Usage;
const int StepPage=FMath::Clamp(By+int(HitAdvice(UsagePage?adv::pageRight:adv::down))-int(HitAdvice(UsagePage?adv::pageLeft:adv::up))+
    int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp)),-1,1);
if(A.view==Flow::Mode)
{
    if(GoBack) {A.change(Flow::Off); ReturnToMenu(); return;}
    if(adv::rearSite(B) && (HitAdvice(adv::rearOption) || Press(EKeys::R)))
    {
        B.rearEnabled=!B.rearEnabled;
        return;
    }
    if(Vertical || By || Press(EKeys::Tab)) A.focus=1-A.focus;
    if(HitAdvice(adv::manual) || (Accept && A.focus==1) || Press(EKeys::Two)) A.change(Flow::Off);
    else if(HitAdvice(adv::guided) || Accept || Press(EKeys::One)) A.change(Flow::Usage);
    return;
}
if(A.view==Flow::Busy || A.view==Flow::Results || A.view==Flow::Months)
{
    if(A.market!=solar::delivery::countryIndex() || A.revision!=solar::contract::revision() || A.powerRevision!=solar::powercontrol::revision() ||
       A.rear!=B.rearEnabled || A.thermal!=solar::storagecycle::temperatureEnabled()) {BeginSearch();return;}
    if(A.mathPage)
    {
        if(GoBack) A.mathPage=0;
        else if(HitAdvice(adv::mathCosts)) A.mathPage=1;
        else if(HitAdvice(adv::mathEnergy)) A.mathPage=2;
        else if(Press(EKeys::Tab) || Press(EKeys::Left) || Press(EKeys::Right)) A.mathPage=3-A.mathPage;
        return;
    }
    if(GoBack)
    {
        if(A.view==Flow::Months) A.change(Flow::Results);
        else if(A.view==Flow::Results && !A.overview) A.showPicks();
        else { A.change(Flow::Usage); A.pending.Reset(); }
        return;
    }
    if(A.view==Flow::Busy) { A.poll(); return; }
    const auto& ReportData=A.pending->result;
    const int Total=int(ReportData.ranked.size());
    if(A.selection>=0 && (!A.overview || A.view==Flow::Months) && HitAdvice(adv::mathOpen))
    {
        A.mathPage=A.view==Flow::Months?2:1;
        return;
    }
    if(A.view==Flow::Months) return;
    if(A.overview)
    {
        // Reset the existing ranking without re-running the annual simulation.
        if(A.filtered() && (ReportData.pickCount?HitAdvice(adv::resetFilters):Submit))
        {
            A.clearFilters();
            A.focus=-1;
            A.filter();
            return;
        }
        if(ReportData.pages()>1 && HitAdvice(adv::resultPages))
        {
            A.turnPage(X<adv::resultPages.center()?-1:1);
            return;
        }
        if(AdviceIndex>=0 && (Click || AdviceBy))
        {
            A.focus=AdviceIndex+2;
            A.digits.Reset();
            if(AdviceBy) A.cycleFilter(AdviceIndex,AdviceBy);
            return;
        }
        if(Press(EKeys::Tab))
        {
            A.focus=A.focus<2?2:A.focus==4?-1:A.focus+1;
            A.digits.Reset();
            return;
        }
        // The wheel always browses results, even after clicking a filter.
        if(By && A.focus>=2) { A.cycleFilter(A.focus-2,By>0?1:-1);return; }
        const int Move=By+int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
        for(int I=0;I<ReportData.pickCount;++I)
            if(HitAdvice(adv::shortlistRow(I))) {A.choosePick(I);return;}
        if(ReportData.pickCount)
        {
            if(Vertical)
            {
                A.focus=-1;
                A.cursorPick+=Vertical>0?1:-1;
                if(A.cursorPick<0)
                {
                    A.turnPage(-1);
                    A.cursorPick=ReportData.pickCount-1;
                }
                else if(A.cursorPick>=ReportData.pickCount) A.turnPage(1);
            }
            else if(Move && ReportData.pages()>1) A.turnPage(Move>0?1:-1);
            if(Submit) A.choosePick(A.cursorPick);
        }
        return;
    }
    if(HitAdvice(adv::start) && A.selection!=ReportData.best)
    {
        A.chooseRank(0);
        return;
    }
    if(StepPage && Total)
    {
        A.chooseRank((A.rankOf(A.selection)+StepPage+Total)%Total);
        return;
    }
    if(A.selection<0) return;
    const auto& Proposal=ReportData.options[A.selection];
    if(HitAdvice(adv::more) && Proposal.build.storage()>0.) { A.change(Flow::Months);return; }
    if(HitAdvice(adv::alternate))
    {
        A.chooseRank(A.rankOf(A.alternative()));
        return;
    }
    if(Submit && A.rankOf(A.selection)>=0)
    {
        B=Proposal.build;
        A.change(Flow::Off);
        A.applied=true;
        Row=5;
        Rebuild();
    }
    return;
}
if(A.view==Flow::List)
{
    if(GoBack) {A.change(Flow::Usage);return;}
    if(HitAdvice(adv::custom)) {A.addDevice(solar::usage::customKind);return;}
    const int Pages=(solar::usage::customKind+adv::kinds-1)/adv::kinds;
    A.group=(A.group+Pages+StepPage)%Pages;
    for(int I=0;I<adv::kinds;++I)
    {
        const int Kind=I+A.group*adv::kinds;
        if(Kind<solar::usage::customKind && HitAdvice(adv::catalogCell(I)))
        {
            A.addDevice(Kind);
            return;
        }
    }
    return;
}
if(A.view==Flow::File)
{
    if(GoBack || (Submit && A.preview.valid))
    {
        if(!GoBack) { A.csv=MoveTemp(A.preview); A.useCsv=true; }
        A.preview={};
        A.change(Flow::Usage);
    }
    return;
}
if(GoBack)
{
    A.change(Editing?(A.editing<0 && !A.anotherTime?Flow::List:Flow::Usage):Flow::Mode);
    if(!Editing) A.focus=0;
    return;
}
const int Fields=Editing?5:2;
if(!Editing && !A.useCsv)
{
    if(HitAdvice(adv::known)) {A.source(false);return;}
    if(HitAdvice(adv::estimate)) {A.source(true);return;}
    // Let customers erase a bill and type a replacement without losing
    // focus. If they leave it at zero, continue with their appliances.
    if(!A.byDevices && A.schedule.annualKWh==0. &&
       ((Click && !HitAdvice(adv::field(0,false))) || Press(EKeys::Tab) || Vertical || Accept))
        A.source(true);
}
if(AdviceDevice>=0 && AdviceBy)
{
    const bool Minutes=PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl);
    const bool Hours=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
    int Delta=AdviceBy;
    if(AdviceColumn==1 || AdviceColumn==2)
        Delta=Hours?AdviceDir*60:Minutes?AdviceDir:AdviceBy*15;
    if(solar::usage::adjust(A.schedule.items[AdviceDevice],solar::usage::Control(AdviceColumn),Delta)) A.refresh();
    A.focus=-1;
    A.digits.Reset();
    return;
}
if(AdviceIndex>=0 && (Click || AdviceBy))
{
    A.focus=AdviceIndex;
    A.digits.Reset();
    if(AdviceBy) A.step(AdviceBy);
    return;
}
if(Press(EKeys::Tab) || Vertical)
{
    A.focus=(!Editing && A.useCsv)?-1:A.focus<0?0:(A.focus+Fields+(Vertical?Vertical:1))%Fields;
    if(!Editing && A.byDevices && !A.focus) A.focus=1;
    A.digits.Reset();
    return;
}
if(A.focus>=0)
{
    for(int I=0;I<20;++I) if(Press(Numbers[I])) { A.input(I%10);return; }
    if(By) { A.step(By);return; }
    if(Press(EKeys::BackSpace)) { A.input(-1);return; }
}
if(Editing)
{
    if(A.editing>=0 && HitAdvice(adv::cancel))
    {
        auto& Items=A.schedule.items;
        Items.erase(Items.begin()+A.editing);
        A.page=FMath::Max(0,FMath::Min(A.page,(A.entries()-1)/adv::rows));
    }
    else if((Submit || HitAdvice(adv::more)) && solar::usage::valid(A.draft))
    {
        if(A.editing>=0) {A.page=A.editing/adv::rows; A.schedule.items[A.editing]=A.draft;}
        else {A.page=A.entries()/adv::rows; A.schedule.items.push_back(A.draft);}
    }
    else return;
    A.refresh();
    if(HitAdvice(adv::more))
    {
        A.editing=-1;
        A.anotherTime=true;
        A.draft.begin=A.draft.end=0;
        A.change(Flow::Edit);
        A.focus=3;
        return;
    }
    A.change(Flow::Usage);
    return;
}
if(HitAdvice(adv::rate))
{
    solar::contract::open(true); SettingsOpen=true;
    SettingsCursor=PC->bShowMouseCursor; SettingsDrag=-1;
    return;
}
if(HitAdvice(adv::file)) { A.browse(); return; }
if(HitAdvice(adv::width)) { solarwidth::open(); return; }
if(Submit) {BeginSearch(); return;}
if(A.useCsv)
{
    if(HitAdvice(adv::append)) {A.useCsv=false; A.change(Flow::Usage);}
    return;
}
if(A.csv.valid && HitAdvice(adv::undo)) {A.useCsv=true; A.change(Flow::Usage);return;}
if(HitAdvice(adv::included) && !A.deviceTotal()) { A.schedule.total=!A.schedule.total; A.refresh(); return; }
if(HitAdvice(adv::append)) { A.change(Flow::List); return; }
const int PageCount=FMath::Max(1,(A.entries()+adv::rows-1)/adv::rows);
A.page=(A.page+PageCount+StepPage)%PageCount;
for(int I=0;I<adv::rows && A.page*adv::rows+I<A.entries();++I)
{
    if(HitAdvice(adv::toggle(I)))
    {
        auto& DeviceEntry=A.schedule.items[A.page*adv::rows+I];
        DeviceEntry.enabled=!DeviceEntry.enabled;
        A.refresh();
        A.focus=-1;
        A.digits.Reset();
        return;
    }
    if(!HitAdvice(adv::entry(I))) continue;
    A.editing=A.page*adv::rows+I;
    A.anotherTime=false;
    A.draft=A.schedule.items[A.editing];
    A.draft.enabled=true;
    A.change(Flow::Edit); A.focus=0;
    return;
}
if(Click) {A.focus=-1; A.digits.Reset();}
