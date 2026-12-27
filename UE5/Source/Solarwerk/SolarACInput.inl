#pragma once

// Shared by the construction controls and the replacement visit. Neither
// the normal action key nor the former confirmation button drives the plug.
namespace solarrun
{
inline solar::ACInput ReadAC(APlayerController* PC,const solar::InstallView& View)
{
    float X=0.f,Y=0.f;
    const bool Cursor=Pointer(PC,X,Y);
    auto Down=[&](FKey Key){ return PC->IsInputKeyDown(Key); };
    auto Press=[&](FKey Key){ return PC->WasInputKeyJustPressed(Key); };
    return solar::ACFrame(View).input({X,Y,Cursor,Press(EKeys::LeftMouseButton) && !Down(EKeys::RightMouseButton),Down(EKeys::LeftMouseButton),
        Press(EKeys::Escape) || Press(EKeys::Home),
        int(Down(EKeys::Right) || Down(EKeys::D))-int(Down(EKeys::Left) || Down(EKeys::A))});
}
}
