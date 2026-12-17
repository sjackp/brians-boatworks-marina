// Passive five-minute session. No entity or item addresses survive a sample.
namespace capture {
using saleBank::read;
using Addr=uintptr_t;
template<class F> F fn(Addr rva) {return reinterpret_cast<F>(Addr(getGameBase())+rva);}
bool imageOK() {
    static const bool ok=[] {
        constexpr uint64_t pairs[][2]={{0x350170,0x7156e820ec834856ull},{0xfe83b0,0x3d003e000025c889ull},
            {0xd35050,0x2276e820ec834856ull},{0x4e68150,0x3d003e000025c889ull},
            {0x4b40,0x5355575656415741ull},{0x4d9dab0,0x2a751049ff018b48ull}};
        uint64_t got=0;
        for(auto& p:pairs) if(!readImage(p[0],&got,8) || got!=p[1]) return false;
        return true;
    }();
    return ok;
}
struct Guard {
    Addr lock=Addr(getGameBase())+0xaad44e0;
    Guard(){fn<void(*)(Addr)>(0x4b40)(lock);}
    ~Guard(){fn<void(*)(Addr)>(0x4d9dab0)(lock);}
};
template<class E> Addr component(E ent,Addr resolve,Addr get) {
    auto object=fn<Addr(*)(E*)>(resolve)(&ent);
    uint32_t id=0;
    return object && read(object+0x9c,id) && id?fn<Addr(*)(uint32_t)>(get)(id):0;
}
struct Look {
    uint64_t items[512]{};
    unsigned count=0;
};
bool outfit(Ped actor,Look& next) {
    if(!imageOK()) return false;
    Guard guard;
    auto m=component(actor,0x350170,0xfe83b0);
    if(!m || !read(m+352,next.count) || !next.count || next.count>512) return false;
    for(unsigned j=0;j<next.count;j++) {
        Addr block=0,item=0;
        if(!read(m+360+(j/3)*8,block) || !block || !read(block+(j%3)*40,item) ||
           !item || !read(item+80,next.items[j])) return false;
    }
    return true;
}
bool parts(Vehicle boat,bool mapSlots=false) {
    uint32_t hashes[1024]{},count=0,kit=0;
    if(!imageOK()) {logLine("GearTrace: component signatures unavailable");return false;}
    {
        Guard guard;
        auto c=component(boat,0xd35050,0x4e68150);
        Addr list=0;
        bool ok=c && read(c+0x2e0,kit) && read(c+0x304,count) && count<=1024 &&
                read(c+0x308,list) && (!count || list);
        for(unsigned j=0;ok && j<count;j++) {
            Addr item=0;
            ok=read(list+8*j,item) && item && read(item+32,hashes[j]);
        }
        if(!ok) count=UINT32_MAX;
    }
    if(count==UINT32_MAX) {logLine("GearTrace: fitted items unavailable");return false;}
    char line[128];
    std::snprintf(line,sizeof(line),"GearTrace: kit=%08x items=%u",kit,count);
    logLine(line);
    for(unsigned j=0;j<count;j+=8) {
        int pos=std::snprintf(line,sizeof(line),"GearTrace: parts[%u]",j);
        for(unsigned k=j;k<count && k<j+8;k++) pos+=std::snprintf(line+pos,sizeof(line)-pos," %08x",hashes[k]);
        logLine(line);
    }
    // Resolve only after the component guard has been released.
    if(mapSlots && nativeExists(equipment::category)) {
        for(unsigned j=0;j<count;j++) {
            if(!hashes[j] || hashes[j]==UINT32_MAX) continue;
            auto slot=vh::invoke<Hash>(equipment::category,hashes[j]);
            std::snprintf(line,sizeof(line),"Appearance: fitted index=%u slot=%08x item=%08x",j,slot,hashes[j]);
            logLine(line);
        }
    }
    return count!=0;
}
struct Session {
    Vehicle boat{};
    Ped actor{};
    uint64_t model=0;
    ULONGLONG start=0,next=0,deckAt=0;
    Look last{};
    bool missing=false, paused=false;
    Entity previousTarget{};
} session;
void stop(const char* why) {
    logLine(why);
    session={};
}
void toggle(Ped actor,ULONGLONG now) {
    if(session.model) {stop("GearTrace: manual stop");return tell("Boat capture stopped.");}
    auto boat=PED::GET_VEHICLE_PED_IS_USING(actor,FALSE);
    if(!exists(boat) || VEHICLE::GET_DRIVER_OF_VEHICLE(boat)!=actor || !vh::invoke<bool>(boatNative,modelOf(boat)))
        return tell("Start capture at the helm of a boat.");
    session={boat,actor,modelOf(boat),now};
    Record sample{};
    sample.model=session.model;
    logLine("GearTrace: begin");
    identifyBoat(boat,sample);
    if(nativeExists(0x5F92584040AFFA8Bull)) {
        for(Hash slot:{0xfdb508cbu,0x96853611u,0x5a3d8325u,0x805d8f10u,0xf225a922u,
                       0xd450d996u,0xac89920du,0x232d2b5fu}) {
            auto hash=vh::invoke<Hash>(0x5F92584040AFFA8Bull,boat,slot);
            char line[90];
            std::snprintf(line,sizeof(line),"GearTrace: slot=%08x item=%08x",slot,hash);
            logLine(line);
        }
    }
    parts(boat);
    tell("Boat capture started. Use the gear. Ctrl+Shift+K stops capture.");
}
void tick(ULONGLONG now) {
    auto& s=session;
    if(!s.model || now<s.next) return;
    s.next=now+200;
    uint8_t mission=0;
    if(now-s.start>=300000 || !readImage(missionByteRva,&mission,1) || mission ||
       STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || PLAYER::PLAYER_PED_ID()!=s.actor ||
       !exists(s.actor) || ENTITY::IS_ENTITY_DEAD(s.actor) || !exists(s.boat) ||
       modelOf(s.boat)!=s.model || ENTITY::IS_ENTITY_DEAD(s.boat))
        return stop("GearTrace: ended (timeout, session or identity)");
    // An outfit transition can fade the screen while the same actor and hull remain valid.
    if(!CAM::IS_SCREEN_FADED_IN()) {
        if(!s.paused) logLine("GearTrace: screen fade");
        s.paused=true;
        return;
    }
    if(s.paused) {s.paused=false;s.deckAt=0;logLine("GearTrace: resumed");}
    const auto pos=ENTITY::GET_ENTITY_COORDS(s.actor,FALSE),origin=ENTITY::GET_ENTITY_COORDS(s.boat,FALSE);
    if(distanceSquared(pos,origin)>10000.f) return stop("GearTrace: out of range");
    Look look{};
    bool ok=outfit(s.actor,look);
    if(ok) std::sort(look.items,look.items+look.count);
    bool changed=ok && (s.missing || look.count!=s.last.count || std::memcmp(look.items,s.last.items,look.count*8));
    char line[212];
    const float a=ENTITY::GET_ENTITY_HEADING(s.boat)*degreesToRadians,x=pos.x-origin.x,y=pos.y-origin.y;
    const int scenario=nativeExists(0xAA78625DD2FA8E44ull)?TASK::_GET_SCENARIO_POINT_TYPE_PED_IS_USING(s.actor):-1;
    // 08d17348, 41a491 -> 41a4a1 -> 41a646. The scenario may reference the hull, a prop or neither.
    Entity target{};
    if(nativeExists(0x90ADCA6520866CCAull) && nativeExists(0x69186B2E7BEB8A53ull) && nativeExists(0x1682C3978B98E9A1ull)) {
        auto point=TASK::_GET_SCENARIO_POINT_PED_IS_USING(s.actor,FALSE);
        if(point.valid() && TASK::DOES_SCENARIO_POINT_EXIST(point)) {
            auto owner=TASK::_GET_SCENARIO_POINT_ENTITY(point);
            if(exists(owner)) target=owner;
        }
    }
    if(target!=s.previousTarget) {
        std::snprintf(line,sizeof(line),"GearTrace: scenario entity model=%016llx hull=%d",target.valid()?modelOf(target):0ull,int(target==s.boat));
        logLine(line);
        s.previousTarget=target;
        s.deckAt=0;
    }
    const int swim=nativeExists(0xED6A4B3D621CD89Cull)?int(PED::IS_PED_SWIMMING(s.actor)):-1;
    const int submerged=nativeExists(0xAC66D0CB3FDB7965ull)?int(PED::IS_PED_SWIMMING_UNDER_WATER(s.actor)):-1;
    std::snprintf(line,sizeof(line),"GearTrace: t=%llu helm=%d local=(%.2f,%.2f,%.2f) context=%d scenario=%08x swim=%d submerged=%d worn=%d",
        now-s.start,int(VEHICLE::GET_DRIVER_OF_VEHICLE(s.boat)==s.actor),x*std::cos(a)+y*std::sin(a),y*std::cos(a)-x*std::sin(a),pos.z-origin.z,
        int(!!PAD::IS_CONTROL_PRESSED(0,contextAction)),unsigned(scenario),swim,submerged,ok?int(look.count):-1);
    logLine(line);
    if(changed) {
        auto delta=[&](const Look& from,const Look& to,char sign) {
            for(unsigned j=0;j<from.count;j++) if(!std::binary_search(to.items,to.items+to.count,from.items[j])) {
                auto k=from.items[j];
                std::snprintf(line,sizeof(line),"GearTrace: %c category=%08x item=%08x",sign,unsigned(k>>32),unsigned(k));
                logLine(line);
            }
        };
        delta(s.last,look,'-');delta(look,s.last,'+');
        s.last=look;
    }
    s.missing=!ok;
    if(now>=s.deckAt || changed) {
        Deck deck{};
        if(!readDeck(s.boat,deck,true,target)) logLine("GearTrace: deck unavailable");
        s.deckAt=now+1000;
    }
}
}
