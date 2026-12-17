// Session-only entity handles. A sale frees the registry slot immediately.
// Keep tracking each sold hull separately until the player has actually stepped clear.
struct SoldHull {
    Vehicle boat{};
    uint64_t model=0;
    bool managed=false;
    Ped driverToMove{};
    ULONGLONG clearSince=0, retryAt=0;
    bool matches(Vehicle b) const {return model && b==boat && exists(boat) && modelOf(boat)==model;}
    bool safe(Ped player) const {
        if(!freeRoamScene() || exists(VEHICLE::GET_DRIVER_OF_VEHICLE(boat)) ||
           VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(boat)!=0 || ENTITY::IS_ENTITY_ATTACHED(boat) ||
           (!managed && ENTITY::IS_ENTITY_A_MISSION_ENTITY(boat)) ||
           !(ENTITY::GET_ENTITY_SPEED(boat)<=maxRegistrationSpeed)) return false;
        if(nativeExists(0xB3C37BDC65DCFB59ull) && ENTITY::IS_ENTITY_TOUCHING_ENTITY(player,boat)) return false;
        const auto pos=ENTITY::GET_ENTITY_COORDS(boat,FALSE);
        const auto ped=ENTITY::GET_ENTITY_COORDS(player,FALSE);
        const auto hull=readBounds(boat);
        if(!validBounds(hull)) return distanceSquared(ped,pos)>30.f*30.f;
        const float angle=ENTITY::GET_ENTITY_HEADING(boat)*degreesToRadians;
        const float dx=ped.x-pos.x,dy=ped.y-pos.y;
        const float x=dx*std::cos(angle)+dy*std::sin(angle);
        const float y=dy*std::cos(angle)-dx*std::sin(angle);
        return x<hull.minimum.x-0.5f || x>hull.maximum.x+0.5f ||
               y<hull.minimum.y-0.5f || y>hull.maximum.y+0.5f;
    }
    void tick(Ped player,ULONGLONG now) {
        if(!model || now<retryAt) return;
        if(!matches(boat)) {
            logLine("Marina: sold entity handle retired.");
            *this={};
            return;
        }
        for(const auto& vessel:vessels) {
            if(vessel.record.model && vessel.tracked==boat) return;
        }
        if(exists(driverToMove) && player==driverToMove) {
            if(!freeRoamScene() ||
               VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(boat)!=0) return;
            constexpr Vector3 marinaDock{-2545.920f,-5793.084f,2.2545f};
            const auto position=ENTITY::GET_ENTITY_COORDS(player,FALSE);
            if(distanceSquared(position,marinaDock)>135.f*135.f) {
                driverToMove={};
                return;
            }
            if(!ENTITY::HAS_COLLISION_LOADED_AROUND_POSITION(marinaDock)) {
                STREAMING::REQUEST_COLLISION_AT_COORD(marinaDock);
                retryAt=now+250;
                return;
            }
            if(VEHICLE::GET_DRIVER_OF_VEHICLE(boat)==player) {
                TASK::TASK_LEAVE_ANY_VEHICLE(player,0,16);
                retryAt=now+1000;
                return;
            }
            if(!PED::IS_PED_IN_ANY_VEHICLE(player,TRUE,TRUE,TRUE)) {
                alignas(16) Vector3 landing{};
                if(nativeExists(0x75BE663549E37178ull) &&
                   PATHFIND::GET_SAFE_COORD_FOR_PED(marinaDock,TRUE,reinterpret_cast<Any>(&landing),0) &&
                   distanceSquared(landing,marinaDock)<15.f*15.f) {
                    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(player,landing,FALSE,FALSE,TRUE,-1.f);
                    logLine("Marina: moved sold vessel's driver to the dock.");
                } else logLine("Marina: no safe dock landing found.");
            }
            driverToMove={};
            return;
        }
        if(!exists(driverToMove)) driverToMove={};
        if(!safe(player)) {clearSince=0;return;}
        if(!clearSince) {clearSince=now;return;}
        if(now-clearSince<800) return;
        alignas(16) Vehicle target=boat;
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(boat,TRUE,FALSE);
        managed=true;
        stockId::release(boat);
        VEHICLE::DELETE_VEHICLE(reinterpret_cast<Any>(&target));
        if(matches(boat) && ENTITY::IS_ENTITY_A_MISSION_ENTITY(boat)) {
            alignas(16) Entity entity=boat;
            ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&entity));
        }
        if(matches(boat)) {
            retryAt=now+3000;
            logLine("Marina: sold hull still present after removal request. Will retry while clear.");
        } else {
            logLine("Marina: removed empty sold hull.");
            *this={};
        }
    }
};
struct SoldHulls {
    std::array<SoldHull,maxVessels> pending{};
    SoldHull* available() {
        for(auto& h:pending) if(!h.model) return &h;
        return nullptr;
    }
    bool matches(Vehicle boat) const {
        for(auto& h:pending) if(h.matches(boat)) return true;
        return false;
    }
    void tick(Ped player,ULONGLONG now) {
        for(auto& h:pending) h.tick(player,now);
    }
} soldHulls;

