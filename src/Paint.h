namespace paint {
constexpr Hash slots[]={0xfdb508cb,0xace68306,0x96853611,0x7f520968,
    0x5a3d8325,0x05271c29,0xe2a9482f,0x68dbe4f2,0xca4430c4,0x69d2023b,0x805d8f10};
bool valid(unsigned i,Hash item) {
    return item && item!=UINT32_MAX && vh::invoke<Hash>(equipment::category,item)==slots[i];
}
Hash read(Vehicle boat,unsigned i) {return vh::invoke<Hash>(equipment::get,boat,slots[i]);}
// Resolve paint types through actual item categories, never guessed slot names.
constexpr Hash types[][3]={
        {0xfb76ceb1,0x11682522,0x3ec79964},{0x6fdfbf3f,0x642a68ca,0x3afa0810},
        {0xf33fd98e,0xde2f9a81,0x19a3fa89},{0x94c04466,0x9438ce08,0x10c5820e},
        {0x0428811b,0x2fd9ca46,0x05ac7c01}
    };
// Type items are independent of the paired colour and specular slots.
// Read only. Changing type can remove both paired items on channel one.
int swatchType(Vehicle boat,int channel) {
    if(!channel || channel>5 || !equipment::supported()) return 0;
    const auto& row=types[channel-1];
    auto slot=vh::invoke<Hash>(equipment::category,row[0]);
    if(!slot || slot==UINT32_MAX) return 0;
    Hash value=vh::invoke<Hash>(equipment::get,boat,slot);
    for(int i=0;i<3;++i) if(row[i]==value) return i+1;
    return 0;
}
void inspectTypes(Vehicle boat) {
    if(!equipment::supported()) return;
    for(unsigned i=0;i<5;++i) {
        Hash category=vh::invoke<Hash>(equipment::category,types[i][0]);
        Hash metal=vh::invoke<Hash>(equipment::category,types[i][1]);
        Hash matte=vh::invoke<Hash>(equipment::category,types[i][2]);
        Hash item=0;
        if(category && category!=UINT32_MAX && (category==metal || category==matte))
            item=vh::invoke<Hash>(equipment::get,boat,category);
        char msg[185];
        std::snprintf(msg,sizeof(msg),"Appearance: type%u categories gloss=%08x metallic=%08x matteMetallic=%08x fitted=%08x matched=%s",
            i+1,category,metal,matte,item,item==types[i][0]?"gloss":item==types[i][1]?"metallic":
            item==types[i][2]?"matte_metallic":"unknown");
        logLine(msg);
    }
}
bool capture(Vehicle boat,Paint& saved) {
    if(!equipment::supported() || !exists(boat) || ENTITY::IS_ENTITY_DEAD(boat)) return false;
    bool any=false;
    for(unsigned i=0;i<std::size(slots);++i) {
        Hash item=read(boat,i);
        if(valid(i,item)) {saved.item[i]=item;any=true;}
    }
    return any;
}
bool matches(Vehicle boat,const Paint& p) {
    for(unsigned i=0;i<std::size(slots);++i)
        if(p.item[i] && read(boat,i)!=p.item[i]) return false;
    return true;
}
bool ready(const Paint& p) {
    if(!equipment::supported()) return false;
    for(unsigned i=0;i<std::size(slots);++i)
        if(p.item[i] && !valid(i,p.item[i])) return false;
    return true;
}
bool fit(Vehicle boat,unsigned i,Hash target) {
    Hash old=read(boat,i);
    if(old==target) return true;
    // A preview that started without a livery rolls back by removing only the fitted livery.
    if((target ? !valid(i,target) : i!=10) || (old && !valid(i,old))) return false;
    char msg[115];
    std::snprintf(msg,sizeof(msg),"Paint: slot=%08x old=%08x target=%08x",slots[i],old,target);
    logLine(msg);
    if(old) vh::invoke<void>(equipment::removeItem,boat,old);
    if(target) vh::invoke<void>(equipment::fit,boat,target);
    return true;
}
bool restore(Vehicle boat,uint64_t model,const Paint& p,Ped player,bool bare=false) {
    if(!p.recorded() && !bare) return true;
    if(!ready(p)) return false;
    const auto start=GetTickCount64();
    ULONGLONG stable=0;
    unsigned cursor=0,waiting=11;
    while(GetTickCount64()-start<10000) {
        WAIT(0);
        if(!freeRoamScene() || PLAYER::PLAYER_PED_ID()!=player || !exists(boat) ||
           ENTITY::IS_ENTITY_DEAD(boat) || modelOf(boat)!=model) return false;
        auto now=GetTickCount64();
        if(now-start<700) continue;
        if(matches(boat,p) && (!bare || !read(boat,10))) {
            if(!stable) stable=now;
            if(now-stable>=500) {logLine("Paint: delivery verified.");return true;}
            continue;
        }
        stable=0;
        if(exists(VEHICLE::GET_DRIVER_OF_VEHICLE(boat)) ||
           VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(boat)!=0) return false;
        // Livery first. Wait for each requested item before changing another slot.
        if(waiting<11 && read(boat,waiting)!=p.item[waiting]) continue;
        while(cursor<11) {
            unsigned i=(cursor+10)%11;
            if((!p.item[i] && !(bare && i==10)) || read(boat,i)==p.item[i]) {++cursor;continue;}
            if(!fit(boat,i,p.item[i])) return false;
            waiting=i;
            ++cursor;
            break;
        }
    }
    logLine("Paint: delivery timeout.");
    return false;
}
}
