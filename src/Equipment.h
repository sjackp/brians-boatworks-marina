// Disk order is fixed for fleet.v3. Zero means "not captured" (including v2 imports).
// Empty is an observed unoccupied slot. Never pass the sentinel to a game native.
namespace equipment {
constexpr Hash slots[]={0xf225a922u,0xd450d996u,0xac89920du,0x232d2b5fu};
constexpr Hash empty=UINT32_MAX;
struct Snapshot {
    Hash item[4]{};
    bool recorded() const {
        for(auto id:item) if(id) return true;
        return false;
    }
};
static_assert(sizeof(Snapshot)==16 && std::size(slots)==4);
struct Layout {
    uint64_t model;
    Hash item;
    unsigned rods,possible,holders,scuba,bags;
    bool incomplete,observed;
};
constexpr Layout layouts[]={
#include "EquipmentCatalog.inc"
};
struct Extra {uint64_t model; Hash slot,item;};
constexpr Extra extras[]={
#include "EquipmentExtras.inc"
};
bool allowed(uint64_t model,unsigned index,Hash item) {
    if(!index) {
        for(const auto& row:layouts)
            if(row.model==model && (item==empty || row.item==item)) return true;
    } else {
        for(const auto& row:extras)
            if(row.model==model && row.slot==slots[index] && (item==empty || row.item==item)) return true;
    }
    return false;
}
bool valid(uint64_t model,const Snapshot& saved) {
    for(unsigned i=0;i<std::size(slots);++i)
        if(saved.item[i] && !allowed(model,i,saved.item[i])) return false;
    return true;
}
constexpr uint64_t get=0x5F92584040AFFA8Bull, category=0xAC7E989CA0303B7Aull,
                   removeItem=0xBAF45734DD937C4Eull, fit=0xF8D9720AB9633C40ull;
bool supported() {
    return nativeExists(get) && nativeExists(category) && nativeExists(removeItem) && nativeExists(fit);
}
bool matches(Hash item,unsigned i) {
    return item && item!=empty && vh::invoke<Hash>(category,item)==slots[i];
}
void log(const char* stage,uint64_t model,const Snapshot& snap) {
    char line[188];
    std::snprintf(line,sizeof(line),"Equipment: %s model=%016llx cargo=%08x d450d996=%08x ac89920d=%08x 232d2b5f=%08x",
        stage,static_cast<unsigned long long>(model),snap.item[0],snap.item[1],snap.item[2],snap.item[3]);
    logLine(line);
}
bool ready(uint64_t model,const Snapshot& saved) {
    if(!saved.recorded()) return true;
    if(!valid(model,saved) || !supported()) return false;
    for(unsigned i=0;i<std::size(slots);++i) {
        Hash item=saved.item[i];
        if(item && item!=empty && !matches(item,i)) return false;
    }
    return true;
}
bool capture(Vehicle boat,uint64_t model,Snapshot& out) {
    if(!exists(boat) || modelOf(boat)!=model || ENTITY::IS_ENTITY_DEAD(boat)) return false;
    Snapshot next{};
    for(unsigned i=0;i<std::size(slots);++i) {
        if(!allowed(model,i,empty)) continue;
        if(!supported()) return false;
        Hash item=vh::invoke<Hash>(get,boat,slots[i]);
        if(item && !matches(item,i)) return false;
        if(item && !allowed(model,i,item)) {
            // Other slots can also hold appearance-only options. Leave those alone.
            if(i) continue;
            return false;
        }
        next.item[i]=item?item:empty;
    }
    out=next;
    log("captured",model,out);
    return true;
}

// Match the stock remove/fit pair, once per differing slot. The setter is asynchronous.
// Keep auxiliary changes ahead of Cargo so the final readback covers both.
bool restore(Vehicle boat,uint64_t model,const Snapshot& saved,Ped player) {
    if(!saved.recorded()) return true;
    if(!ready(model,saved)) return false;
    auto safe=[&] {
        return freeRoamScene() && PLAYER::PLAYER_PED_ID()==player && exists(boat) &&
               modelOf(boat)==model && !ENTITY::IS_ENTITY_DEAD(boat);
    };
    const auto start=GetTickCount64();
    ULONGLONG stable=0;
    bool applied[4]{};
    Snapshot seen{};
    while(GetTickCount64()-start<9000) {
        WAIT(0);
        if(!safe()) return false;
        auto now=GetTickCount64();
        if(now-start<700) continue;
        bool complete=true;
        for(unsigned i:{1u,2u,3u,0u}) {
            const Hash target=saved.item[i];
            if(!target) continue;
            const Hash old=vh::invoke<Hash>(get,boat,slots[i]);
            seen.item[i]=old?old:empty;
            if(seen.item[i]==target) continue;
            if(old && !matches(old,i)) return false;
            // An empty auxiliary slot must not remove unrelated trim on the new hull.
            if(old && !allowed(model,i,old)) {
                if(!i) return false;
                if(target==empty) continue;
                return false; // Never remove an unrecognized trim item to fit gear.
            }
            complete=false;
            if(applied[i]) continue;
            if(exists(VEHICLE::GET_DRIVER_OF_VEHICLE(boat)) ||
               VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(boat)!=0) return false;
            log("before refit",model,seen);
            if(old) vh::invoke<void>(removeItem,boat,old);
            if(target!=empty) vh::invoke<void>(fit,boat,target);
            applied[i]=true;
            break;
        }
        if(!complete) stable=0;
        else if(!stable) stable=now;
        else if(now-stable>=1500) {
            log("verified fitted slots",model,seen);
            return true;
        }
    }
    log("refit timeout",model,seen);
    return false;
}
}
