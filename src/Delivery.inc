#include "Assignments.inc"

void Vessel::callBoat(Ped player) {
    if(saleReview) return tell("Sale pending review. Check ViceHook.log.");
    const Hash owner=driverModifier(player);
    if(const auto error=requestError(*this,owner)) return tell(error);
    logRequest("checking",owner,this-vessels.data());
    if (PED::IS_PED_IN_ANY_VEHICLE(player, TRUE, TRUE, TRUE)) return tell("Call the boat from shore, on foot.");
    const Vector3 origin = ENTITY::GET_ENTITY_COORDS(player, FALSE);
    const bool replace = liveBoatExists();
    if(!equipment::ready(record.model,record.gear))
        return tell("Saved equipment unavailable. Delivery paused before removal.");
    if (!vh::invoke<bool>(boatNative, record.model)) return tell("The saved model could not be resolved as a boat.");
    const Bounds hull = deliveryBounds();
    if (!validBounds(hull)) return tell("Hull dimensions are unavailable for the saved boat.");
    if (!deliverableHull(hull)) return tell("This hull is too large for delivery in this build.");
    DeliveryPoint destination;
    if (!findDeliveryPoint(player, origin, hull, destination)) return tell("No clear delivery water nearby. Move closer to open water.");
    if (!deliveryStillSafe(player, origin)) return tell("Stay on shore while delivery checks run.");
    if (replace ? (!liveBoatExists() || !canReplaceLiveBoat()) : (liveBoatExists() || matchingRecentVehicle() ||
                                  matchingVehicleNear(record.lastPosition, observationRange) ||
                                  matchingVehicleNear(destination.position, horizontalRadius(hull) + 4.0f))) {
        return tell("A possible original is still present or the boat cannot be removed safely.");
    }
    if (driverModifier(player)!=owner) return tell("Delivery cancelled.");
    if (const auto error=requestError(*this,owner)) return tell(error);
    const Record before=record;
    if (replace) {
        // A repeat call moves the identified hull. Never spawn a second copy.
        if(!nativeExists(0x53E25C7ADC65CCAEull) || !nativeExists(0xBA3B9AE430D463F9ull))
            return tell("Boat relocation unavailable.");
        const auto start=ENTITY::GET_ENTITY_COORDS(tracked,FALSE);
        const auto heading=ENTITY::GET_ENTITY_HEADING(tracked);
        ENTITY::SET_ENTITY_HEADING(tracked,destination.heading);
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(tracked,destination.position,FALSE,FALSE,TRUE,-1.f);
        Record next=before;
        next.heading=destination.heading;
        next.status=Status::LastSeen;
        next.lastPosition=ENTITY::GET_ENTITY_COORDS(tracked,FALSE);
        next.lastPosition._w=0;
        if(!liveBoatExists() || !(distanceSquared(next.lastPosition,destination.position)<=deliveryTolerance*deliveryTolerance) ||
           !commit(next)) {
            if(canReplaceLiveBoat()) {
                ENTITY::SET_ENTITY_HEADING(tracked,heading);
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(tracked,start,FALSE,FALSE,TRUE,-1.f);
            }
            return tell("Boat relocation failed. No replacement spawned.");
        }
        assignTo(owner);
        maintainMarker();
        logRequest("relocated",owner,this-vessels.data());
        return tell("Boat delivered nearby.");
    }
    Record pending=before;
    pending.status=Status::DeliveryPending;
    if(!commit(pending)) return tell("Could not reserve the delivery.");
    Vehicle delivered{};
    if(!spawnVehicle(record.model,destination.position,destination.heading,&delivered) ||
       !exists(delivered) || modelOf(delivered)!=record.model || ENTITY::IS_ENTITY_DEAD(delivered)) {
        logRequest("unconfirmed spawn",owner,this-vessels.data());
        return tell("Delivery unconfirmed. Repeat spawn locked. Check ViceHook.log.");
    }
    for(auto& other:vessels) if(&other!=this && other.tracked==delivered)
        return tell("Delivery identity conflict. Check ViceHook.log.");
    tracked=delivered;
    trackedSpawned=true;
    stockId::decline(delivered);
    auto cancel=[&] {
        // Only the newly spawned hull may be rolled back. If removal fails,
        // retain the pending lock and retry when that exact hull is safe.
        rollbackStatus=before.status;
        returning=true;
        ownerModifier=0;
        finishReturn();
        tell("Delivery cancelled. Previous boat retained.");
    };
    auto safe=[&] {
        return deliveryStillSafe(player,origin) && driverModifier(player)==owner &&
               liveBoatExists() && distanceSquared(ENTITY::GET_ENTITY_COORDS(delivered,FALSE),
                   destination.position)<=deliveryTolerance*deliveryTolerance &&
               !previousBlocked(*this,owner);
    };
    if(!safe()) return cancel();
    finishBoat(delivered,record);
    if(!safe()) return cancel();
    // Both restore calls can yield for several seconds. Keep the old assignment
    // until the caller, hull and previous boat have been checked again.
    auto stillHere=[&] {
        return freeRoamScene() && PLAYER::PLAYER_PED_ID()==player && exists(player) &&
            !ENTITY::IS_ENTITY_DEAD(player) && driverModifier(player)==owner &&
            liveBoatExists() && !previousBlocked(*this,owner);
    };
    const bool paintOk=paint::restore(delivered,record.model,record.paint,player,
        !record.paint.item[10] && livery::read(*this).bare);
    if(!stillHere()) return cancel();
    const bool gearOk=equipment::restore(delivered,record.model,record.gear,player);
    if(!stillHere()) return cancel();
    const bool roofOk=canopy::restore(*this,delivered,player);
    if(!stillHere()) return cancel();
    const bool trimOk=interior::restore(*this,delivered,player);
    if(!stillHere()) return cancel();
    Record next=before;
    next.status=Status::LastSeen;
    next.lastPosition=ENTITY::GET_ENTITY_COORDS(delivered,FALSE);
    next.lastPosition._w=0;
    next.heading=destination.heading;
    if(!commit(next)) return cancel();
    refitRetries=record.hiddenDeck ? 8 : 0;
    clearSince=0;
    assignTo(owner);
    maintainMarker();
    logRequest("delivered",owner,this-vessels.data());
    logRecord("delivered replacement boat");
    logPropSlots(delivered,record.model,"at spawn");
    if(!gearOk) {
        logLine("Equipment: delivery completed, fitted slots unconfirmed. Saved configuration retained.");
        return tell("Boat delivered. Equipment unconfirmed. Saved setup retained.");
    }
    tell(paintOk && roofOk && trimOk?"Boat delivered nearby.":"Boat delivered. Appearance unconfirmed. Saved setup retained.");
}
