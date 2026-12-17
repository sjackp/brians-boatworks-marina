void completeDockRegistration(Ped player, Vehicle boat, Vessel& vessel, Record record,
                              const DockWallet& wallet, int64_t before) {
    const auto* spec = lookup(record.model, record.preset);
    if (!spec || vessel.record.model || before < spec->price || registrationCash(wallet) != before)
        return tell("Registration quote changed. No payment sent.");
    if(!trialSettled(boat) || !equipment::capture(boat,record.model,record.gear))
        return tell("Could not verify the original boat equipment. No payment sent.");
    paint::capture(boat,record.paint);
    const auto roofItem=canopy::find(record.model) && equipment::supported()?canopy::current(boat):UINT32_MAX;
    const auto trim=interior::capture(boat);
    const auto registrationFee = spec->price;
    const auto pocketBefore = registrationCash(wallet, pocketPool);
    uint32_t invalidId = 0;
    const auto base = reinterpret_cast<uintptr_t>(getGameBase());
    if (!readImage(invalidPaymentIdRva, &invalidId, sizeof(invalidId))) {
        return tell("The game payment service is unavailable.");
    }
    const auto slot = static_cast<uint32_t>(&vessel - vessels.data());
    if (!savePendingPayment({record, slot, wallet.id, before})) {
        return tell("Could not save the pending payment. No payment was sent.");
    }
    logCash("before payment", wallet, before);
    uint32_t receipt = invalidId;
    // Use the stock source-specific purchase, never retry with a generic or pocket fee.
    reinterpret_cast<void (*)()>(base + preparePaymentThreadRva)();
    using Purchase = uint32_t* (*)(uint32_t*, void*, uint32_t, int64_t, uint32_t, uint32_t, uint32_t);
    const auto purchase = reinterpret_cast<Purchase>(base + submitPaymentRva);
    // This is a stock purchase item, not a free-form text key. 5F1D57A4 returned invalid receipts.
    purchase(&receipt, wallet.object, 0xed5c756f, registrationFee, 0x039094f0, checkingPool, 0x73988b76);
    if (receipt == invalidId) {
        char line[180];
        std::snprintf(line,sizeof(line),"Marina: payment rejected slot=%u/5 price=%lld item=ed5c756f receipt=%08x",
                      slot+1,static_cast<long long>(registrationFee),receipt);
        logLine(line);
        const auto current=activeDockWallet();
        if(current.id!=wallet.id || current.object!=wallet.object || registrationCash(current)!=before ||
           registrationCash(current,pocketPool)!=pocketBefore || !DeleteFileW(paymentPath.c_str()))
            return tell("Payment unconfirmed. Check ViceHook.log before retrying.");
        if(feedback::active) showNotification("Brian's Marina | BuckMe declined payment. Storage is available.");
        return tell("BuckMe declined payment. Storage is available.");
    }
    char message[160];
    std::snprintf(message, sizeof(message), "Personal Vessel: payment request %08x, wallet=%08x, BuckMe before=%lld.",
                  receipt, wallet.id, static_cast<long long>(before));
    logLine(message);
    const auto deadline = GetTickCount64() + 12000;
    auto last = before;
    do {
        if (PLAYER::PLAYER_PED_ID() != player || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) break;
        const DockWallet current = activeDockWallet();
        if (current.id != wallet.id || current.object != wallet.object) {
            logLine("Personal Vessel: active wallet changed while waiting for payment.");
            break;
        }
        const int64_t after = registrationCash(current);
        if (after != last) {
            logCash("payment balance changed", current, after);
            last = after;
        }
        if (registrationCash(current, pocketPool) != pocketBefore) {
            logCash("pocket changed unexpectedly", current, after);
            break;
        }
        if (after == before - registrationFee) {
            if (!vessel.commit(record)) return tell("Payment observed, but the registry write failed. See ViceHook.log.");
            if(!livery::write(vessel,{record.model,record.paint.item[10],0,1,0}))
                logLine("Livery: could not retain registration baseline.");
            if(canopy::find(record.model) && !canopy::save(vessel,roofItem))
                logLine("Canopy: registration roof unconfirmed.");
            if(trim.any() && !interior::save(vessel,trim))
                logLine("Interior: could not retain the registered trim.");
            selectedSlot = slot;
            char identity[128];
            std::snprintf(identity,sizeof(identity),"Marina registered hull: slot=%u model=%016llx handle=%016llx:%016llx",
                unsigned(slot+1),static_cast<unsigned long long>(record.model),
                static_cast<unsigned long long>(boat.a),static_cast<unsigned long long>(boat.b));
            logLine(identity);
            unregisterUntil = 0;
            if (exists(boat) && modelOf(boat) == record.model) {
                vessel.tracked = boat;
                vessel.purchasedHull = boat;
            }
            vessel.maintainMarker();
            if (!DeleteFileW(paymentPath.c_str())) logLine("Personal Vessel: could not clear the completed payment journal.");
            std::snprintf(message, sizeof(message), "%s registered in slot %u. BuckMe charged %s.",
                          spec->name, slot+1, dollars(registrationFee).c_str());
            return tell(message);
        }
        if (after != before) break;  // Unrelated balance change. Keep the journal.
        WAIT(0);
    } while (GetTickCount64() < deadline);
    char detail[160];
    std::snprintf(detail, sizeof(detail), "Personal Vessel: unresolved receipt=%08x expected=%lld last=%lld.",
                  receipt, static_cast<long long>(before-registrationFee), static_cast<long long>(last));
    logLine(detail);
    tell("Payment result unconfirmed. A second charge is blocked. See ViceHook.log.");
}

