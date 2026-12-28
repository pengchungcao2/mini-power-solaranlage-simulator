// Optional cases for ASolarPawn::SetCaptureFrame. These select existing
// controls, not replacement labels or screenshots. Start one run per case:
// -SolarCapture=plan -SolarCheck=Normal|Series|Parallel|Loss|Zendure8|Anker12|Anker16
// -SolarCapture=menu -SolarSettings
// -SolarCapture=phone -SolarSetupMeter
{
    const TCHAR* AcceptanceArgs=FCommandLine::Get();
    FString CheckName=CaptureLabel;
    if(View==solar::photo::View::Plan && (CaptureGroup==2 || FParse::Value(AcceptanceArgs,TEXT("-SolarCheck="),CheckName)))
    {
        const auto IsCase=[&](const TCHAR* Key){ return CheckName.Equals(Key,ESearchCase::IgnoreCase); };
        auto& Fixture=Session.cfg;
        const int Distance=IsCase(TEXT("Zendure8"))?800:IsCase(TEXT("Anker12"))?1200:IsCase(TEXT("Anker16"))?1600:0;
        Fixture=solar::Build{solar::Site::Garden,0,Distance?(Distance==800?3:2):22,Distance?2:4};
        Session.plan(true);
        if(Distance)
        {
            // Choose a legal floor socket, then solve the lateral position
            // from the actual connector, including its height and offset.
            auto& Picker=Session.houseEdit.tools.outlet;
            Picker.begin(Fixture);
            Picker.floor=solar::Face::EG;
            bool FoundRoute=false;
            for(int X=650;X>=200 && !FoundRoute;X-=25)
            for(int Y=-440;Y<=440 && !FoundRoute;Y+=20)
            {
                Picker.draft={Picker.floor,double(X),double(Y)};
                if(!Fixture.design.outletOK(Fixture,Picker.floor,X,Y)) continue;
                Fixture.mount={solar::Face::Ground,Fixture.house().front-90.,double(Y)};
                const auto Start=Fixture.acOrigin(),End=Fixture.homeOutlet(Picker.draft);
                const double Width=Distance-std::abs(Start.x-End.x)-std::abs(Start.z-End.z);
                if(Width<0.) continue;
                Fixture.mount.v+=End.y+Width-Start.y;
                if(Fixture.acLead(Picker.draft).cm>Distance) Fixture.mount.v-=1.e-8;
                const auto Cable=Fixture.acLead(Picker.draft);
                if(std::abs(Cable.cm-Distance)>1.e-6 || !Fixture.layoutOK() || !(Fixture.wireLength()>0.)) continue;
                using LeadStatus=solar::aclead::State;
                FoundRoute=Picker.valid(Fixture)==(Distance<=1500) &&
                    (Distance==800?Cable.state==LeadStatus::Unavailable && !Cable.cents:
                     Distance==1200?Cable.state==LeadStatus::Purchase && Cable.cents==solar::aclead::item10108:
                     Cable.state==LeadStatus::TooLong && Cable.shortenCm()==100);
                if(FoundRoute)
                    UE_LOG(LogTemp,Display,TEXT("SolarCheck %s unit=%d cm=%.4f cents=%d shorten=%d valid=%d"),
                        *CheckName,Fixture.unit,Cable.cm,Cable.cents,Cable.shortenCm(),int(Picker.valid(Fixture)));
            }
            if(!FoundRoute) { StopCapture(TEXT("AC route not found.")); return; }
        }
        else
        {
            const bool LossCase=IsCase(TEXT("Loss"));
            const int Mode=IsCase(TEXT("Normal"))?0:IsCase(TEXT("Series")) || LossCase?1:IsCase(TEXT("Parallel"))?2:-1;
            Session.wiring=true;
            Session.selected=LossCase?1:0;
            Session.inputStudy=Mode;
            if(Mode<0 || !Session.canStudy() || !Fixture.layoutOK() || !(Fixture.wireLength()>0.) ||
               !Fixture.acLeadsFit(Fixture.outletAnchor()))
            { StopCapture(TEXT("Invalid MPPT fixture.")); return; }
            auto Spec=Fixture.spec();
            Spec.inputs=Session.inputPlan();
            const auto& Inputs=Spec.inputs;
            if(Inputs.reason(0)!=(Mode==0?"ok":Mode==1?"window":"shortCircuit") ||
               Inputs.unsafe()!=(Mode==2) || Inputs.channel[Session.selected]!=0)
            { StopCapture(TEXT("Unexpected MPPT result.")); return; }
            const auto Annual=solar::energy::inputYear(Spec,Fixture.column(Session.meter.policy));
            if(Annual.discourage()!=(Mode==1)) { StopCapture(TEXT("Unexpected annual loss.")); return; }
            UE_LOG(LogTemp,Display,TEXT("SolarCheck %s unit=%d panel=%d series=%d parallel=%d unsafe=%d lossPct=%.3f"),
                *CheckName,Fixture.unit,Fixture.panel,Inputs.wiring(0).series,Inputs.wiring(0).parallel,
                int(Inputs.unsafe()),100.*Annual.fraction());
        }
    }
    if(Shot==8 && (CaptureLabel==TEXT("10-settings") || FParse::Param(AcceptanceArgs,TEXT("SolarSettings"))))
    {
        SettingsOpen=true;
        SettingsRow=0;
    }
    if(Shot==18 && (CaptureLabel==TEXT("09-meter") || FParse::Param(AcceptanceArgs,TEXT("SolarSetupMeter"))))
    {
        // Match the final meter page in the Wohnlicht acceptance set.
        Session.phone=false;
        Session.step=solar::Step::Check;
        Session.smartPage=3;
        if(!Session.meterPending()) { StopCapture(TEXT("Meter setup not available.")); return; }
    }
}
