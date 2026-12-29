// Included in SolarHousePlanInput.inl. Pulls on the outline of the house:
// the edges of the plan and the pitch rail on "Haus", the knobs on the 3D
// model on "Außen" (projected in ASolarPawn::StudioInput). The house keeps
// its size while the button is held. Release applies the proposal through
// ChangeHouse, so it is validated like an arrow step and can be undone.
{
    auto& ShShell=SiteEdit.shell;
    if(ShShell.active())
    {
        if(Cursor)
        {
            if(ShShell.solid()) solar::ShellKnob::pull(ShShell,B,X,Y);
            else solar::ShellPlan::pull(ShShell,X,Y,Precise);
        }
        if(ShShell.probe!=ShShell.key() || !Held)
        {
            solar::Build ShTrial;
            ShShell.check=solar::shellCheck(B,SiteEdit,ShShell,ShTrial);
            ShShell.probe=ShShell.key();
            if(!Held)
            {
                using ShCheck=solar::ShellDrag::Check;
                const auto ShResult=ShShell.check;
                const bool ShMoved=Cursor && solar::shellChanged(B,ShShell);
                ShShell.cancel();
                if(ShMoved && ShResult==ShCheck::OK)
                    ChangeHouse([&](){B=std::move(ShTrial); return true;},nullptr);
                else if(ShMoved)
                    Message(ShResult==ShCheck::Limit?TEXT("Grenze für diesen Haustyp erreicht."):
                        ShResult==ShCheck::Zone?TEXT("Sperrfläche reicht über den Rand."):
                        ShResult==ShCheck::Interior?TEXT("Zu eng für Wände oder Möbel."):
                        ShResult==ShCheck::InteriorRange?TEXT("Innenmaße außerhalb des Bereichs."):
                        TEXT("Ein Bauteil oder eine Sperrfläche liegt außerhalb."));
            }
        }
        return;
    }
    if(Click && SiteEdit.page==0 && !SiteEdit.drawing)
    {
        const solar::ShellPlan ShPlan(B,SiteEdit.face);
        const auto ShGrip=ShPlan.at(X,Y,B.roofAngle);
        if(ShGrip!=solar::ShellDrag::Grip::None)
        {
            ShPlan.begin(ShShell,B,ShGrip);
            if(ShGrip==solar::ShellDrag::Grip::Pitch) solar::ShellPlan::pull(ShShell,X,Y);
            NoticeTime=0.f;
            return;
        }
    }
    if(Click && SiteEdit.page==1)
        for(int ShKnob=0;ShKnob<solar::ShellDrag::knobs;++ShKnob)
        {
            const auto& ShSpot=ShShell.view[ShKnob];
            if(!ShSpot.shown || (X-ShSpot.x)*(X-ShSpot.x)+(Y-ShSpot.y)*(Y-ShSpot.y)>15.f*15.f) continue;
            solar::ShellKnob::begin(ShShell,B,ShKnob,X,Y);
            NoticeTime=0.f;
            if(ShShell.active()) return;
        }
}
