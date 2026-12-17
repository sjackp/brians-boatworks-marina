void logRequest(const char* event,Hash owner,size_t slot) {
    char line[160];
    std::snprintf(line,sizeof(line),"Marina delivery: %s owner=%08x slot=%u",event,owner,unsigned(slot+1));
    logLine(line);
}

bool previousBlocked(const Vessel& target,Hash owner) {
    for(const auto& v:vessels) {
        if(&v==&target || v.ownerModifier!=owner || !v.liveBoatExists()) continue;
        if(v.returning || !v.canReplaceLiveBoat()) return true;
    }
    return false;
}

const char* requestError(const Vessel& target,Hash owner) {
    if(!owner) return "Wait for character switching to finish.";
    if(!target.record.model) return "Empty slot. Register a boat at Brian's Marina.";
    if(target.record.status==Status::DeliveryPending) return "Delivery unresolved. Check ViceHook.log.";
    if(target.returning) return "This boat is returning to storage.";
    if(target.liveBoatExists()) {
        if(target.ownerModifier && target.ownerModifier!=owner) return "The other character is using this boat.";
        if(!target.canReplaceLiveBoat()) return "This boat is occupied or cannot be moved.";
    }
    if(previousBlocked(target,owner)) return "Your previous boat is occupied or cannot be stored.";
    return nullptr;
}

void Vessel::finishReturn() {
    if(!returning) return;
    if(knownBoatExists()) {
        if(!freeRoamScene()) return;
        auto deferred=[&](const char* reason) {
            const auto now=GetTickCount64();
            if(now<returnLogAt) return;
            returnLogAt=now+5000;
            logRequest(reason,ownerModifier,this-vessels.data());
        };
        if(!canReplaceLiveBoat()) return deferred("return deferred: occupied, moving, attached or mission hull");
        const auto player=PLAYER::PLAYER_PED_ID();
        if(!exists(player) || (nativeExists(0xB3C37BDC65DCFB59ull) &&
            ENTITY::IS_ENTITY_TOUCHING_ENTITY(player,tracked))) return deferred("return deferred: player touching hull");
        for(const auto& other:vessels)
            if(&other!=this && other.record.model && other.tracked==tracked) return;
        alignas(16) Vehicle old=tracked;
        // Only release the current player's exact last hull, never a model match.
        if(ownerModifier && ownerModifier==driverModifier(player) &&
           !PED::IS_PED_IN_ANY_VEHICLE(player,TRUE,TRUE,TRUE) &&
           nativeExists(0x9572274444721730ull) && PLAYER::GET_PLAYERS_LAST_VEHICLE()==old) {
            PED::RESET_PED_LAST_VEHICLE(player);
            logRequest(PLAYER::GET_PLAYERS_LAST_VEHICLE()==old ? "last vehicle still linked" :
                       "last vehicle cleared",ownerModifier,this-vessels.data());
        }
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(old,TRUE,FALSE);
        trackedSpawned=true;
        stockId::release(old);
        VEHICLE::DELETE_VEHICLE(reinterpret_cast<Any>(&old));
        if(knownBoatExists() && canReplaceLiveBoat() && ENTITY::IS_ENTITY_A_MISSION_ENTITY(tracked)) {
            alignas(16) Entity retained=tracked;
            ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&retained));
        }
        if(knownBoatExists()) return deferred("return deferred: engine retained hull");
    }
    if(record.status==Status::DeliveryPending) {
        Record restore=record;
        restore.status=rollbackStatus;
        if(!commit(restore)) return;
    } else if(trackedSpawned && record.status==Status::LastSeen) {
        // The identified hull is gone. Leaving LastSeen here made trackBoat
        // query the spatial index in the same tick as engine removal.
        Record stored=record;
        stored.status=Status::Missing;
        if(!commit(stored)) {
            logLine("Marina: storage status write deferred.");
            return;
        }
    }
    if(notifyStorage) {
        const auto* spec=lookup(record.model,record.preset);
        if(spec) deliveryNotice((std::string(spec->name)+u8" → Brian's Marina").c_str());
        notifyStorage=false;
    }
    logRequest("stored",ownerModifier,this-vessels.data());
    tracked={};
    purchasedHull={};
    trackedSpawned=false;
    refitRetries=0;
    ownerModifier=0;
    returning=false;
    returnLogAt=0;
    clearSince=0;
    removeMarker();
}

void Vessel::assignTo(Hash owner) {
    if(!owner || returning || !liveBoatExists()) return;
    ownerModifier=owner;
    for(auto& v:vessels) {
        if(&v==this || v.ownerModifier!=owner || v.returning) continue;
        v.notifyStorage=delivering && v.liveBoatExists();
        v.returning=true;
        v.removeMarker();
        v.finishReturn();
    }
}
