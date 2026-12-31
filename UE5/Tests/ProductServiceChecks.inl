// A loose plug may approach from above. Once its pin enters the housing,
// insertion and withdrawal must follow the socket axis. The finished
// installation by itself cannot catch a late sideways correction.
bool acPlugChecks(){
    using namespace solar;
    int samples=0,contacts=0,misaligned=0;
    for(int id=0;id<acStoreCount;++id){
        Recorder body;
        body.ACStoreUnit(id,FVector::UpVector*acrack::top,{},false);
        const auto port=body.ACStorePort(id);
        const bool gateway=streamACHeads(id)>1;
        const auto axis=id==0?FVector::ForwardVector:gateway?-FVector::ForwardVector:
            id==1 || id==2?-FVector::RightVector:FVector::RightVector;
        for(int t=0;t<=100;++t){
            Recorder lead;
            lead.ACStoreStand(id,{},FQuat::Identity,false,1.,Recorder::UpgradeEase(t*.01,.06,.88),false,0,0.);
            int pins=0;
            for(const auto& part:lead.solids){
                if(part.group!="cable-ac" || part.type!=1 ||
                   std::abs(part.h.X-1.19)>1.e-6 || std::abs(part.h.Z-.7)>1.e-6)continue;
                ++pins;
                const auto offset=part.c-(port+FVector::UpVector*acrack::top);
                const double collar=id==solarbankMaxAC || gateway?0.:1.46;
                if(t==100 && (offset+axis*(part.h.Z-collar)).Size()>1.e-5)
                    throw std::runtime_error("AC plug did not reach its inlet");
                const auto radius=part.extents();
                for(const auto& socket:body.solids){
                    const auto delta=part.c-socket.c,h=radius+socket.extents();
                    if(std::abs(delta.X)>=h.X-.5 || std::abs(delta.Y)>=h.Y-.5 || std::abs(delta.Z)>=h.Z-.5)continue;
                    if(penetration(socket,part).depth<=.5)continue;
                    ++contacts;
                    if((offset-axis*dot(offset,axis)).Size()>1.e-5 || !seated(socket,part)){
                        if(!misaligned)std::cerr<<"AC inlet overlap id "<<id<<" at "<<t<<"% with part "
                                                <<socket.number<<" depth mm "<<10.*penetration(socket,part).depth<<std::endl;
                        ++misaligned;
                    }
                }
            }
            if(pins!=1)throw std::runtime_error("AC plug geometry changed");
            ++samples;
        }
    }
    std::cout<<"AC plug frames "<<samples<<" contact pairs "<<contacts<<" off-axis "<<misaligned<<std::endl;
    return contacts>0 && !misaligned;
}

