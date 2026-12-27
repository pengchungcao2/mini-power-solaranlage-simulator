// Left-hand material palette and the two storey-specific toolboxes.
const TCHAR* Fields[]={TEXT("Fassade"),TEXT("Fassadenfarbe"),TEXT("Dachfarbe"),TEXT("Fensterrahmen"),
                       TEXT("Boden"),TEXT("Innenwände")};
const TCHAR* Finishes[][6]={
    {TEXT("Bestand"),TEXT("Feinputz"),TEXT("Klinker"),TEXT("Holzschalung"),TEXT("Faserzement"),TEXT("Fachwerk")},
    {TEXT("Natur"),TEXT("Kalkweiß"),TEXT("Sand"),TEXT("Rot"),TEXT("Salbei"),TEXT("Schiefergrau")},
    {TEXT("Bestand"),TEXT("Tonrot"),TEXT("Rotbraun"),TEXT("Anthrazit"),TEXT("Schieferblau"),TEXT("Naturbraun")},
    {TEXT("Bestand"),TEXT("Weiß"),TEXT("Anthrazit"),TEXT("Eiche"),TEXT("Tannengrün"),TEXT("Bordeaux")},
    {TEXT("Eiche"),TEXT("Esche"),TEXT("Nussbaum"),TEXT("Kalkstein"),TEXT("Schiefer"),TEXT("Terrakotta")},
    {TEXT("Leinen"),TEXT("Kreide"),TEXT("Sand"),TEXT("Salbei"),TEXT("Rauchblau"),TEXT("Ton")}
};
auto Samples=[&](int Field,int Value)
{
    const int OriginalWall=B.balcony()?0xe9ded2:B.roof() || B.wall()?0xe6dfd0:0xefe6d4;
    const int OriginalRoof=B.site==solar::Site::Flat?0xafaead:B.tile() || B.wall()?0x9f4f34:0x454954;
    const auto Seam=rgb(0x102537,.42f);
    int Detail=Value;
    for(int I=0;I<6;++I)
    {
        const auto R=hp::sample(I,Field);
        const bool Over=R.hit(HotX,HotY);
        if(Over) Detail=I;
        const int Tone=Field==0?solar::exterior::wall(I,0,OriginalWall):
            Field==1?solar::exterior::wall(Plan.material,I,OriginalWall):
            Field==2?solar::exterior::roof(I,OriginalRoof):Field==3?solar::exterior::frame(I):
            Field==4?solar::interior::floorTones[I]:solar::interior::wallTones[I];
        Round(R.x,R.y,R.w,R.h,8,I==Value?Mint:Over?Snow:Edge);
        Round(R.x+2,R.y+2,R.w-4,R.h-4,6,Ink);
        Round(R.x+4,R.y+4,R.w-8,R.h-8,5,rgb(Tone));
        if(Field==0 && I==2)
        {
            for(int J=0;J<4;++J)
            {
                const float V=R.y+5+J*10.f;
                if(J) Line(R.x+4,V,R.x+54,V,1.4f,Seam);
                for(int K=0;K<2;++K)
                {
                    const float U=R.x+14+(J%2)*10+20*K;
                    Line(U,V,U,V+10,1.4f,Seam);
                }
            }
        }
        if((Field==0 && I==3) || (Field==4 && I<3))
            for(int J=1;J<6;++J) Line(R.x+5+J*8,R.y+5,R.x+5+J*8,R.y+R.h-5,1.1f,Seam);
        if(Field==0 && I==4)
        {
            Line(R.x+4,R.mid(),R.x+54,R.mid(),1.4f,Seam);
            Line(R.center(),R.y+4,R.center(),R.y+45,1.4f,Seam);
        }
        if(Field==0 && I==5)
        {
            const auto Wood=rgb(solar::exterior::oak);
            Line(R.x+5,R.y+6,R.x+53,R.y+43,4.f,Wood);
            Line(R.x+5,R.y+43,R.x+53,R.y+6,4.f,Wood);
            Line(R.center(),R.y+4,R.center(),R.y+45,4.f,Wood);
        }
        if(I==Value)
        {
            const float X=R.x+R.w-13,Y=R.y+R.h-13;
            Round(X-9,Y-9,18,18,9,Ink);
            Line(X-4,Y,X-1,Y+3,2.f,Mint);
            Line(X-1,Y+3,X+5,Y-4,2.f,Mint);
        }
    }
    const float Y=hp::sample(0,Field).y-25;
    Label(76,Y,Fields[Field],18,Snow,173);
    Label(263,Y,Finishes[Field][Detail],18,Value==Detail?Mint:Gold,201);
};
if(!Inside)
{
    Samples(0,Plan.material);
    Samples(1,Plan.facade);
    Samples(2,Plan.roof);
    Samples(3,Plan.frame);
    Button(hp::outsideReset,TEXT("Außenansicht zurücksetzen"),false,
           !Plan.material && !Plan.facade && !Plan.roof && !Plan.frame);
}
else
{
    Button(hp::storey(0),TEXT("Erdgeschoss"),!Storey,!B.has(solar::Face::EG));
    Button(hp::storey(1),TEXT("Obergeschoss"),Storey==1,!B.has(solar::Face::OG));
    if(Rooms)
    {
        Button(hp::draw,Editor.drawing?TEXT("Zeichnen beenden"):TEXT("+ Wand zeichnen"),Editor.drawing);
        Button(hp::snap,Editor.snap?TEXT("Einrasten   10 cm"):TEXT("Einrasten   aus"),Editor.snap);
        Label(76,291,TEXT("Wände dieser Etage"),17,Soft,340);
        const TCHAR* Layouts[]={TEXT("Klassisch"),TEXT("Offen"),TEXT("Versetzt")};
        for(int I=0;I<3;++I)
        {
            const auto R=hp::preset(I);
            Round(R.x,R.y,R.w,R.h,8,Panel);
            Hover(R.x,R.y,R.w,R.h,8);
            const float U=R.center()-23,V=R.y+8;
            Box(U,V,46,22,Soft); Box(U+2,V+2,42,18,Panel);
            Box(U+2,V+8,42,2,Soft);
            Box(U+(I==2?25:22),V+1,2,7,Soft);
            if(I!=1) Box(U+(I==2?23:22),V+10,2,I==2?8.f:10.f,Soft);
            if(I==2) Box(U+1,V+14,11,2,Soft);
            Label(R.center(),R.y+34,Layouts[I],17,Snow,R.w-8,true);
        }
        Samples(4,Plan.floorStyle[Storey]); Samples(5,Plan.wallStyle[Storey]);
        Label(76,538,TEXT("Alle Etagen zurücksetzen"),16,Soft,353);
        Button(hp::indoorReset,TEXT("Wände & Möbel"));
        Button(hp::classic,TEXT("Gesamter Innenraum"));
    }
    else
    {
        Button(hp::catalogue,TEXT("Möbel"),Editor.furniture);
        Button(hp::electric,TEXT("Elektrogeräte"),!Editor.furniture);
        const int Group=Editor.furniture?Editor.furniturePage:Editor.category;
        if(Editor.furniture)
            Counter(hp::category,FString::Printf(TEXT("%s   %d/%d"),hp::furnitureSections[Group],
                Group+1,solar::furniturePages));
        else Counter(hp::category,solarhome::categories[Editor.category]);
        for(int I=0;I<(Editor.furniture?solar::furnitureRows:solar::roomRows);++I)
        {
            const int Kind=solar::roomKindAt(Group,I,Editor.furniture);
            if(Kind<0) continue;
            const auto& Model=solar::catalogue[Kind];
            const auto R=hp::object(I,Editor.furniture);
            const bool Armed=Editor.grip==solar::HouseTools::Grip::AddApp && Editor.app.kind==Kind;
            Round(R.x,R.y,R.w,R.h,6,Armed?Teal:Panel);
            Hover(R.x,R.y,R.w,R.h,6);
            Label(R.x+12,R.mid()-9,solarhome::names[Kind],17.5f,Snow,222);
            const auto Info=Editor.furniture?FString::Printf(TEXT("%.0f × %.0f cm"),Model.width,Model.depth):
                FString::Printf(TEXT("%d W"),Model.watts);
            Label(R.x+239,R.mid()-8,Info,16,Soft,107);
            Line(R.x+362,R.mid(),R.x+374,R.mid(),2.f,Mint);
            Line(R.x+368,R.mid()-6,R.x+368,R.mid()+6,2.f,Mint);
        }
    }
}
