// The annual projection is asynchronous. A click is valid only for the
// identical finished projection displayed in the paused household.
using namespace solarfront::auxiliaryUI;
auto& SelectionNow=AuxiliaryChoice;
if(On(solarfront::auxiliaryUI::back) || Press(EKeys::Escape) || Press(EKeys::BackSpace))
{
    AuxiliaryOpen=false;
    UpgradeGuide=true;
    return;
}
if(On(solarupgrade::catalog::kitLink) && solar::addon::kitShortcut(G,Library)>0 &&
   solarupgrade::ways::choose(*this,solarupgrade::ways::Storage))
{
    AuxiliaryOpen=false;
    UpgradeSpot=-1;
    UpgradeDragging=false;
    ResetShopView();
    ++UpgradeRevision;
    return;
}
for(int By:{-1,1})
{
    const auto Change=[&](int Field)
    { return Cursor && adjust(Field,By).hit(X,Y) && RepeatStep(PC,By*(1200+Field)); };
    if(Change(0) && B.balconyUnit<0 && solar::auxiliary::balconyFree(B))
        SelectionNow.quantity=(SelectionNow.quantity+By+3)%3;
    if(Change(1) && B.balconyUnit<0 && SelectionNow.quantity)
        SelectionNow.panel=(SelectionNow.panel+By+3)%3;
    if(Change(2) && SelectionNow.quantity)
    {
        const auto& Options=solar::auxiliary::units;
        const int Size=int(std::size(Options));
        const int At=int(std::find(std::begin(Options),std::end(Options),SelectionNow.unit)-std::begin(Options));
        SelectionNow.unit=Options[(At+By+Size)%Size];
    }
    if(Change(3) && !B.hasACStore())
    {
        const int Low=B.sharedStore<0?-1:0;
        const int Size=solar::acStoreCount-Low;
        SelectionNow.store=Low+(SelectionNow.store-Low+By+Size)%Size;
    }
}
if(On(solarfront::auxiliaryUI::apply) || Press(EKeys::Enter))
{
    const auto Draft=solar::auxiliary::plan(G,SelectionNow,&L);
    if(!Draft.ready() || Draft.order.dueCents>G.balanceCents) return;
    solarreturns::Selection Request(solarreturns::Kind::Auxiliary);
    Request.Exact=true;
    Request.Offer=Draft.order;
    const auto* Estimate=solarreturns::Read(*this,Request);
    if(!Estimate || !Estimate->Change.valid || !solar::auxiliary::install(G,L,Draft.order)) return;
    ++ForecastRevision;
    ++UpgradeRevision;
    AuxiliaryOpen=false;
    AppView=0;
    SetYardView(1);
    Rebuild();
}
