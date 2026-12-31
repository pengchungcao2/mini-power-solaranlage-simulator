// Included in ASolarPawn::Config before the home screen handles Escape.
namespace LibUI=solarlibrary;
using LibraryModels=solar::Selection;
const LibUI::View LibPage(LibraryCursor,LibraryDraft);
if(Press(EKeys::V))
{
    LibUI::studio::open(*this,LibPage.id(LibPage.cursor));
    return;
}
if(Click)
    for(int Lens=0;Lens<LibUI::perPage && LibPage.offset+Lens<LibPage.end;++Lens)
        if(LibUI::inspect(Lens).hit(X,Y))
        {
            LibraryCursor=LibPage.offset+Lens;
            LibUI::studio::open(*this,LibPage.id(LibraryCursor));
            return;
        }
if(Press(EKeys::Escape) || Press(EKeys::BackSpace) || (Click && LibUI::cancel.hit(X,Y)))
{
    LibraryDraft=Library;
    LibraryWriteFailed=false;
    LibraryOpen=false;
    return;
}
if(Press(EKeys::Enter) || (Click && LibUI::save.hit(X,Y)))
{
    if(SaveLibrary()) LibraryOpen=false;
    else LibraryWriteFailed=true;
    return;
}
if(Click && LibUI::defaults.hit(X,Y))
{
    LibraryDraft=LibraryModels{};
    LibraryCursor=0;
    return;
}
if(Press(EKeys::Tab))
{
    const bool ReverseTab=PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
    LibraryCursor=LibUI::first((LibPage.group+(ReverseTab?LibUI::selectedGroup:1))%(LibUI::selectedGroup+1));
    return;
}
if(Click)
    for(int LibGroup=0;LibGroup<=LibUI::selectedGroup;++LibGroup)
        if(LibUI::tab(LibGroup).hit(X,Y)) { LibraryCursor=LibUI::first(LibGroup); return; }
if(Press(EKeys::PageUp) || Press(EKeys::MouseScrollUp) || (Click && LibUI::previous.hit(X,Y)))
{ LibraryCursor=LibPage.turn(-1); return; }
if(Press(EKeys::PageDown) || Press(EKeys::MouseScrollDown) || (Click && LibUI::next.hit(X,Y)))
{ LibraryCursor=LibPage.turn(1); return; }
if(Vertical || By)
{
    LibraryCursor=LibPage.move(Vertical,By);
    return;
}
int TargetCell=Press(EKeys::SpaceBar)?LibPage.cursor:-1;
if(Click)
    for(int LibCell=0;LibCell<LibUI::perPage && LibPage.offset+LibCell<LibPage.end;++LibCell)
        if(LibUI::card(LibCell).hit(X,Y)) { TargetCell=LibPage.offset+LibCell; break; }
const int ToggleId=LibPage.id(TargetCell);
if(ToggleId<0) return;
LibraryCursor=TargetCell;
if(!LibraryModels::unlocked(ToggleId,Profile))
{
    // The existing wallet alone confirms purchases and debits game coins.
    const int LibPass=LibraryModels::group(ToggleId)==2?solar::Career::hallPass:solar::Career::brandPass;
    for(int LibSlot=0;LibSlot<solar::Career::goods;++LibSlot)
        if(solar::Career::catalogue[LibSlot]==LibPass) { Item=LibSlot; OpenWallet(); break; }
    return;
}
LibraryDraft.toggle(ToggleId,Profile);
const LibUI::View Sorted(LibraryCursor,LibraryDraft);
LibraryCursor=Sorted.cursor;
if(!Click && Sorted.group!=LibUI::selectedGroup)
    for(int Pos=Sorted.begin;Pos<Sorted.end;++Pos)
        if(Sorted.id(Pos)==ToggleId) { LibraryCursor=Pos; break; }
return;
