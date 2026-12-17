// The stock vehicle manager tags hulls it adopts with an integer ID (08d17348, 17ca1d94,
// 48391b87:1529). Live 4FC20426: a hull spawned by this mod carried 1324e911.
// Only ever touch the exact handle being retired. Unregistered boats keep their IDs.
#include "StockForget.h"
namespace stockId {
constexpr int key=0x45eebd7d;
bool supported() {
    static const bool ok=nativeExists(0xCB9B2320262E3240ull) && nativeExists(0x889D0264BB249D8Dull) &&
        nativeExists(0x85F775E2D4580A78ull) && nativeExists(0x3F960D8D8DCAAD87ull);
    return ok && DECORATOR::DECOR_IS_REGISTERED_AS_TYPE(key,3);
}
uint32_t read(Vehicle boat) {
    if(!exists(boat) || !supported() || !DECORATOR::DECOR_EXIST_ON(boat,key)) return 0;
    return uint32_t(DECORATOR::DECOR_GET_INT(boat,key));
}
void log(const char* event,Vehicle boat,uint32_t id) {
    char line[176];
    std::snprintf(line,sizeof(line),"Stock vehicle id: %s id=%08x hull=%llx/%llx model=%016llx mission=%d",event,id,
        static_cast<unsigned long long>(boat.a),static_cast<unsigned long long>(boat.b),
        static_cast<unsigned long long>(modelOf(boat)),int(ENTITY::IS_ENTITY_A_MISSION_ENTITY(boat)));
    logLine(line);
}
// Stock 0e8e47d1:2caf35 returns refusal 3 for a vehicle carrying this before it can be kept as
// the last vehicle. 0e8e47d1:40b80a sets it to true on its own hulls. Only our boats get it.
constexpr int keepRefused=0x34482059;
bool refused(Vehicle boat) {
    return DECORATOR::DECOR_EXIST_ON(boat,keepRefused) && DECORATOR::DECOR_GET_BOOL(boat,keepRefused);
}
void decline(Vehicle boat) {
    if(!exists(boat) || !supported() || !nativeExists(0x64E3C88D01D91B9Full) || !nativeExists(0x8E544E68210C0E4Full) ||
       !DECORATOR::DECOR_IS_REGISTERED_AS_TYPE(keepRefused,2) || refused(boat)) return;
    DECORATOR::DECOR_SET_BOOL(boat,keepRefused,TRUE);
    log(refused(boat)?"hull marked as not keepable":"not keepable mark refused",boat,read(boat));
}
RetiredIds<Vehicle,16> retired;
// 12CB120(event hash, payload, size) queues a script event, as _SUBMIT_SCRIPT_EVENT does.
// 0e8e47d1:3a0e4e answers 67F396F2 by dropping that one vehicle ID, its icon and saved state.
void forget(Vehicle hull,uint32_t id) {
    constexpr uintptr_t queueRva=0x12cb120;
    constexpr uint8_t expected[]={0x56,0x48,0x81,0xec,0x00,0x02,0x00,0x00,0x48,0x89,0xd0,0x89,0xca,0x45,0x0f,0xb7,0xc8};
    uint8_t bytes[sizeof(expected)]{};
    const bool known=readImage(queueRva,bytes,sizeof(bytes)) && !std::memcmp(bytes,expected,sizeof(bytes));
    if(known) {
        const VehicleGoneEvent event{{uint64_t(hull.a),uint64_t(hull.b)},id,1,0,0};
        const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
        reinterpret_cast<void(__fastcall*)(uint32_t,const void*,uint16_t)>(base+queueRva)(0x67f396f2,&event,sizeof(event));
    }
    char line[96];
    std::snprintf(line,sizeof(line),"Stock vehicle id: forget request id=%08x %s",id,known?"sent":"unsupported");
    logLine(line);
}
void release(Vehicle boat) {
    const auto id=read(boat);
    if(!id) return;
    if(!retired.add(boat,id)) log("retired list full",boat,id);
    DECORATOR::DECOR_REMOVE(boat,key);
    log(read(boat)?"release refused":"released before removal",boat,id);
}
// Mark any hull that predates the mark, then report adoptions and untracked copies.
void observe() {
    retired.poll([](Vehicle hull){return exists(hull);},forget);
    static std::array<Vehicle,maxVessels> marked{};
    static std::array<uint32_t,maxVessels> last{};
    static Vehicle reported{};
    for(size_t i=0;i<maxVessels;++i) {
        if(!(vessels[i].tracked==marked[i]) && vessels[i].liveBoatExists()) {
            marked[i]=vessels[i].tracked;
            decline(marked[i]);
        }
        const auto id=vessels[i].tracked.valid()?read(vessels[i].tracked):0;
        if(id && id!=last[i]) log("stock manager adopted vessel",vessels[i].tracked,id);
        last[i]=id;
    }
    const Vehicle recent=PLAYER::GET_PLAYERS_LAST_VEHICLE();
    if(!exists(recent) || recent==reported) return;
    bool stored=false;
    for(const auto& v:vessels) {
        if(v.tracked==recent) return;
        stored|=v.record.model && v.record.model==modelOf(recent);
    }
    if(!stored) return;
    reported=recent;
    log("untracked copy of a registered model",recent,read(recent));
}
}
