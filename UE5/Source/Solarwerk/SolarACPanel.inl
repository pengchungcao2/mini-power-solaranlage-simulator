// Draw only the guide. The plug, cable and socket are rendered in 3D.
const auto& Connection=G.ac;
const bool Pro=G.acProfessional(),Trade=G.acUpgrade(),Testing=Connection.seated();
const auto AccentAC=Connection.failed || Connection.offAxis?Warn:Testing?Mint:Gold;
const auto Title=Testing?TEXT("Selbsttest läuft"):Pro?TEXT("Netzanschluss durch den Fachbetrieb"):
    TEXT("AC-Stecker mit der Haussteckdose verbinden");
Round(169,36,1102,100,14,Ink);
Label(199,53,Trade && G.upgrade.offer.addAC()?TEXT("AC-Speicher   ·   Letzter Schritt"):
    Trade?TEXT("Gerätetausch   ·   Letzter Schritt"):TEXT("Montage   ·   Letzter Schritt"),18,Mint,520);
Typeface(198,79,Title,29,Snow,684,false,1);
const float Progress=float(Testing?Connection.test:Connection.slide);
const auto State=Testing?TEXT("Selbsttest"):Pro?TEXT("Freigabe"):TEXT("Steckweg");
Label(932,61,State,18,Soft,155);
Label(1144,59,FString::Printf(TEXT("%d %%"),int(Progress*100.f)),21,AccentAC,90,true);
Round(932,95,278,8,4,Edge);
if(Progress>0.f) Round(932,95,std::max(8.f,278.f*Progress),8,4,AccentAC);

if(!Testing)
{
    const solar::ACFrame Lens(PlayerView->WorkView);
    const double Grip=solar::acview::x(Connection.slide);
    const auto At=Lens.project(Grip),End=Lens.project(solar::acview::x(1.));
    const float GripX=float(At.x),GripY=float(At.y),EndX=float(End.x),EndY=float(End.y);
    const auto HoverPoint=Lens.unproject(HotX,HotY);
    const auto Tone=Connection.offAxis?Warn:Connection.dragging || Connection.hit(HoverPoint.x,HoverPoint.y)?Mint:Gold;
    // The open corners leave the physical connector and its pins visible.
    for(int I:{-1,1}) for(int J:{-1,1})
    {
        const auto Corner=Lens.project(Grip+I*103.);
        const auto Tip=Lens.project(Grip+I*81.);
        const float X=float(Corner.x),Y=float(Corner.y)+J*83.f;
        Line(X,Y,float(Tip.x),float(Tip.y)+J*83.f,3.f,Tone);
        Line(X,Y,X,Y-J*22.f,3.f,Tone);
    }
    if(EndX-GripX>62.f)
    {
        const float Y=EndY-127.f;
        Line(GripX,GripY-127.f,EndX,Y,6.f,OnAccent);
        Line(GripX,GripY-127.f,EndX,Y,2.4f,Tone);
        for(int I:{-1,1})
        {
            Line(EndX-12,Y+I*8.f,EndX,Y,6.f,OnAccent);
            Line(EndX-12,Y+I*8.f,EndX,Y,2.4f,Tone);
        }
    }
    const float Socket=float(Lens.project(solar::acview::socketX).x);
    if(Connection.slide<.58 && Socket-GripX>209.f)
    {
        Round(GripX-92,545,184,39,9,Ink);
        Label(GripX,553,Pro?TEXT("Schieber"):TEXT("AC-Stecker"),19,Tone,170,true);
        Round(Socket-108,545,216,39,9,Ink);
        Label(Socket,553,Pro?TEXT("Verriegelung"):TEXT("Haussteckdose"),19,Snow,206,true);
    }
}
Round(169,629,1102,150,14,Ink);
const auto Prompt=Connection.failed?TEXT("Anschluss nicht bestätigt. Bitte erneut ansetzen."):
    Connection.offAxis?TEXT("Zurück auf die markierte Höhe ziehen."):
    Testing?Trade?TEXT("Speicher und Smart Meter werden im Spiel geprüft."):
        TEXT("Die Simulation prüft die Verbindung. Die Solar-App öffnet sich anschließend."):
    Pro?TEXT("Den markierten Schieber mit der Maus nach rechts ziehen."):
        TEXT("Den Stecker mit der Maus greifen und nach rechts in die Steckdose ziehen.");
Typeface(720,650,Prompt,23,AccentAC,1042,true,1);
Label(720,689,Testing?TEXT("Bitte warten   ·   Der Test endet automatisch"):
    TEXT("Pfeiltasten   Stecker bewegen     Esc   Zurücksetzen     Rechts ziehen   Drehen     Rad   Zoom     F   Mitte"),
    18,Snow,1042,true);
Box(202,723,1036,1,Edge);
Label(720,739,Pro?TEXT("Schema im Spiel   ·   Netzanschluss und Inbetriebnahme durch einen Elektrofachbetrieb."):
    TEXT("Spielsimulation   ·   Anschluss und Inbetriebnahme richten sich nach Gerät und Installation."),
    17,Soft,1042,true);
