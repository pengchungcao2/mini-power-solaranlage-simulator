// Included in SolarHousePlanUI.inl. Draws what SolarHouseShapeInput.inl
// lets the player pull: dimension lines and edge handles on the plan of
// "Haus", the pitch rail beside it, and the knobs on the 3D model of
// "Außen". Uses only the plain HUD calls, so UE5/Tests/HouseEditorTests.cpp
// runs the same file.
{
    using ShGrip=solar::ShellDrag::Grip;
    using ShCheck=solar::ShellDrag::Check;
    const auto& ShShell=Design.shell;
    const auto ShRule=rgb(0x16242e,.55f);
    const auto ShWhite=rgb(0xffffff);
    // Name and value of the size a handle changes, for the readout chip.
    const auto ShHouse=ShShell.active()?
        solar::ShellPlan::with(B,ShShell.width,ShShell.depth,ShShell.height,ShShell.pitch).house():B.house();
    const int ShPitch=ShShell.active()?ShShell.pitch:B.roofAngle;
    const int ShTurn=ShShell.active()?ShShell.heading:B.headingDeg;
    auto ShReadout=[&](float ShX,float ShY,int ShWhat,bool ShBad)
    {
        // ShWhat: 0 width, 1 depth, 2 eaves height, 3 pitch, 4 heading.
        Round(ShX,ShY+3,332,32,17,rgb(0x1e3c5a,.10f));
        Round(ShX,ShY,332,30,15,Ink);
        if(ShBad)
        {
            Label(ShX+166,ShY+7,ShShell.check==ShCheck::Limit?TEXT("Grenze für diesen Haustyp erreicht."):
                ShShell.check==ShCheck::Zone?TEXT("Sperrfläche reicht über den Rand."):
                ShShell.check==ShCheck::Interior?TEXT("Zu eng für Wände oder Möbel."):
                ShShell.check==ShCheck::InteriorRange?TEXT("Innenmaße außerhalb des Bereichs."):
                TEXT("Ein Bauteil oder eine Sperrfläche liegt außerhalb."),15,Warn,308,true);
            return;
        }
        Label(ShX+18,ShY+7,ShWhat==0?TEXT("Hausbreite"):ShWhat==1?TEXT("Haustiefe"):
            ShWhat==2?TEXT("Traufhöhe"):ShWhat==3?TEXT("Dachneigung"):TEXT("Ausrichtung"),15,Soft,150);
        Typeface(ShX+186,ShY+5,ShWhat>=3?FString::Printf(TEXT("%d°"),ShWhat==3?ShPitch:ShTurn):
            Num(ShWhat==0?ShHouse.halfWidth*.02:ShWhat==1?(ShHouse.back-ShHouse.front)*.01:ShHouse.edgeZ*.01,2)+TEXT(" m"),
            19,ShShell.active()?Mint:Snow,128,false,1);
    };
    if(Design.page==0)
    {
        const solar::ShellPlan ShPlan(B,Design.face);
        const bool ShPull=ShShell.active() && !ShShell.solid();
        const float ShL=ShPlan.left(),ShR=ShPlan.right(),ShT=ShPlan.top(),ShB=ShPlan.bottom();
        const ShGrip ShHot=ShPull?ShShell.grip:Design.dragging || Editor.number>=0?ShGrip::None:
            ShPlan.at(HotX,HotY,B.roofAngle);
        if(!ShPull)
        {
            // Width under the plan, true length along the slope beside it.
            Line(ShL,ShB+13,ShR,ShB+13,1.4f,ShRule);
            for(float ShX:{ShL,ShR}) Line(ShX,ShB+8,ShX,ShB+18,1.4f,ShRule);
            Label((ShL+ShR)*.5f,ShB+18,Num(ShPlan.map.area.side*.02,2)+TEXT(" m"),15,Soft,110,true);
            Line(ShR+13,ShT,ShR+13,ShB,1.4f,ShRule);
            for(float ShY:{ShT,ShB}) Line(ShR+8,ShY,ShR+18,ShY,1.4f,ShRule);
            // The readout chip of a handle under the pointer takes the row above the plan.
            const bool ShQuiet=ShHot!=ShGrip::None;
            if(!ShQuiet)
                Label(ShR+13,ShT-22,Num((ShPlan.map.area.hi-ShPlan.map.area.lo)*.01/ShPlan.map.cosine,2)+TEXT(" m"),
                    15,Soft,84,true);
            if(ShPlan.slope && ShR-ShL>300.f)
            {
                // The eaves are the lower end of the face. The arrow runs
                // down the slope, the way the rain does.
                const bool ShLow=B.surface({Design.face,ShPlan.map.area.lo,0.}).z<=
                    B.surface({Design.face,ShPlan.map.area.hi,0.}).z;
                if(!ShQuiet || !ShLow) Label(ShL,ShLow?ShT-21:ShB+19,TEXT("First"),14,Soft,84);
                if(!ShQuiet || ShLow) Label(ShL,ShLow?ShB+19:ShT-21,TEXT("Traufe"),14,Soft,84);
                const float ShRun=FMath::Min(40.f,(ShB-ShT)*.22f),ShDown=ShLow?1.f:-1.f;
                const float ShFrom=(ShLow?ShT:ShB)+ShDown*10.f,ShTo=ShFrom+ShDown*ShRun;
                Line(ShL-10,ShFrom,ShL-10,ShTo,1.8f,ShRule);
                Line(ShL-10,ShTo,ShL-14,ShTo-ShDown*6,1.8f,ShRule);
                Line(ShL-10,ShTo,ShL-6,ShTo-ShDown*6,1.8f,ShRule);
            }
        }
        else if(ShShell.grip!=ShGrip::Heading && (ShShell.grip!=ShGrip::Pitch || ShShell.pitch!=B.roofAngle))
        {
            // Outline of the proposal at the scale the plan had when taken.
            const auto ShGhost=solar::ShellPlan::ghost(ShShell);
            const auto ShTone=ShShell.check==ShCheck::OK?Mint:Warn;
            const float ShGL=FMath::Max(516.f,ShGhost.left),ShGR=FMath::Min(1400.f,ShGhost.right);
            const float ShGT=FMath::Max(186.f,ShGhost.top),ShGB=FMath::Min(640.f,ShGhost.bottom);
            if(ShGR-ShGL>2.f && ShGB-ShGT>2.f)
            {
                Box(ShGL,ShGT,ShGR-ShGL,ShGB-ShGT,FLinearColor(Gold.R,Gold.G,Gold.B,.10f));
                Line(ShGL,ShGT,ShGR,ShGT,2.4f,ShTone); Line(ShGL,ShGB,ShGR,ShGB,2.4f,ShTone);
                Line(ShGL,ShGT,ShGL,ShGB,2.4f,ShTone); Line(ShGR,ShGT,ShGR,ShGB,2.4f,ShTone);
            }
        }
        for(ShGrip ShEdge:{ShGrip::Left,ShGrip::Right,ShGrip::Top,ShGrip::Bottom})
        {
            if(!ShPlan.offers(ShEdge)) continue;
            const auto ShMark=ShPlan.mark(ShEdge);
            const float ShGrow=ShHot==ShEdge?2.f:0.f;
            Round(ShMark.x-2-ShGrow,ShMark.y-2-ShGrow,ShMark.w+4+2*ShGrow,ShMark.h+4+2*ShGrow,6+ShGrow,ShWhite);
            Round(ShMark.x-ShGrow,ShMark.y-ShGrow,ShMark.w+2*ShGrow,ShMark.h+2*ShGrow,4+ShGrow,ShHot==ShEdge?Mint:Snow);
        }
        if(ShPlan.slope)
        {
            const int ShAngle=ShPull && ShShell.grip==ShGrip::Pitch?ShShell.pitch:B.roofAngle;
            const float ShRailX=solar::ShellPlan::railX,ShFoot=solar::ShellPlan::railBottom;
            const float ShKnobY=solar::ShellPlan::railY(ShAngle);
            // Gable in profile at the current angle, then the rail.
            const float ShRise=20.f*float(std::tan(ShAngle*solar::rad));
            Line(ShRailX-20,238,ShRailX+20,238,1.4f,ShRule);
            Line(ShRailX-20,238,ShRailX,238-ShRise,2.2f,Snow);
            Line(ShRailX,238-ShRise,ShRailX+20,238,2.2f,Snow);
            Label(ShRailX,245,FString::Printf(TEXT("%d°"),ShAngle),15,ShHot==ShGrip::Pitch?Mint:Snow,46,true);
            Round(ShRailX-3,solar::ShellPlan::railTop,6,ShFoot-solar::ShellPlan::railTop,3,Edge);
            for(int ShTick=solar::ShellPlan::minPitch;ShTick<=solar::ShellPlan::maxPitch;ShTick+=solar::ShellPlan::pitchStep)
                Line(ShRailX-7,solar::ShellPlan::railY(ShTick),ShRailX+7,solar::ShellPlan::railY(ShTick),1.4f,ShRule);
            if(ShFoot-ShKnobY>1.f) Round(ShRailX-3,ShKnobY,6,ShFoot-ShKnobY,3,Mint);
            const float ShSize=ShHot==ShGrip::Pitch?11.f:9.f;
            Round(ShRailX-ShSize-2,ShKnobY-ShSize-2,2*ShSize+4,2*ShSize+4,ShSize+2,ShWhite);
            Round(ShRailX-ShSize,ShKnobY-ShSize,2*ShSize,2*ShSize,ShSize,ShHot==ShGrip::Pitch?Mint:Snow);
        }
        if(ShPlan.compass)
        {
            // Dial around the north arrow of the plan: turn it to set which
            // way the house faces. The bead sits where north is.
            const float ShCX=solar::ShellPlan::dialX,ShCY=solar::ShellPlan::dialY,ShRing=solar::ShellPlan::dialRadius;
            const bool ShLit=ShHot==ShGrip::Heading;
            for(int ShStep=0;ShStep<24;++ShStep)
            {
                const float ShA=ShStep*.2617994f,ShC=ShA+.2617994f;
                Line(ShCX+ShRing*float(std::cos(ShA)),ShCY+ShRing*float(std::sin(ShA)),
                     ShCX+ShRing*float(std::cos(ShC)),ShCY+ShRing*float(std::sin(ShC)),ShLit?2.f:1.2f,ShLit?Mint:ShRule);
            }
            float ShNX=0.f,ShNY=0.f;
            solar::ShellPlan::north(ShTurn,ShNX,ShNY);
            if(ShPull && ShShell.grip==ShGrip::Heading && ShTurn!=B.headingDeg)
                Line(ShCX,ShCY,ShCX+ShRing*ShNX,ShCY+ShRing*ShNY,2.4f,ShShell.check==ShCheck::OK?Mint:Warn);
            Round(ShCX+ShRing*ShNX-6,ShCY+ShRing*ShNY-6,12,12,6,ShWhite);
            Round(ShCX+ShRing*ShNX-4,ShCY+ShRing*ShNY-4,8,8,4,ShLit?Mint:Snow);
        }
        if(ShHot!=ShGrip::None)
            ShReadout(792,153,ShHot==ShGrip::Heading?4:ShHot==ShGrip::Pitch?3:ShHot==ShGrip::Left || ShHot==ShGrip::Right?0:
                ShPlan.along==solar::ShellDrag::Along::Depth?1:2,ShPull && ShShell.check!=ShCheck::OK);
    }
    else if(Design.page==1)
    {
        int ShOver=ShShell.solid()?ShShell.knob:-1;
        for(int ShIndex=0;ShIndex<solar::ShellDrag::knobs;++ShIndex)
        {
            const auto& ShSpot=ShShell.view[ShIndex];
            if(!ShSpot.shown) continue;
            if(!ShShell.active() && (HotX-ShSpot.x)*(HotX-ShSpot.x)+(HotY-ShSpot.y)*(HotY-ShSpot.y)<=15.f*15.f)
                ShOver=ShIndex;
            const bool ShLit=ShOver==ShIndex;
            const float ShSpan=float(std::sqrt(ShSpot.dx*ShSpot.dx+ShSpot.dy*ShSpot.dy));
            const float ShUX=ShSpot.dx/ShSpan,ShUY=ShSpot.dy/ShSpan;
            // A short stroke along the axis the knob moves on.
            Line(ShSpot.x-ShUX*20,ShSpot.y-ShUY*20,ShSpot.x+ShUX*20,ShSpot.y+ShUY*20,4.4f,ShWhite);
            Line(ShSpot.x-ShUX*20,ShSpot.y-ShUY*20,ShSpot.x+ShUX*20,ShSpot.y+ShUY*20,2.f,ShLit?Mint:Snow);
            if(ShShell.knob==ShIndex)
            {
                // Where the wall, eaves or ridge will be after release.
                const float ShMove=float(solar::ShellKnob::offset(ShShell))*.01f;
                const float ShTX=FMath::Min(1396.f,FMath::Max(524.f,ShSpot.x+ShSpot.dx*ShMove));
                const float ShTY=FMath::Min(660.f,FMath::Max(150.f,ShSpot.y+ShSpot.dy*ShMove));
                const auto ShTone=ShShell.check==ShCheck::OK?Mint:Warn;
                Line(ShSpot.x,ShSpot.y,ShTX,ShTY,2.4f,ShTone);
                Round(ShTX-11,ShTY-11,22,22,11,ShWhite);
                Round(ShTX-8,ShTY-8,16,16,8,ShTone);
            }
            const float ShSize=ShLit?9.f:7.f;
            Round(ShSpot.x-ShSize-2,ShSpot.y-ShSize-2,2*ShSize+4,2*ShSize+4,ShSize+2,ShWhite);
            Round(ShSpot.x-ShSize,ShSpot.y-ShSize,2*ShSize,2*ShSize,ShSize,ShLit?Mint:Snow);
        }
        if(ShOver>=0) ShReadout(966,104,ShOver<2?0:ShOver==2?1:ShOver==3?2:3,ShShell.solid() && ShShell.check!=ShCheck::OK);
        else
        {
            Round(966,107,332,32,17,rgb(0x1e3c5a,.10f));
            Round(966,104,332,30,15,Ink);
            Label(1132,111,TEXT("Punkte am Haus ziehen ändert die Maße"),15,Soft,308,true);
        }
    }
}
