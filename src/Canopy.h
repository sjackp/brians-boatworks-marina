namespace canopy {
constexpr uint64_t s23=0xc82c4abaac7897a2ull;
constexpr Hash roof=0xbc96a7e5u, canvas=0x9958036du, hardtop=0xab91a7e0u;
struct Saved {uint64_t model; Hash slot,item;};
struct Options {uint64_t model;Hash items[6];};
// Direct vehicleinfo roof rows, also checked against the live category getter.
constexpr Options catalogue[]={
    {0x10880FEC5B245C35ull,{0xb00ad7b8u}}, // Airboat 09
    {0xC82C4ABAAC7897A2ull,{0x9958036du,0xab91a7e0u}}, // S23 CCS
    {0xCA0D7CD291657C2Aull,{0xc676c408u,0xd4e560e5u}}, // Como
    {0x4788466D317AC90Cull,{0x56343997u,0x437d1429u,0x29c760beu}}, // L35P
    {0xAF87F68524660D3Cull,{0x2c8bbbf1u,0x9d42a48eu}}, // L20S
    {0xFA7E8F53297907DCull,{0x5e7d27bcu,0x6d5f405cu,0x24c7af2eu,0x6af3bb85u,0x76cb5858u,0x8901fcc5u}}, // Tao
};
const Options* find(uint64_t model) {
    for(const auto& options:catalogue) if(options.model==model) return &options;
    return nullptr;
}
int index(const Options& options,Hash item) {
    if(!item) return 0;
    for(int i=0;i<6;++i) if(options.items[i]==item) return i+1;
    return -1;
}
Hash next(const Options& options,int i) {return i>=0 && i<6?options.items[i]:0;}
Hash current(Vehicle boat) {return vh::invoke<Hash>(equipment::get,boat,roof);}
bool save(const Vessel& v,Hash item) {
    const auto* options=find(v.record.model);
    if(!options || index(*options,item)<0) return false;
    const Saved state{v.record.model,roof,item};
    const auto path=roofPath(&v-vessels.data()),tmp=path+L".tmp";
    HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return false;
    DWORD bytes=0;
    const bool ok=WriteFile(file,&state,sizeof(state),&bytes,nullptr) && bytes==sizeof(state) && FlushFileBuffers(file);
    if(CloseHandle(file) && ok && MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(tmp.c_str());
    return false;
}
// Zero in a saved record explicitly means bare. A missing file leaves a legacy spawn alone.
bool fit(Vehicle boat,Ped actor,Hash target,bool shop) {
    if(!exists(boat)) return false;
    const auto* options=find(modelOf(boat));
    if(!options || index(*options,target)<0 || !equipment::supported() ||
       (target && vh::invoke<Hash>(equipment::category,target)!=roof)) return false;
    auto safe=[&] {
        if(!freeRoamScene() || PLAYER::PLAYER_PED_ID()!=actor || !exists(boat) ||
           modelOf(boat)!=options->model || ENTITY::IS_ENTITY_DEAD(boat)) return false;
        const auto driver=VEHICLE::GET_DRIVER_OF_VEHICLE(boat);
        return shop ? driver==actor : !exists(driver) && VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(boat)==0;
    };
    if(!safe()) return false;
    const Hash old=current(boat);
    if(index(*options,old)<0) return false;
    if(old==target) return true;
    const auto start=GetTickCount64();
    if(old) vh::invoke<void>(equipment::removeItem,boat,old);
    bool issued=false;
    while(GetTickCount64()-start<3000) {
        WAIT(0);
        if(!safe()) return false;
        const auto item=current(boat);
        if(item==target) return true;
        if(item && item!=old) return false;
        if(!item && !issued) {
            vh::invoke<void>(equipment::fit,boat,target);
            issued=true;
        }
    }
    return false;
}
bool restore(const Vessel& v,Vehicle boat,Ped actor) {
    if(!find(v.record.model)) return true;
    Saved s{};
    const auto result=readRegistryFile(roofPath(&v-vessels.data()),&s,sizeof(s));
    if(result==LoadResult::Empty) return true;
    const bool ok=result==LoadResult::Loaded && s.model==v.record.model && s.slot==roof && exists(boat) && modelOf(boat)==s.model && fit(boat,actor,s.item,false);
    logLine(ok?"Canopy: delivery verified.":"Canopy: delivery unconfirmed. Saved selection retained.");
    return ok;
}
}
