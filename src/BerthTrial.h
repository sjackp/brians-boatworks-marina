// Isolated placement experiment. No fleet commit, anchor, or docking-state writes.
namespace berthTrial {
constexpr uint64_t key = 0x4788466d317ac90cull;
constexpr Vector3 site{-2562.30f,-5763.69f,0.f}; // f9374000:23328, 0.33 m outside measured L35P
constexpr float angle = 0.12581f; // radians along the berth
bool uncertain = false;
ULONGLONG confirmUntil = 0;
int selected = 0;
Vector3 targetSite = site;

bool loaded(Vector3 p) {
    if (ENTITY::HAS_COLLISION_LOADED_AROUND_POSITION(p)) return true;
    if (!nativeExists(0x9D5FCC36F5C8DF0Eull)) return false;
    STREAMING::REQUEST_COLLISION_AT_COORD(p);
    for (int i=0;i<12;++i) {
        WAIT(0);
        if (ENTITY::HAS_COLLISION_LOADED_AROUND_POSITION(p)) return true;
    }
    return false;
}

bool wet(Vector3 p,const Bounds& box,float surface) {
    for (int i=0;i<=2;++i) for (int j=0;j<=4;++j) {
        Vector3 q{p.x+box.minimum.x+(box.maximum.x-box.minimum.x)*i*.5f,
                  p.y+box.minimum.y+(box.maximum.y-box.minimum.y)*j*.25f,surface+2.f};
        float h=0;
        if (!waterHeight(q,h) || !(std::fabs(h-surface)<=.6f)) {
            char msg[180];
            std::snprintf(msg,sizeof(msg),"BerthTrial: water probe [%d,%d] xyz=%.3f,%.3f,%.3f height=%.3f center=%.3f",
                          i,j,q.x,q.y,q.z,h,surface);
            logLine(msg);
            return false;
        }
    }
    return true;
}

bool fleetConflict() {
    for (const auto& v : vessels)
        if (v.record.model == key || (trialBoat.valid() && v.tracked == trialBoat)) return true;
    return false;
}

void report() {
    const auto pos = ENTITY::GET_ENTITY_COORDS(trialBoat,FALSE);
    char msg[224];
    std::snprintf(msg,sizeof(msg),"BerthTrial: L35P target xy=%.3f,%.3f rad=%.5f actual xyz=%.3f,%.3f,%.3f heading=%.5f",
                  targetSite.x,targetSite.y,angle,pos.x,pos.y,pos.z,ENTITY::GET_ENTITY_HEADING(trialBoat));
    logLine(msg);
}

void place(Ped player) {
    const auto expires=confirmUntil;
    confirmUntil=0;
    if (uncertain) return tell("Dock trial unconfirmed. Restart before retrying.");
    if (exists(trialBoat)) {
        if (modelOf(trialBoat)==key) report();
        return tell("Test boat already present. Ctrl+Shift+8 removes it when empty.");
    }
    trialBoat = {};
    const auto origin = ENTITY::GET_ENTITY_COORDS(player,FALSE);
    if (saleReview || fleetConflict()) return tell("Dock test unavailable with an owned L35P or pending sale.");
    if (!deliveryStillSafe(player,origin) || !(distanceSquared(origin,site)<24.f*24.f))
        return tell("Stand on foot beside Dock 1 at Brian's Marina.");
    Vessel sample{};
    sample.record.model=key;
    sample.record.bounds.minimum={-1.39f,-4.86f,-.61f};
    sample.record.bounds.maximum={1.39f,3.47f,3.01f};
    auto box=sample.deliveryBounds();
    if (!validBounds(box) || box.maximum.x-box.minimum.x>11.f ||
        box.maximum.y-box.minimum.y>46.93f) return tell("Test boat dimensions unavailable or too large.");
    // Cover both zero yaw and berth yaw until the spawn and shape-test units are verified.
    const float xPad=angle*(std::max)(std::fabs(box.minimum.y),std::fabs(box.maximum.y));
    const float yPad=angle*(std::max)(std::fabs(box.minimum.x),std::fabs(box.maximum.x));
    box.minimum.x-=xPad; box.maximum.x+=xPad;
    box.minimum.y-=yPad; box.maximum.y+=yPad;
    const bool confirming=GetTickCount64()<expires;
    const char* failure="Dock 1 center water unavailable.";
    Vector3 p{};
    bool clear=false;
    for (int i=confirming?selected:0;i<=(confirming?selected:4);++i) {
        const float shift=.5f*i;
        p={site.x+shift*std::cos(angle),site.y+shift*std::sin(angle),origin.z+5.f};
        char msg[200];
        std::snprintf(msg,sizeof(msg),"BerthTrial: offset=%.1f xy=%.3f,%.3f box=(%.2f,%.2f,%.2f)..(%.2f,%.2f,%.2f)",
                      shift,p.x,p.y,box.minimum.x,box.minimum.y,box.minimum.z,box.maximum.x,box.maximum.y,box.maximum.z);
        logLine(msg);
        float water=0;
        if (!waterHeight(p,water) || !(std::fabs(water-origin.z)<6.f)) {
            logLine("BerthTrial: center water failed");
            continue;
        }
        p.z=water+.25f;
        if (!loaded(p)) {
            logLine("BerthTrial: collision streaming unavailable after retry");
            failure="Dock 1 collision still loading. Stay nearby and retry.";
            continue;
        }
        if (!deliveryStillSafe(player,origin)) return tell("Stay on shore during the dock test.");
        if (!wet(p,box,water)) {
            failure="Dock 1 hull water check failed. See ViceHook.log.";
            continue;
        }
        const auto result=checkWaterSpace(p,0,box,player);
        if (result==Clearance::Unavailable) return tell("Dock 1 collision query unavailable.");
        if (result!=Clearance::Clear) {
            failure="Dock 1 clearance blocked. See ViceHook.log.";
            continue;
        }
        if (!deliveryStillSafe(player,origin) || sample.matchingVehicleNear(p,10.f) || fleetConflict())
            return tell("Stay on shore and clear nearby L35Ps first.");
        selected=i;
        targetSite=p;
        clear=true;
        break;
    }
    if (!clear) return tell(failure);
    const auto now=GetTickCount64();
    if (!confirming || now>=expires) {
        confirmUntil=now+10000;
        return tell("Dock 1 clear. Repeat Ctrl+Shift+7 within 10s for a test L35P.");
    }
    uncertain=true;
    Vehicle result{};
    if (!spawnVehicle(key,p,angle,&result) || !exists(result) || modelOf(result)!=key ||
        !(distanceSquared(ENTITY::GET_ENTITY_COORDS(result,FALSE),p)<16.f))
        return tell("Dock trial unconfirmed. Repeat spawning locked.");
    trialBoat=result;
    uncertain=false;
    report();
    tell("Test L35P placed. Check Dock or Undock at the helm.");
}

void remove(Ped player) {
    confirmUntil=0;
    if (!exists(trialBoat) || modelOf(trialBoat)!=key || fleetConflict())
        return tell("No eligible test boat.");
    const auto origin=ENTITY::GET_ENTITY_COORDS(player,FALSE);
    const auto pos=ENTITY::GET_ENTITY_COORDS(trialBoat,FALSE);
    if (!deliveryStillSafe(player,origin) || !(distanceSquared(origin,pos)<24.f*24.f) ||
        !(distanceSquared(pos,site)<24.f*24.f) || ENTITY::IS_ENTITY_DEAD(trialBoat) ||
        exists(VEHICLE::GET_DRIVER_OF_VEHICLE(trialBoat)) ||
        VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(trialBoat)!=0 ||
        ENTITY::IS_ENTITY_ATTACHED(trialBoat) || !(ENTITY::GET_ENTITY_SPEED(trialBoat)<.4f))
        return tell("Leave the test boat empty and stopped near Dock 1. Stand ashore.");
    alignas(16) Vehicle target=trialBoat;
    VEHICLE::DELETE_VEHICLE(reinterpret_cast<Any>(&target));
    if (exists(trialBoat)) return tell("Test boat removal declined.");
    trialBoat={};
    tell("Test L35P removed.");
}
}
