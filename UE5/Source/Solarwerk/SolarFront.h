#pragma once
#include "CoreMinimal.h"
#include "SolarMax.h"
namespace solar { struct Build; }

// Both hit testing and rendering use the same letterboxed 1440 × 810 coordinates.
namespace solarfront
{
struct Rect
{
    float x,y,w,h;
    // Follows the dock plan below, like the HUD primitives that draw it.
    bool hit(float X,float Y) const;
    float center() const { return x+w*.5f; }
    float mid() const { return y+h*.5f; }
};
// High-resolution density. The cards of a docked screen are drawn smaller
// and pulled towards their window corner, so a 1080p window shows type at
// the size of the art-direction mock. A window 810 px tall or less keeps the
// 1.008 size. A group is a region of the 1440 x 810 layout with the corner
// (ax, ay) it hangs from. The HUD primitives and Rect::hit look a shape up by
// its centre, so layout code and replays keep their coordinates.
struct DockGroup { float x0,y0,x1,y1,ax,ay; };
struct DockPlan
{
    int count=0;
    DockGroup groups[6]{};
    float scale=1.f,left=0.f,top=0.f,right=1440.f,bottom=810.f;
    int find(float X,float Y) const
    {
        if(scale>.999f) return -1;
        for(int I=0;I<count;++I)
            if(X>=groups[I].x0 && X<groups[I].x1 && Y>=groups[I].y0 && Y<groups[I].y1) return I;
        return -1;
    }
    void place(int G,float& X,float& Y) const
    {
        const auto& D=groups[G];
        X=left+D.ax*(right-left)+scale*(X-D.ax*1440.f);
        Y=top+D.ay*(bottom-top)+scale*(Y-D.ay*810.f);
    }
};
inline DockPlan dockPlan;
inline float dockScale(float W,float H)
{
    const float Tall=FMath::Min(W/1440.f,H/810.f)*810.f;
    return FMath::Clamp(1.f-(Tall-810.f)/270.f*.22f,.78f,1.f);
}
inline bool Rect::hit(float X,float Y) const
{
    float U=x,V=y,S=1.f;
    if(const int G=dockPlan.find(x+w*.5f,y+h*.5f);G>=0) { dockPlan.place(G,U,V); S=dockPlan.scale; }
    return X>=U && X<U+w*S && Y>=V && Y<V+h*S;
}
// Keep the action IDs used by existing captures. The list order also
// determines keyboard focus, including wraparound above Free Play.
constexpr int menuLibrary=4,menuCount=5;
constexpr int menuActions[menuCount]={0,1,3,menuLibrary,2};
constexpr int menuOrder(int I)
{
    for(int K=0;K<menuCount;++K) if(menuActions[K]==I) return K;
    return 0;
}
constexpr Rect classicEntry(int I) { return {76,394.f+66.f*menuOrder(I),378,57}; }
static_assert(menuOrder(menuLibrary)+1==menuOrder(2));
// Home screen in the art-direction layout. Lengths are in em. 86 em span a
// 1920 px wide window, so one em is 22.3 px there. A smaller window keeps at
// least 78 % of that size and shows less of the scene instead of shrinking
// the type. Every group hangs from a window corner, also at 4:3. The
// rectangles stay in the letterboxed 1440 x 810 frame used by the pointer,
// and may lie outside it. -SolarClassicHome brings back the 1.008 layout.
struct HomeLayout
{
    bool modern=true;
    float em=16.744f;
    float left=0.f,top=0.f,right=1440.f,bottom=810.f;
    Rect card{},entry[menuCount]{},quick{},load{},quote{},info{},quit{},bar{},settings{},station{},songs{},language{};
};
inline HomeLayout planHome(float W,float H,bool Classic)
{
    HomeLayout L;
    L.modern=!Classic;
    if(W<1.f || H<1.f) return L;
    const float Frame=FMath::Min(W/1440.f,H/810.f);
    L.left=720.f-W*.5f/Frame; L.right=720.f+W*.5f/Frame;
    L.top=405.f-H*.5f/Frame;  L.bottom=405.f+H*.5f/Frame;
    const float Scale=FMath::Max(FMath::Min(W/1920.f,H/1080.f),.78f);
    // Keep the title, fifth action and footer separate on smaller windows.
    const float E=L.em=FMath::Min(Scale*1920.f/86.f/Frame,
        FMath::Min((L.bottom-L.top)/41.f,(L.right-L.left)/56.f));
    const float X=L.left+3.f*E;
    const float ScreenHeight=L.bottom-L.top;
    const float BottomGap=FMath::Clamp(ScreenHeight-37.f*E,6.35f*E,8.2f*E);
    const float CardSpace=.87f*ScreenHeight-11.65f*E-BottomGap;
    const float RowUnit=FMath::Min(E,CardSpace/(2.4f+3.42f+(menuCount-1)*3.647f));
    const float First=3.42f*RowUnit,Row=3.147f*RowUnit,Gap=.5f*RowUnit;
    L.card={X,0.f,25.f*E,2.4f*RowUnit+First+(menuCount-1)*(Row+Gap)};
    L.card.y=L.bottom-BottomGap-L.card.h;
    for(int I=0;I<menuCount;++I)
    {
        const int K=menuOrder(I);
        L.entry[I]={X+1.3f*E,L.card.y+1.2f*RowUnit+(K?First+Gap+(K-1)*(Row+Gap):0.f),22.4f*E,K?Row:First};
    }
    L.quick={L.left+29.5f*E,L.bottom-12.4f*E,19.f*E,4.2f*E};
    const float Foot=L.bottom-4.9f*E;
    L.load={X,Foot,11.8f*E,2.3f*E};
    L.quote={X+12.4f*E,Foot,11.8f*E,2.3f*E};
    L.quit={L.right-11.8f*E,Foot,8.8f*E,2.3f*E};
    L.info={L.quit.x-14.4f*E,Foot,13.8f*E,2.3f*E};
    L.bar={L.right-30.5f*E,L.top+2.f*E,27.5f*E,2.3f*E};
    const float Y=L.bar.y+.25f*E,Tall=1.8f*E;
    L.settings={L.bar.x+.25f*E,Y,9.f*E,Tall};
    L.station={L.settings.x+L.settings.w+.25f*E,Y,2.1f*E,Tall};
    L.songs={L.station.x+L.station.w,Y,9.4f*E,Tall};
    L.language={L.songs.x+L.songs.w+.25f*E,Y,6.f*E,Tall};
    return L;
}
inline HomeLayout homeLayout;
inline Rect entry(int I) { return homeLayout.modern?homeLayout.entry[I]:classicEntry(I); }
constexpr Rect loadFromHome{76,735,378,48};
constexpr Rect parkLaunch{474,735,315,48};
constexpr Rect quitHome{1220,735,182,48};
constexpr Rect archiveQuick{474,660,315,60};
static_assert(classicEntry(2).y+classicEntry(2).h+10<loadFromHome.y);
inline Rect homeLoad() { return homeLayout.modern?homeLayout.load:loadFromHome; }
inline Rect homeQuit() { return homeLayout.modern?homeLayout.quit:quitHome; }
inline Rect homeQuick() { return homeLayout.modern?homeLayout.quick:archiveQuick; }
constexpr Rect archiveBack{200,744,225,46},archiveExit{1015,744,225,46};
constexpr Rect archiveTitle{200,157,602,51},archiveAccept{816,157,229,51},archiveCancel{1058,157,182,51};
constexpr Rect archiveRow(int I){return {197,282.f+45.f*I,1046,42};}
constexpr Rect archiveWrite(int I){return {778,285.f+45.f*I,160,36};}
constexpr Rect archiveRead(int I){return {951,285.f+45.f*I,160,36};}
constexpr Rect archiveName(int I){return {1124,285.f+45.f*I,113,36};}
constexpr Rect back{53,37,48,48};
constexpr Rect resume{514,360,412,53},leave{514,424,412,50};
constexpr Rect skipFreight{1022,43,376,54};
constexpr Rect carton(int I) { return {38.f+I*204.f,703,195,57}; }
constexpr Rect unpackNext{1068,703,332,57},unpackReset{1145,38,254,48};
constexpr Rect cableAction{744,604,502,64};
constexpr Rect linkAction{776,697,370,60};
constexpr Rect cableDie(int I){ return {744.f+172.f*I,485,158,51}; }
constexpr Rect contents(int I) { return {48,208.f+I*41.f,349,38}; }
constexpr Rect sheet{52,106,436,614};
constexpr Rect go{76,640,388,55};
constexpr Rect quickHouse{76,640,172,55},customHouse{258,640,206,55};
constexpr Rect house(int I) { return {76.f+198*(I%2),207.f+49*(I/2),190,42}; }
constexpr Rect job(int I) { return {76.f+198*(I%2),194.f+37*(I/2),190,32}; }
constexpr Rect place{76,335,190,43}, city{274,335,190,43};
constexpr Rect height{76,411,190,43}, heading{274,411,190,43};
constexpr Rect funds{76,497,388,28}, block{76,553,388,48};
// Scenery of the neighbourhood on the location sheet: Lindenallee and
// Streuobstwiese, between the surroundings switch and the start buttons.
constexpr Rect scenery(int I) { return {76.f+198*I,605,190,31}; }
constexpr Rect panel{76,228,388,48}, count{76,314,190,44}, angle{274,314,190,44}, device{76,400,388,48};
constexpr Rect equipmentRear{1009,426,378,54};
constexpr Rect stationChoice(int I,int Panels=4)
{
    if(I==6 || I==7) return {1138.f+117.f*(I-6),495,111,32};
    return {1021.f+(Panels>8?173.f:117.f)*(I%3),531.f+43*(I/3),Panels>8?168.f:111.f,38};
}
// Keep the full arrow selector and its compact shortcuts on the same
// quantity rules. The two HIT variants track the array's nameplate power.
struct DeviceMenu
{
    int options[14]{}, size=0;
    static constexpr int shortcutCount=8;
    int shortcut[shortcutCount]{-1,-1,-1,-1,-1,-1,-1,-1};
    DeviceMenu(int Count,int Hit,int FlexUnit=-1)
    {
        auto Add=[&](int Unit){ options[size++]=Unit; };
        if(Count<=4)
        {
            if(Count<=2) Add(0);
            for(int Unit=1;Unit<=7;++Unit) Add(Unit);
            Add(16); Add(17);
            if(Count==4) { Add(18); Add(19); }
            Add(23);
            if(Count<4) { shortcut[0]=3; shortcut[1]=23; }
            if(Count<=2 && FlexUnit>=0) { Add(FlexUnit); shortcut[2]=FlexUnit; }
        }
        else
        {
            if(Count<=8) Add(18);
            if(Count<=6) Add(19);
            if(Count<=8) Add(2);
            if(Count<=12) { Add(4); Add(16); }
            Add(Hit); Add(Hit+4);
            if(Count>=12)
            {
                for(int Unit=26;Unit<=29;++Unit) Add(Unit);
                Add(20); Add(21);
            }
        }
        if(Count>=4 && Count<=8)
        {
            Add(22); Add(24);
            shortcut[6]=22; shortcut[7]=24;
        }
        if(Count>=4 && Count<=12)
        {
            shortcut[0]=4; shortcut[1]=16;
            if(Count<=8)
            {
                shortcut[2]=2; shortcut[3]=18;
                if(Count<=6) shortcut[4]=19;
                if(Count==4) shortcut[5]=17;
            }
        }
        if(Count>=12)
        {
            shortcut[0]=26; shortcut[1]=27;
            shortcut[3]=28; shortcut[4]=29;
        }
        if(solar::maxbank::accepts(Count))
        {
            Add(solar::solarbankMaxUnit);
            shortcut[Count==8?4:6]=solar::solarbankMaxUnit;
        }
    }
    int slot(int Unit) const
    {
        for(int I=0;I<size;++I) if(options[I]==Unit) return I;
        return -1;
    }
    int next(int Unit,int By) const
    {
        return options[(FMath::Max(0,slot(Unit))+By%size+size)%size];
    }
    int fit(int Unit,int Count,int Hit,bool WithBattery) const
    {
        if(slot(Unit)>=0) return Unit;
        // Switch incompatible one- and two-panel fence heads with the panel count.
        if(Count<=2 && shortcut[2]>=0 && !WithBattery) return shortcut[2];
        if(Count>=12) return WithBattery?28:26;
        if(Count<=4) return Unit==18 || Unit==19?17:WithBattery?2:1;
        if(Count<=12 && (Unit<8 || Unit>=16))
            return Count>8?4:WithBattery?2:18;
        return Hit+(WithBattery?4:0);
    }
};
constexpr Rect shellWidth{1012,664,174,42},shellDepth{1198,664,174,42},shellReset{1255,576,117,36};
constexpr Rect gardenDepth{1012,737,174,40};
constexpr Rect locationTilt(bool withGarden) { return withGarden?Rect{1198,737,174,40}:Rect{1012,737,360,40}; }
constexpr Rect homeWidth{76,209,190,40},homeDepth{274,209,190,40};
constexpr Rect homeHeight{76,277,190,40},homeHeading{274,277,190,40},homeFace{76,344,388,40};
constexpr Rect homeChimney{76,397,190,42},homeWindow{274,397,190,42},homeZone{76,449,388,42};
constexpr Rect homePick{76,501,190,42},homeRemove{274,501,190,42};
constexpr Rect unlock{76,582,388,42};
constexpr Rect product(int I)
{
    if(I>=4) return {589,210.f+59*(I-4),494,51};
    return {76,210.f+59*I+(I>=3?37:0),450,51};
}
constexpr Rect buy{76,591,450,54};
constexpr Rect designBox{36,166,382,595};
constexpr Rect planTilt{242,175,155,52},planRear{56,201,177,28};
constexpr Rect unitLocations{36,88,382,72};
constexpr Rect unitLocation(int I) { return {45.f+123*I,115,118,38}; }
constexpr Rect tool(int I) { return {56.f+173*(I%2),236.f+45*(I/2),168,40}; }
constexpr Rect minus{56,354,44,43},plus{353,354,44,43};
constexpr Rect adjust(int I) { return {56.f+173*I,427,168,41}; }
constexpr Rect meter{56,484,341,56}, total{56,554,341,43}, order{56,615,341,51}, revise{56,680,341,46};
constexpr Rect toggleScene{1185,37,206,43},rotateView{970,37,204,43};
constexpr Rect help{36,37,154,43},restore{201,37,137,43};
constexpr Rect shortcut{449,167,526,335};
constexpr Rect detail(int I) { return {73,148.f+73*I,428,66}; }
constexpr Rect meterOrder{73,449,428,56},purchase{73,623,428,54},cancel{73,683,428,47};
constexpr Rect cheaper{270,517,32,29},extra{306,517,32,29};
constexpr Rect orderPDF{335,88,166,45},upgradePDF{46,712,174,49};
constexpr Rect optimizeAction(int i) {return {44.f+684.f*i,678,668,52};}
namespace auxiliaryUI
{
constexpr Rect back{44,35,206,52},apply{1040,704,356,64};
constexpr Rect equipment{44,116,590,554},year{652,116,744,554};
constexpr Rect adjust(int row,int by) { return {by<0?68.f:558.f,273.f+103.f*row,52,44}; }
}
#if PLATFORM_WINDOWS && UE_BUILD_DEVELOPMENT && !UE_BUILD_SHIPPING
// These share their hit rectangles with the HUD. Leave the planner's canvas
// clear and keep the live buttons above the draggable yard (y > 180).
struct SiteLinks { Rect website, quote; };
inline constexpr SiteLinks homeLinks{{},{809,660,240,60}};
// Filled from the current home layout. The home screen draws this link itself.
inline SiteLinks homeLinksLive{};
inline constexpr SiteLinks planLinks{{},{350,37,235,43}};
inline constexpr SiteLinks orderLinks{{970,37,174,45},{1155,37,236,45}};
inline constexpr SiteLinks scoreLinks{{522,713,174,48},{707,713,236,48}};
inline constexpr SiteLinks upgradeLinks{{1081,30,124,44},{1213,30,197,44}};
#endif
// The results, generation inspector and simulated app have mutually
// exclusive hit regions. A click on a chart never buys or resets anything.
constexpr Rect simulate{78,485,398,53},day{78,548,398,46},phone{78,604,195,44},annual{281,604,195,44};
constexpr Rect newPlan{78,659,398,49},homeMenu{316,713,160,41},saveLab{78,713,229,41};
constexpr Rect closeChart{955,54,407,46},done{74,55,46,46};
constexpr Rect compare{306,55,171,45},playClock{74,121,52,52},speed{340,126,137,42};
constexpr Rect plot{74,315,403,95},month{74,431,196,44},nextPage{283,431,194,44};
constexpr Rect period(int I) { return {74.f+136.f*I,668,130,43}; }
constexpr Rect appBack{95,93,42,42},policy{95,406,411,49},dismiss{95,697,412,45};
constexpr Rect appClock{95,500,411,89};
constexpr Rect answer(int I,bool Park=false) { return {95,(Park?477.f:523.f)+55*I,412,47}; }
constexpr Rect compareBack{92,688,230,51},compareClock{335,688,160,51},compareMonth{508,688,190,51};
constexpr Rect graphics{574,33,260,43};
inline Rect homeGraphics() { return homeLayout.modern?homeLayout.settings:graphics; }
constexpr Rect station{1094,33,207,43},quieter{1311,33,42,43},louder{1362,33,42,43};
// The inspection row is distinct from the shopping and payment controls.
constexpr Rect shopReset{1041,711,218,49},shopLeft{975,711,57,49},shopRight{1268,711,57,49};
constexpr Rect inspectTower(int I,int N) { return {720.f-(N+1)*75.f+150.f*I,713,142,50}; }
// Live overview actions: one even 4 x 2 grid, main action first (mock s5).
constexpr Rect upgradeLive{520,35,212,46};
constexpr Rect investmentLive{744,91,212,46};
constexpr Rect reportLive(bool saved) { return {520,91,saved?66.f:212.f,46}; }
constexpr Rect reportOpen{592,91,54,46},reportFolder{652,91,80,46};
constexpr Rect jobLive{520,147,212,46};
constexpr Rect jobPrompt{390,344,660,193};
constexpr Rect jobStay{416,452,294,59},jobContinue{730,452,294,59};
constexpr Rect garageLive{744,35,212,46},garageBack{746,99,178,42};
constexpr Rect yardView(int I) { return {463.f+I*96.f,650,90,42}; }
constexpr Rect yardDrawing{490,201,884,420};
constexpr Rect roomView(int I) { return {488.f+I*153.f,164,146,36}; }
constexpr Rect roomDrawing{320,207,774,490};
constexpr Rect yardZoom(int D) { return {D<0?952.f:1004.f,650,46,42}; }
constexpr Rect yardReset{1056,650,139,42};
constexpr Rect weatherLive{1192,35,212,46},lensLive{968,35,212,46};
constexpr Rect weatherTrial{1192,145,212,36};
constexpr Rect dashboard{35,35,403,652},today{59,398,355,40};
constexpr Rect eventsAuto{1192,91,212,46},serviceAuto{1180,195,165,40};
constexpr Rect servicePhone{885,195,275,40};
constexpr Rect signalCheck{885,411,460,44},serviceAction{885,595,460,60};
constexpr Rect trialFault(int i) { return {885.f+i*93.f,622,88,48}; }
constexpr Rect startLive{47,47,379,106};
constexpr Rect startField(int i)
{
    return {i==0?350.f:i==1?475.f:i==2?600.f:i==3?847.f:977.f,351,i==2?152.f:110.f,67};
}
constexpr Rect startAdjust(int i,int delta)
{
    const auto r=startField(i);
    return {r.x,delta>0?303.f:428.f,r.w,38};
}
constexpr Rect startCancel{350,587,190,54},startReview{790,587,297,54};
constexpr Rect startEdit{790,587,297,54},startApply{790,460,297,56};
constexpr Rect liveTab(int Index) { return {35.f+138.f*Index,726,130,51}; }
constexpr Rect moduleLive=liveTab(4),moduleBack{1161,196,192,42};
constexpr Rect envViewport{20,94,988,602};
constexpr Rect envAdd(int I) { return {1039.f+119*I,122,113,47}; }
constexpr Rect envPick(int Dir) { return {Dir<0?1039.f:1344.f,207,46,46}; }
constexpr Rect envSize(int Dir) { return {Dir<0?1039.f:1344.f,304,46,45}; }
constexpr Rect envHeight(int Dir) { return {Dir<0?1039.f:1344.f,390,46,45}; }
constexpr Rect envFocus{1039,535,179,44},envRemove{1226,535,164,44};
// Tree kind of the selected tree, between the position line and the two buttons.
constexpr Rect envKind(int Dir) { return {Dir<0?1039.f:1344.f,482,46,44}; }
// The same two sceneries in the surroundings editor of the live view.
constexpr Rect envScenery(int I) { return {1039.f+179*I,608,172,36}; }
constexpr Rect envCancel{1039,708,154,53},envApply{1201,708,189,53};
constexpr Rect envTop{46,719,148,46},envReset{202,719,164,46};
constexpr Rect envZoom(int Dir) { return {Dir<0?374.f:428.f,719,46,46}; }
constexpr Rect tigoRow(int I,bool Wide=false) { return {49.f+444*(I/10),264.f+40*(I%10),Wide?877.f:433.f,37}; }
constexpr Rect tigoPage(int Dir) { return {Dir<0?706.f:878.f,185,48,41}; }
constexpr Rect tigoBuy{985,615,396,53},tigoPay{766,504,264,55},tigoBack{412,504,238,55};
constexpr Rect pauseLive{731,726,92,51},slowerLive{832,726,37,51},rateLive{874,726,104,51};
// The system test has its own tile in the bar, as tall as the trays.
constexpr Rect leaveLive{1264,726,140,51},labLive{995,717,261,69};
// The tile draws attention until the test has been opened once in this run.
inline bool labVisited=false;
constexpr Rect advance(int Index) { return {350.f+187.f*Index,726,176,45}; }
constexpr Rect moduleInfo{65,185,1310,510};
constexpr float northX=1298,northY=134,compassR=87;
constexpr int homes[]={0,4,2,1};
inline int home(int Id){return Id==4?1:Id==2?2:Id==1?3:0;}
constexpr int equipmentRows[]={5,7,8,6,15};
constexpr int locationRows[]={1,2,11,3,4,9,10,12,13,8};
constexpr int gardenRows[]={1,2,11,3,4,9,10,12,13,14,8};
constexpr int challengeRows[]={2,11,3,4,9,10};
template<int32 N> inline int move(const int (&Rows)[N],int Row,int By)
{
    for(int I=0;I<N;++I) if(Rows[I]==Row) return Rows[(I+N+By)%N];
    return Rows[0];
}
}

