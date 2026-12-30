// Automated tour only. Drive the same pointer paths as manual play.
if(StudioTest && Time>=158)
{
    int At=Time-158;
    auto Select=[&](int When,int X,int Y)
    {
        if(At<When-10 || At>When) return;
        const FVector2D To(X,Y);
        TourPoint+=(To-TourPoint)/double(When-At+1);
        if(At==When) {TourPoint=To; TourPulse=1.f; Key(EKeys::LeftMouseButton);}
    };
    namespace StudioButtons=solar::houseui;
    auto Toolbar=[&](int When,StudioButtons::Button Control)
    {
        Select(When,int(Control.center()),int(Control.mid()));
    };
    const auto& Edit=G.houseEdit;
    const auto& D=B.design;
    // The weather tour adds one 20 cm step to both exterior dimensions
    // before entering this page. The measured template stays independent.
    const bool MatchesShell=B.roomsFollowHouse() &&
        D.roomWidth==(T.WeatherTest?1180:1160) && D.roomDepth==(T.WeatherTest?2060:2040);
    Select(22,218,147);
    Select(64,237,244);
    Select(105,369,337);
    Select(146,303,430);
    Select(186,237,523);
    if(At==197) Check(A,Edit.page==1 && D.material==2 && D.facade==4 &&
        D.roof==3 && D.frame==2,TEXT("studio-exterior"));
    Select(213,740,693); Select(236,740,693);
    Select(265,319,147);
    if(At==285) Check(A,Edit.page==2 && D.custom && D.valid(B) && MatchesShell &&
        D.walls.size()==6 && D.installed==6 && D.apps.size()==30,TEXT("studio-plan"));
    // The shell is linked on entry. Exercise the measured template, undo,
    // redo and relink, then use measured dimensions for the wall edits.
    if(At>=286 && At<465)
    {
        Select(306,1260,480);
        if(At==320) Check(A,!B.roomsFollowHouse() && D.roomWidth==1140 && D.roomDepth==1040 && D.valid(B),TEXT("studio-standard-size"));
        Toolbar(344,StudioButtons::undo);
        if(At==357) Check(A,MatchesShell,TEXT("studio-size-undo"));
        Toolbar(381,StudioButtons::redo);
        if(At==393) Check(A,!B.roomsFollowHouse() && D.roomWidth==1140 && D.roomDepth==1040,TEXT("studio-size-redo"));
        Select(416,1260,429);
        if(At==428) Check(A,MatchesShell && D.valid(B),TEXT("studio-house-size"));
        Select(449,1260,480);
        if(At==461) Check(A,!B.roomsFollowHouse() && D.roomWidth==1140 && D.roomDepth==1040 && D.valid(B),TEXT("studio-measured-template"));
    }
    else if(At>=465)
    {
    At-=179;
    Select(301,171,258);
    if(At>=325 && At<=359)
    {
        TourPoint=FVector2D(855.+(At-325)*121./34.,462.);
        Key(EKeys::LeftMouseButton);
    }
    if(At==377) Check(A,D.walls.size()==7,TEXT("studio-wall"));
    Select(395,1260,598);
    Select(416,1260,464);
    if(At==418) Key(EKeys::One);
    if(At==421) Key(EKeys::Comma);
    if(At==424) Key(EKeys::Two);
    if(At==427) Key(EKeys::Five);
    if(At==431) Key(EKeys::Enter);
    if(At==437) Check(A,!D.walls.empty() && D.walls.back().door==125. && D.valid(B),TEXT("studio-door"));
    if(StudioAngles && At>=442)
    {
        Toolbar(455,StudioButtons::plus);
        Toolbar(474,StudioButtons::plus);
        if(At==490) Check(A,Edit.tools.view.zoom>1.5 && D.walls.size()==7,TEXT("studio-zoom"));
        Toolbar(510,StudioButtons::grid);
        if(At==524) Check(A,!Edit.tools.showGrid,TEXT("studio-grid"));
        Toolbar(545,StudioButtons::dimensions);
        if(At==557) Check(A,!Edit.tools.dimensions,TEXT("studio-measures"));
        Toolbar(575,StudioButtons::dimensions);
        Toolbar(594,StudioButtons::grid);
        Toolbar(613,StudioButtons::overview);
        if(At==626) Check(A,Edit.tools.dimensions && Edit.tools.showGrid && Edit.tools.view.zoom==1.,TEXT("studio-center"));
        At-=FMath::Min(192,At-442);
    }
    Select(463,237,429);
    Select(493,303,508);
    Toolbar(528,StudioButtons::view);
    if(At==563) Check(A,Edit.tools.preview && D.floorStyle[0]==2 && D.wallStyle[0]==3,TEXT("studio-3D"));
    if(StudioAngles && At>=564)
    {
        Toolbar(581,StudioButtons::angle(1));
        if(At==608) Check(A,Edit.tools.preview && Edit.tools.yaw==90.,TEXT("studio-side"));
        Toolbar(628,StudioButtons::angle(2));
        if(At==659) Check(A,Edit.tools.yaw==180.,TEXT("studio-rear"));
        Toolbar(680,StudioButtons::angle(3));
        if(At==706) Check(A,Edit.tools.yaw==0. && StudioTilt==29.,TEXT("studio-top"));
        // Pick the ground-floor sofa on the rendered plan and resume the
        // walkthrough via the same room editor buttons used by the player.
        Select(727,1033,550);
        if(At==746) Check(A,!Edit.tools.preview && Edit.page==3 && Edit.tools.selected>=0 &&
            Edit.tools.selected<int(D.apps.size()) && D.apps[Edit.tools.selected].floor==solar::Face::EG,TEXT("studio-3D-pick"));
        Select(768,319,147);
        Toolbar(805,StudioButtons::view);
        Toolbar(837,StudioButtons::angle(0));
        if(At==861) Check(A,Edit.page==2 && Edit.tools.preview && Edit.tools.yaw==0. && StudioTilt==0.,TEXT("studio-front"));
        At-=FMath::Min(302,At-564);
    }
    Select(587,609,693);
    Select(630,369,208);
    Select(668,370,509);
    if(At==682) Check(A,Edit.floor==1 && D.wallStyle[1]==4,TEXT("studio-upstairs"));
    Toolbar(704,StudioButtons::view);
    Select(744,420,147);
    Select(760,415,305);
    Select(784,200,587);
    if(At==797) Check(A,Edit.page==3 && D.apps.size()==31 && D.apps.back().kind==solar::plantKind,TEXT("studio-furniture"));
    Toolbar(819,StudioButtons::undo);
    if(At==837) Check(A,D.apps.size()==30,TEXT("studio-undo"));
    Toolbar(855,StudioButtons::redo);
    if(At==872) Check(A,D.apps.size()==31,TEXT("studio-redo"));
    Select(898,369,258);
    Select(939,200,476);
    if(At==962) Check(A,D.installed==7 && D.apps.size()==32 && D.valid(B) &&
        D.apps[6].floor==Face::OG && DesignLife.scheduledKWh()>3200.,TEXT("studio-power"));
    Toolbar(982,StudioButtons::view); Select(1017,740,694);
    if(At==1040) UE_LOG(LogTemp,Display,TEXT("SolarStudio walls=%d items=%d electric=%d schedule=%.3f"),int(D.walls.size()),int(D.apps.size()),D.installed,DesignLife.scheduledKWh());
    Select(1062,319,147);
    Select(1091,1260,260);
    if(At==1098 || At==1102) Key(EKeys::One);
    if(At==1106) Key(EKeys::Comma);
    if(At==1111) Key(EKeys::Six);
    if(At==1117) Key(EKeys::Enter);
    Select(1153,1260,328);
    if(At==1160) Key(EKeys::One);
    if(At==1164) Key(EKeys::Two);
    if(At==1168) Key(EKeys::Period);
    if(At==1174) Key(EKeys::Four);
    if(At==1178) Key(EKeys::Five);
    if(At==1185) Key(EKeys::Enter);
    if(At==1196) Check(A,D.roomWidth==1160 && D.roomDepth==1245 && D.valid(B),TEXT("studio-measured-size"));
    Toolbar(1223,StudioButtons::view);
    Select(1262,171,208);
    Select(1295,740,693);
    Select(1348,270,667);
    }
}
