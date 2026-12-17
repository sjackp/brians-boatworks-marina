void Vessel::removeMarker() {
    if (marker > 0 && HUD::DOES_BLIP_EXIST(marker)) {
        alignas(16) int old = marker;
        HUD::REMOVE_BLIP(reinterpret_cast<Any>(&old));
        if (HUD::DOES_BLIP_EXIST(marker)) return;
    }
    marker = 0;
    markerEntity = {};
    markerFollowsByPosition = false;
    markerPauseMapOnly = false;
    retryMarkerAt = 0;
}

void Vessel::clearRegistration() {
    removeMarker();
    // Retain the handle for another removal attempt if the engine deferred it.
    const int remaining = marker;
    *this = {};
    marker = remaining;
}

bool Vessel::knownBoatExists() const {
    return exists(tracked) && modelOf(tracked) == record.model;
}

bool Vessel::liveBoatExists() const {
    return knownBoatExists() && !ENTITY::IS_ENTITY_DEAD(tracked);
}

void Vessel::updateMinimapVisibility(Vehicle live) {
    const Ped player = PLAYER::PLAYER_PED_ID();
    const bool driving = live.valid() && player.valid() && VEHICLE::GET_DRIVER_OF_VEHICLE(live) == player;
    if (driving == markerPauseMapOnly) return;
    const bool changed = driving ? MAP::BLIP_ADD_MODIFIER(marker, pauseMapOnlyModifier)
                                 : MAP::BLIP_REMOVE_MODIFIER(marker, pauseMapOnlyModifier);
    if (changed) markerPauseMapOnly = driving;
}

enum class FleetState { Empty, Stored, Requested, Active, Unresolved };

FleetState fleetState(const Vessel& v) {
    if (!v.record.model) return FleetState::Empty;
    if (v.record.status == Status::DeliveryPending) return FleetState::Unresolved;
    if (v.returning) return FleetState::Stored;
    if (phoneCallUntil && &v == &vessels[selectedSlot] && !v.liveBoatExists()) return FleetState::Requested;
    return v.record.status == Status::LastSeen && v.liveBoatExists()
        ? FleetState::Active : FleetState::Stored;
}

Hash driverModifier(Ped player) {
    for (Hash id : {0x072B3FF4u, 0xD058819Fu}) {
        const auto character = PERSCHAR::VI_GET_PERSISTENT_CHARACTER(id);
        if (character.valid() && PERSCHAR::_GET_PERSCHAR_PED_INDEX(character) == player)
            return id == 0x072B3FF4u ? jasonPersonalModifier : luciaPersonalModifier;
    }
    return 0;
}

void Vessel::maintainMarker() {
    if (fleetState(*this) != FleetState::Active) return removeMarker();
    const Vehicle live = tracked;
    const auto player = PLAYER::PLAYER_PED_ID();
    // Driving a partner's assigned boat does not transfer their delivery slot.
    if (!ownerModifier && player.valid() && VEHICLE::GET_DRIVER_OF_VEHICLE(live) == player)
        if (const auto driver = driverModifier(player)) assignTo(driver);
    if (marker > 0) {
        if (HUD::DOES_BLIP_EXIST(marker) && markerEntity == live && (!markerModifier || markerModifier == ownerModifier)) {
            if (!markerModifier && ownerModifier && GetTickCount64() >= retryMarkerAt) {
                retryMarkerAt = GetTickCount64() + 3000;
                if (MAP::BLIP_ADD_MODIFIER(marker, ownerModifier)) markerModifier = ownerModifier;
            }
            if (markerFollowsByPosition) HUD::SET_BLIP_COORDS(marker, ENTITY::GET_ENTITY_COORDS(live, FALSE));
            updateMinimapVisibility(live);
            return;
        }
        removeMarker();
        if (marker > 0) return;
    }
    const auto now = GetTickCount64();
    if (now < retryMarkerAt) return;
    retryMarkerAt = now + 3000;
    const Hash style = mapVehicleStyle;
    marker = MAP::BLIP_ADD_FOR_ENTITY(style, live, 0, 0, {}, TRUE);
    if (marker <= 0 || !HUD::DOES_BLIP_EXIST(marker)) {
        marker = MAP::BLIP_ADD_FOR_COORDS(style, ENTITY::GET_ENTITY_COORDS(live, FALSE));
        markerFollowsByPosition = marker > 0;
    }
    if (marker > 0 && HUD::DOES_BLIP_EXIST(marker)) {
        markerEntity = live;
        markerModifier = ownerModifier;
        if (!MAP::BLIP_ADD_MODIFIER(marker, personalBoatStyle)) HUD::SET_BLIP_SPRITE(marker, boatSprite, TRUE);
        if (ownerModifier && !MAP::BLIP_ADD_MODIFIER(marker, ownerModifier)) {
            markerModifier = 0;
            logLine("Personal Vessel: personal modifier declined.");
        }
        updateMinimapVisibility(live);
        markerFailureLogged = false;
        logLine(markerFollowsByPosition ? "Personal Vessel: following the live boat by position."
                  : "Personal Vessel: live boat marker attached.");
    } else if (!markerFailureLogged) {
        marker = 0;
        markerFailureLogged = true;
        logLine("Personal Vessel: game has not accepted the boat marker.");
    } else {
        marker = 0;
    }
}
