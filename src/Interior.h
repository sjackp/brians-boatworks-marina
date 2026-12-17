// Upholstery slots, separate from paint channels 1-5 and absent from fleet.v4.
// Live Clarion, 17 Dec 2026: A = seats and side panels, B = floor, C = bolsters, padding and wheel.
namespace interior {
constexpr Hash slots[]={0x32a87bf6u,0x7eb78bc5u,0xa00e9bb6u};
struct Trim {Hash item[3];bool any() const {return item[0] || item[1] || item[2];}};
struct Saved {uint64_t model;Hash item[3],reserved;};
constexpr Trim palette[]={
#include "InteriorPalette.inc"
};
#include "HullMap.inc"
bool valid(unsigned i,Hash item) {
    return item && item!=UINT32_MAX && vh::invoke<Hash>(equipment::category,item)==slots[i];
}
Hash read(Vehicle boat,unsigned i) {return vh::invoke<Hash>(equipment::get,boat,slots[i]);}
Trim capture(Vehicle boat) {
    Trim trim{};
    if(!exists(boat) || !equipment::supported()) return trim;
    for(unsigned i=0;i<3;++i) {
        const auto item=read(boat,i);
        if(valid(i,item)) trim.item[i]=item;
    }
    return trim;
}
bool fit(Vehicle boat,unsigned i,Hash target) {
    const auto old=read(boat,i);
    if(old==target) return true;
    if(!valid(i,target) || (old && !valid(i,old))) return false;
    char line[115];
    std::snprintf(line,sizeof(line),"Interior: slot=%08x old=%08x target=%08x",slots[i],old,target);
    logLine(line);
    if(old) vh::invoke<void>(equipment::removeItem,boat,old);
    vh::invoke<void>(equipment::fit,boat,target);
    return true;
}
bool save(const Vessel& v,const Trim& trim) {
    if(!v.record.model) return false;
    const Saved state{v.record.model,{trim.item[0],trim.item[1],trim.item[2]},0};
    const auto path=interiorPath(&v-vessels.data()),tmp=path+L".tmp";
    HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return false;
    DWORD bytes=0;
    const bool ok=WriteFile(file,&state,sizeof(state),&bytes,nullptr) && bytes==sizeof(state) && FlushFileBuffers(file);
    if(CloseHandle(file) && ok && MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(tmp.c_str());
    return false;
}
// A fresh hull gets a random factory trim. Boats registered before this existed
// keep whatever their first delivery shows, so the colours stop changing.
bool restore(const Vessel& v,Vehicle boat,Ped actor) {
    if(!equipment::supported()) return true;
    Saved s{};
    const auto result=readRegistryFile(interiorPath(&v-vessels.data()),&s,sizeof(s));
    if(result==LoadResult::Empty) {
        const auto trim=capture(boat);
        if(trim.any() && !save(v,trim)) logLine("Interior: could not keep the delivered trim.");
        return true;
    }
    if(result!=LoadResult::Loaded || s.model!=v.record.model || s.reserved) {
        logLine("Interior: saved trim unreadable. Delivered trim left alone.");
        return false;
    }
    for(unsigned i=0;i<3;++i) if(s.item[i]) {
        if(!valid(i,s.item[i])) return false;
        const auto start=GetTickCount64();
        for(bool issued=false;read(boat,i)!=s.item[i];WAIT(0)) {
            if(GetTickCount64()-start>=3000 || !freeRoamScene() || PLAYER::PLAYER_PED_ID()!=actor ||
               !exists(boat) || modelOf(boat)!=s.model || ENTITY::IS_ENTITY_DEAD(boat) ||
               exists(VEHICLE::GET_DRIVER_OF_VEHICLE(boat)) || VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(boat)!=0) {
                logLine("Interior: delivery unconfirmed. Saved trim retained.");
                return false;
            }
            if(!issued) {
                if(!fit(boat,i,s.item[i])) return false;
                issued=true;
            }
        }
    }
    logLine("Interior: delivery verified.");
    return true;
}
}
