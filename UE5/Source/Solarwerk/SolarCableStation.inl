void ASolarHUD::CableStation(const ASolarPawn& PlayerView)
{
    using namespace solarui;
    using Bench=solar::CableBench;
    const auto& G=PlayerView.Session;
    const auto& Work=G.bench;
    const auto& Plan=G.receipt.schedule;
    const int S=Work.phase;
    const int Reel=Plan.cutRoll[0];
    const auto Red=rgb(0xed534b),Copper=rgb(0xffaf68),Steel=rgb(0x9cadbd),Body=rgb(0x12202b);
    const TCHAR* Steps[]={TEXT("Werkzeug"),TEXT("Zuschnitt"),TEXT("Leitungsende"),TEXT("Crimp"),TEXT("Gehäuse"),TEXT("Prüfung")};
    const TCHAR* Heads[]={TEXT("Werkzeug für 6 mm² prüfen"),TEXT("Rote Leitung ablängen"),
        TEXT("Ein Kabelende vorbereiten"),TEXT("Einen Kontakt crimpen"),TEXT("Crimp und Gehäuse prüfen"),TEXT("Sitz des Kontakts prüfen")};
    const TCHAR* Buttons[]={TEXT("E   Werkzeug bereitstellen"),TEXT("E   Nach Plan schneiden"),
        TEXT("E   Ende abisolieren"),TEXT("E halten   ·   Zange schließen"),TEXT("E   Prüfen und einsetzen"),TEXT("E   Prüfen und ans Team geben")};
    DrawRect(Dim,0,0,float(Canvas->SizeX),float(Canvas->SizeY));
    Box(148,68,1144,675,Ink);
    Label(192,97,TEXT("Kabelwerkstatt"),32,Snow,494);
    Label(744,109,TEXT("NEUT   /   6 mm²       ·       Stäubli MC4-Evo 2"),20,Mint,505);
    for(int I=0;I<6;++I)
    {
        const float X=192.f+178.f*I;
        Round(X,158,164,5,2,I<S?Mint:I==S?Gold:Sub);
        Label(X,176,FString::Printf(TEXT("%02d   %s"),I+1,Steps[I]),17,I==S?Gold:I<S?Snow:Soft,162);
    }

    // Close-up schematic. Only the first red end is interactive. The four
    // contacts per DC pair remain on the material bill and in the schedule.
    Round(192,224,502,345,15,Panel);
    Label(219,248,FString::Printf(TEXT("%s 1   /   Rot   ·   %s m"),G.cfg.stringInverter()?TEXT("Strang"):TEXT("DC-Weg"),
        *Num(Plan.cutCm[0]*.01,2)),21,Snow,449);
    for(int I=0;I<=22;++I) Box(222.f+I*20.f,531,I%5?1.f:2.f,I%5?7.f:15.f,Edge);
    const bool OnRoll=S<=Bench::Cut;
    const bool Covered=S==Bench::Test;
    const float CY=402.f;
    if(OnRoll)
    {
        for(float R=93;R>=26;R-=7)
        {
            Round(326-R,CY-R,2*R,2*R,R,rgb(0x9f252c));
            Round(327-R,CY-R+1,2*R-3,2*R-3,R-1.5f,Red);
        }
        Round(292,CY-34,68,68,34,Steel); Round(301,CY-25,50,50,25,Panel);
        Box(326,474,313,16,Red); Box(326,477,313,3,rgb(0xff9383));
        if(S==Bench::Cut)
        {
            for(float D:{-1.f,1.f})
            {
                Line(511+D*58,317,511,406,18,Steel);
                Line(511+D*58,317,511+D*18,380,23,Gold);
                Line(511,406,511-D*34,495,14,Snow);
            }
            Round(495,390,32,32,16,Body); Round(502,397,18,18,9,Steel);
        }
        else
        {
            Round(459,320,191,102,12,Sub);
            for(int I=0;I<3;++I)
            {
                const float X=475.f+I*57;
                Round(X,338,45,43,6,I==1?Gold:Steel);
                Round(X+11,331,23,23,11,Sub);
                Label(X+22,389,I==0?TEXT("4"):I==1?TEXT("6"):TEXT("10"),17,Snow,41,true);
            }
        }
    }
    else
    {
        Round(239,CY-16,246,32,6,Red); Box(245,CY-11,226,5,rgb(0xff9f8d));
        if(S==Bench::Strip)
        {
            Box(486,CY-16,93,32,Red);
            for(float D:{-1.f,1.f})
            {
                Round(477,CY+D*43-18,24,36,4,Steel);
                Line(489,CY+D*24,489,CY+D*17,4,Snow);
            }
        }
        else
        {
            for(int I=-2;I<=2;++I) Line(485,CY+I*3,576,CY+I*3,2.4f,Copper);
            const float Press=S==Bench::Crimp?float(Work.pressure):1.f;
            const float Size=20.f-9.f*Press;
            Round(502,CY-Size,51,2*Size,4,Gold); Box(553,CY-10,63,20,Steel); Box(557,CY-8,56,4,Snow);
            if(S==Bench::Crimp)
            {
                for(float D:{-1.f,1.f})
                {
                    const float Jaw=CY+D*(60.f-34.f*Press);
                    Line(413,CY+D*(82.f-47.f*Press),528,Jaw,17,Steel);
                    Line(339,CY+D*(101.f-58.f*Press),435,CY+D*(79.f-48.f*Press),23,Red);
                    Round(495,Jaw-15,66,30,5,Body); Round(507,Jaw-15,42,30,4,Steel);
                }
                Round(212,554,461,6,3,Sub); Round(212,554,461*Press,6,3,Mint);
            }
            else if(Covered)
            {
                Round(439,CY-34,145,68,12,Body); Round(562,CY-25,62,50,7,Body);
                for(int I=0;I<6;++I) Box(448.f+I*12,CY-33,5,66,rgb(0x384950));
                Box(530,CY-36,10,72,Steel);
                Box(618,CY-10,43,20,Red); Box(634,CY-10,6,20,Snow);
                Line(515,316,532,332,6,Mint); Line(532,332,561,301,6,Mint);
            }
            else
            {
                Round(497,353,64,5,2,Mint); Round(497,446,64,5,2,Mint);
            }
        }
    }
    Label(744,233,Heads[S],29,Snow,500);
    if(S==Bench::Tools)
    {
        Label(744,305,TEXT("Kabelschere und Abisolierzange"),21,Soft,502);
        Label(744,345,TEXT("Crimpzange mit passendem Einsatz und Locator"),21,Soft,502);
        Label(744,385,TEXT("Montageschlüssel, Drehmomentschlüssel und Prüfstift"),21,Soft,502);
        Label(744,444,TEXT("Crimpbereich für NEUT 6 mm²"),18,Mint,502);
        constexpr int Sizes[]={4,6,10};
        for(int I=0;I<3;++I)
        {
            const auto R=solarfront::cableDie(I);
            Chip(R.x,R.y,R.w,R.h,FString::Printf(TEXT("%d    %d mm²"),I+1,Sizes[I]),false,Work.die==Sizes[I]);
        }
        if(Work.die!=6) Label(744,550,TEXT("Falscher Bereich. Mit 2 auf 6 mm² wechseln."),18,Warn,502);
    }
    else
    {
        const TCHAR* Help[]={TEXT(""),TEXT("Die Kabelschere folgt dem bezahlten Zuschnitt."),
            TEXT("Die Abisolierzange bereitet das Ende vor."),TEXT("Halte E oder die Maustaste bis zum Anschlag."),
            TEXT("Sichtprüfung und Einsetzen ins Gehäuse."),TEXT("Prüfstift und Verschraubung im Spiel prüfen.")};
        Label(744,298,Help[S],21,Soft,502);
        Box(744,354,502,1,Edge);
        Label(744,377,FString::Printf(TEXT("Rollensatz %d    ·    Rot und Schwarz je %d m"),Reel+1,Plan.rollM[Reel]),20,Snow,502);
        Label(744,420,FString::Printf(TEXT("Rot   /   %s m %s"),*Num(Plan.remaining(0,S>Bench::Cut)*.01,2),
            S>Bench::Cut?TEXT("nach diesem Schnitt"):TEXT("vor dem Schnitt")),20,Mint,502);
        const int Pairs=solarbranch::connectors(G.receipt);
        Label(744,478,Pairs?FString::Printf(TEXT("Auftrag   /   %d DC-Wege   ·   %d MC4-Paare"),Plan.runs,Pairs):
            FString::Printf(TEXT("Auftrag   /   %d DC-Wege"),Plan.runs),19,Soft,502);
        if(G.cfg.groupedPV())
            Label(744,505,FString(TEXT("Y-Paare (+/−) am Modul   ·   "))+solarbranch::pairs(G.cfg.branchPairs(2),G.cfg.branchPairs(3)),17,Mint,502);
        if(S==Bench::Crimp) Label(744,533,TEXT("Einmal drücken und halten. Loslassen setzt zurück."),18,Gold,502);
    }
    Label(192,607,TEXT("Du fertigst nur ein Kabelende."),22,Snow,485);
    Label(192,642,G.cfg.groupedPV()?TEXT("Erst die Y-Paare am Modul, dann vier Wege zum Gerät."):
        TEXT("Danach steckst du die Leitungen am Gerät ein."),18,Soft,492);
    const auto R=solarfront::cableAction;
    const bool Valid=S!=Bench::Tools || Work.die==6;
    Chip(R.x,R.y,R.w,R.h,Buttons[S],Valid);
    Label(192,693,TEXT("Nur eine Spielsimulation. Reale Montage durch Fachkräfte nach Herstellerangaben."),17,Soft,1055);
}