// FString::ToUpper raises a to z only. Captions in the other languages
// carry accented and Cyrillic letters, which must rise with the rest.
inline FString SolarShout(FString Caption)
{
    Caption.ToUpperInline();
    for(int32 At=0;At<Caption.Len();++At)
    {
        TCHAR& Letter=Caption[At];
        const uint32 Code=uint32(Letter);
        if((Code>=0x00e0 && Code<=0x00fe && Code!=0x00f7) || (Code>=0x0430 && Code<=0x044f)) Letter=TCHAR(Code-0x20);
        else if(Code>=0x0450 && Code<=0x045f) Letter=TCHAR(Code-0x50);
        else if(Code==0x00ff) Letter=TCHAR(0x0178);
        else if(((Code>=0x0100 && Code<=0x012f) || (Code>=0x0132 && Code<=0x0137) || (Code>=0x014a && Code<=0x0177) ||
            (Code>=0x0218 && Code<=0x021b) || Code==0x0491) && (Code&1u)) Letter=TCHAR(Code-1);
        else if(((Code>=0x0139 && Code<=0x0148) || (Code>=0x0179 && Code<=0x017e)) && !(Code&1u)) Letter=TCHAR(Code-1);
    }
    return Caption;
}
namespace solarui
{
extern const TCHAR* const Sites[];
extern const TCHAR* const Modules[];
extern const TCHAR* const Mounts[];
extern const TCHAR* const Units[];
FString DeviceName(const solar::Build& B,bool WithPack=true);
FString Euros(int Cents);
FString Num(double Value,int Places);
inline FLinearColor rgb(int Hex,float Alpha=1.f)
{
    auto Value=FLinearColor::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255));
    Value.A=Alpha;
    return Value;
}
// "1837 kWh" -> figure and unit, for readings set as a large figure with a
// quiet unit. False when the text has no trailing unit.
inline bool splitReading(const FString& Text,FString& Digits,FString& Tail)
{
    int32 Cut=INDEX_NONE;
    for(int32 K=Text.Len()-1;K>0;--K)
        if(Text[K]==TEXT(' ') || Text[K]==TCHAR(0x00a0)) { Cut=K; break; }
    if(Cut<=0 || Cut>=Text.Len()-1) return false;
    for(int32 K=Cut+1;K<Text.Len();++K) if(FChar::IsDigit(Text[K])) return false;
    Digits=Text.Left(Cut).TrimEnd();
    Tail=Text.Mid(Cut+1);
    return !Digits.IsEmpty();
}
// Light "Wohnlicht" interface, 2026-12-28. White cards on the scene, brand
// blue for actions. Names keep their roles: Ink is the card, Snow the main
// text, Soft secondary text, Gold the brand fill, Mint the readable accent.
// A [SolarStyle.*] section can still override each of them.
// The storefront wordmark retains its identity in both picture styles.
inline const auto BrandInk=rgb(0x16242e);
inline const auto BrandPower=rgb(0x00a8ea);
inline auto Ink=rgb(0xffffff,.90f);
inline auto Panel=rgb(0xeef3f7,.98f);
inline auto Sub=rgb(0xe6edf3,.98f);
inline auto Edge=rgb(0x16242e,.14f);
inline auto Teal=rgb(0xd6efff,.985f);
inline auto Snow=BrandInk;
inline auto Soft=rgb(0x5d6f7b);
inline auto CoinGold=rgb(0xb97a00);
inline auto Gold=BrandPower;
inline auto Mint=rgb(0x0077b8);
// Text and strokes on a Gold fill, and text placed directly on the scene.
inline auto OnAccent=rgb(0x04121c);
// Captions and arrows on a Gold fill only. Same ink as OnAccent here; the
// Baukasten interface of the Miniatur style sets it to white.
inline auto OnFill=rgb(0x04121c);
inline auto Chalk=rgb(0xffffff);
inline auto Dim=rgb(0x07111c,.68f);

// Screens that still paint their own dark backdrop keep the 1.008 colours
// until they are redrawn for the light interface.
struct FDarkSurface
{
    FDarkSurface()
    {
        const FLinearColor Old[Count]={rgb(0x071824,.967f),rgb(0x102d43,.98f),rgb(0x173d56,.98f),
            rgb(0x86bed5,.34f),rgb(0x005d82,.985f),rgb(0xf4fbff),rgb(0xbad6e6),rgb(0xffc653),
            rgb(0x00a9ed),rgb(0x81ddff),rgb(0x071824)};
        for(int Slot=0;Slot<Count;++Slot) { Kept[Slot]=*Live[Slot]; *Live[Slot]=Old[Slot]; }
    }
    ~FDarkSurface() { for(int Slot=0;Slot<Count;++Slot) *Live[Slot]=Kept[Slot]; }
    FDarkSurface(const FDarkSurface&)=delete;
    FDarkSurface& operator=(const FDarkSurface&)=delete;
private:
    static constexpr int Count=11;
    FLinearColor* Live[Count]={&Ink,&Panel,&Sub,&Edge,&Teal,&Snow,&Soft,&CoinGold,&Gold,&Mint,&OnAccent};
    FLinearColor Kept[Count];
};
}
