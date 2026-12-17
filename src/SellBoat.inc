void sellBoat(ULONGLONG now,Vessel* selected=nullptr) {
    auto* v=selected?selected:currentBoat();
    auto q=marina.sale;
    marina.sale={};
    if(saleReview || !absentFile(saleFile()) || !absentFile(paymentPath)) return feedback::show(Note::Pending);
    if(!v) return feedback::show(soldHulls.matches(marina.boat)?Note::Sold:Note::NeedBoat);
    const bool inspected=v==currentBoat();
    const bool physical=inspected || v->liveBoatExists();
    const auto hull=inspected?marina.boat:v->tracked;
    const bool occupied=physical && VEHICLE::GET_DRIVER_OF_VEHICLE(hull)==marina.player;
    auto* cleanup=physical?soldHulls.available():nullptr;
    const int index=displayIndex(v->record);
    Record live{};
    if(!q.slot && index && feedback::shownPrice!=feedback::sale[index]) {
        logLine("Marina: refreshing missing sale quote.");
        highlight(marina.row);
        return;
    }
    if(!index || feedback::shownPrice!=feedback::sale[index] || !validRecord(v->record) ||
       v->record.status==Status::DeliveryPending || !atMarina(marina.player,marina.boat,live) ||
       (inspected && v->record.status!=Status::LastSeen) ||
       (physical && (!cleanup || (!v->managesHull(hull) && ENTITY::IS_ENTITY_A_MISSION_ENTITY(hull)) ||
          VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(hull)!=0 || ENTITY::IS_ENTITY_ATTACHED(hull) ||
          (!inspected && !v->canReplaceLiveBoat()))) ||
       !saleBank::supported()) {
        char reason[200];
        std::snprintf(reason,sizeof(reason),"Marina sale blocked: index=%d inspected=%d physical=%d occupied=%d status=%u cleanup=%d attached=%d passengers=%d",
            index,inspected,physical,occupied,unsigned(v->record.status),cleanup!=nullptr,
            physical && ENTITY::IS_ENTITY_ATTACHED(hull),physical?int(VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(hull)):0);
        logLine(reason);
        return feedback::show(Note::SaleBlocked);
    }
    const auto wallet=activeDockWallet();
    const auto amount=resale(catalogue[index-1].price);
    saleBank::Credit credit{};
    if(!saleBank::prepare(wallet,amount,credit)) {
        logLine("Marina sale blocked: wallet preflight declined.");
        return feedback::show(Note::SaleBlocked);
    }
    const auto slot=uint32_t(v-vessels.data());
    char trace[220];
    std::snprintf(trace,sizeof(trace),"Marina sale %s slot=%u name=%s price=%lld payout=%lld wallet=%08x checking=%lld pocket=%lld",
        q.slot?"confirmation":"quote",slot+1,catalogue[index-1].name,static_cast<long long>(catalogue[index-1].price),
        static_cast<long long>(amount),wallet.id,static_cast<long long>(credit.bank),static_cast<long long>(credit.pocket));
    logLine(trace);
    if(!q.slot || now-q.started>=8000) {
        if(!openSaleChoice(catalogue[index-1].name,amount)) return feedback::show(Note::SaleBlocked);
        marina.sale={v,wallet,index,now,false,now,credit.bank,credit.pocket};
        return feedback::show(Note::ConfirmSale);
    }
    if(q.bank!=credit.bank || q.pocket!=credit.pocket || q.index!=index || q.slot!=v || q.wallet.id!=wallet.id || q.wallet.object!=wallet.object)
        return feedback::show(Note::SaleBlocked);
    if(!q.released || now-q.started<750) {marina.sale=q;return feedback::show(Note::ConfirmSale);}
    if(!fleetOnDiskMatches()) return feedback::show(Note::SaleBlocked);
    const auto model=v->record.model;
    if(!journalSale({0x31454c41535650ull,v->record,slot,wallet.id,credit.bank,amount}))
        return feedback::show(Note::Pending);
    saleReview=true;
    auto review=[] {
        logLine("Marina: unresolved sale. Preserve dock-payment.pending.sale for review. Do not retry.");
        feedback::show(Note::Pending);
    };
    logLine("Marina sale: intent flushed, rechecking BuckMe before credit.");
    const auto current=activeDockWallet();
    saleBank::Credit fresh{};
    if(current.id!=wallet.id || current.object!=wallet.object || !saleBank::prepare(current,amount,fresh) ||
       fresh.bank!=credit.bank || fresh.pocket!=credit.pocket || fresh.address!=credit.address ||
       fresh.quantity!=credit.quantity || fresh.hudBank!=credit.hudBank || fresh.total!=credit.total ||
       fresh.stash!=credit.stash) {
        logLine("Marina sale: credit not applied. Registration retained.");
        saleReview=!DeleteFileW(saleFile().c_str());
        return feedback::show(saleReview?Note::Pending:Note::SaleBlocked);
    }
    const auto result=saleBank::credit(wallet,fresh,amount);
    if(result!=saleBank::CreditResult::Submitted && result!=saleBank::CreditResult::Applied) {
        const auto after=activeDockWallet();
        if(after.id!=wallet.id || after.object!=wallet.object || registrationCash(after)!=credit.bank) return review();
        logLine("Marina sale: the game refused the payout. Registration retained.");
        saleReview=!DeleteFileW(saleFile().c_str());
        return feedback::show(saleReview?Note::Pending:Note::SaleBlocked);
    }
    logLine("Marina sale: payout sent. Awaiting wallet verification.");
    // Stock can settle a transaction on a later frame. Wait for it, never send it again.
    for(const auto deadline=GetTickCount64()+12000;;WAIT(0)) {
        const auto after=activeDockWallet();
        if(after.id!=wallet.id || after.object!=wallet.object) return review();
        const auto bank=registrationCash(after);
        if(bank!=credit.bank) {
            if(bank!=credit.bank+amount) return review();
            break;
        }
        if(GetTickCount64()>=deadline) return review();
    }
    // The first read alone cannot detect a next-frame inventory correction.
    for(int pass=0;pass<3;++pass) {
        if(pass) WAIT(0);
        const auto after=activeDockWallet();
        if(after.id!=wallet.id || after.object!=wallet.object ||
           !saleBank::verified(after,credit,amount)) return review();
    }
    if(!fleetOnDiskMatches() || !v->commit({})) return review();
    if(!fleetOnDiskMatches()) return review();
    if(cleanup) *cleanup={hull,model,v->managesHull(hull),occupied?marina.player:Ped{}};
    v->clearRegistration();
    unregisterUntil=0;
    if(pendingSlot==slot) pendingSlot=maxVessels;
    if(selectedSlot==slot) {
        phoneCallUntil=0;
        phoneCaller={};
        phoneOwner=0;
    }
    if(cleanup) {
        char identity[128];
        std::snprintf(identity,sizeof(identity),"Marina sold hull: slot=%u model=%016llx handle=%016llx:%016llx",
            slot+1,static_cast<unsigned long long>(model),static_cast<unsigned long long>(hull.a),
            static_cast<unsigned long long>(hull.b));
        logLine(identity);
    }
    dockQuote={};
    feedback::switchTo(feedback::shownPrice,0);
    refreshAccount();
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,FALSE);
    if(!archiveSale()) return review();
    saleReview=false;
    char line[170];
    std::snprintf(line,sizeof(line),"Marina: sold slot %u for %lld, BuckMe %lld -> %lld",slot+1,amount,credit.bank,credit.bank+amount);
    logLine(line);
    if(result==saleBank::CreditResult::Applied) saleBank::notifySale(wallet,credit.hudBank+amount);
    feedback::show(Note::Sold);
}