// Sample the same renderer calls as the service scene. Fixtures use the
// physical catalogue to select head/pack pairs and a parcel or pallet.
// Purchases, site permissions and the energy model are outside this test.
bool serviceChecks(solar::Game& game){
    using namespace solar;
    using Phase=UpgradePhase;
    std::ofstream out("service-clearance.csv");
    out<<"unit,peer,pack,installed,added,delivery,phase,frames,conflicts,first,second,t_pct,lower_mm,a,b\n";
    int cases=0,frames=0,conflicts=0;
    struct Group {
        std::vector<int> indices;
        FVector lo{1.e9},hi{-1.e9};
        bool moving=false;
    };
    auto overlap=[](FVector lo,FVector hi,FVector otherLo,FVector otherHi){
        return hi.X>otherLo.X+.5 && hi.Y>otherLo.Y+.5 && hi.Z>otherLo.Z+.5 &&
            otherHi.X>lo.X+.5 && otherHi.Y>lo.Y+.5 && otherHi.Z>lo.Z+.5;
    };
    auto check=[&](int unit,int peer,int pack,int installed,int added){
        bool ready=false;
        for(int mount:{1,0,2}){
            ready=productcheck::setup(game,unit,-1,installed?pack:-1,installed,-1,0,mount);
            if(ready)break;
        }
        if(!ready)throw std::runtime_error("service fixture unavailable");
        auto& o=game.upgrade.offer;
        o.from=unit;o.unit=peer<0?unit:peer;o.station=peer<0?0:1;
        if(peer<0){
            o.pack=pack;o.quantity=added;o.grams=added*storagePacks[pack].grams;
        }else{
            o.dock=connectionFor(unit,peer);
            o.dockCents=interconnects[o.dock].cents;
            o.dockGrams=interconnects[o.dock].grams;
            if(peer==solarbankMaxUnit)o.grams=76500;
            for(const auto& item:retrofit::swaps)if(item.unit==peer)o.grams=item.grams;
        }
        ++cases;
        for(auto stage:{Phase::Unpack,Phase::Isolate,Phase::Place}){
            game.upgrade.phase=stage;
            int samples=0,failed=0,when=-1;
            Hit worst;
            std::string first,second;
            // Sample each percentage point, including both endpoints.
            for(int t=0;t<=100;++t){
                Recorder r;
                r.service(game,t*.01);
                std::map<std::string,Group> groups;
                std::vector<FVector> ext;
                for(const auto& a:r.solids){
                    auto& g=groups[a.group];
                    if(g.indices.empty())g.moving=a.group=="incoming" || a.group=="dock" ||
                        a.group=="fixed" || a.group=="mobile" || a.group=="head";
                    const auto h=a.extents();
                    ext.push_back(h);
                    const auto l=a.c-h,u=a.c+h;
                    g.lo={std::min(g.lo.X,l.X),std::min(g.lo.Y,l.Y),std::min(g.lo.Z,l.Z)};
                    g.hi={std::max(g.hi.X,u.X),std::max(g.hi.Y,u.Y),std::max(g.hi.Z,u.Z)};
                    g.indices.push_back(a.number);
                }
                if(!groups.contains("incoming") || !groups.contains("head") ||
                    (o.newDock() && !groups.contains("dock")) ||
                    (stage==Phase::Place && !groups.contains("mobile")) ||
                    (o.expansion() && stage!=Phase::Unpack && !groups.contains("fixed")))
                    throw std::runtime_error("missing service assembly");
                bool hitFrame=false;
                for(auto a=groups.begin();a!=groups.end();++a)for(auto b=groups.begin();b!=a;++b){
                    const auto& x=a->second;const auto& y=b->second;
                    if(!(x.moving || y.moving) || !overlap(x.lo,x.hi,y.lo,y.hi))continue;
                    for(int i:x.indices){
                        const auto& left=r.solids[i];
                        const auto lo=left.c-ext[i],hi=left.c+ext[i];
                        if(!overlap(lo,hi,y.lo,y.hi))continue;
                        for(int j:y.indices){
                            const auto& right=r.solids[j];
                            if(!overlap(lo,hi,right.c-ext[j],right.c+ext[j]))continue;
                            const auto hit=penetration(left,right);
                            if(hit.depth<=.5)continue;
                            hitFrame=true;
                            if(hit.depth<=worst.depth)continue;
                            worst=hit;first=left.group;second=right.group;when=t;
                        }
                    }
                }
                ++samples;
                failed+=hitFrame;
            }
            frames+=samples;conflicts+=failed;
            const auto phase=stage==Phase::Unpack?"unpack":stage==Phase::Isolate?"isolate":"place";
            out<<unit<<','<<peer<<','<<pack<<','<<installed<<','<<added<<','<<(o.pallet()?"pallet":"parcel")
               <<','<<phase<<','<<samples<<','<<failed<<','<<first<<','<<second<<','<<when<<','
               <<worst.depth*10.<<','<<worst.a<<','<<worst.b<<'\n';
        }
    };
    for(int u=0;u<deviceCount;++u){
        for(int peer=0;peer<deviceCount;++peer)if(connectionFor(u,peer)>=0)check(u,peer,-1,0,0);
        for(int p=0;p<storagePackCount;++p)if(const int limit=stackLimit(u,p)){
            check(u,-1,p,0,1);
            if(limit>1){
                check(u,-1,p,0,limit);
                check(u,-1,p,1,1);
            }
        }
    }
    std::cout<<"service cases "<<cases<<" frames "<<frames<<" conflicts "<<conflicts<<std::endl;
    return acPlugChecks() && cases>0 && !conflicts;
}
