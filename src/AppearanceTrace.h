// One read-only sample. No setters, entity addresses, player IDs or registry writes.
namespace appearance {
constexpr uint64_t rgbNative=0xCC9674C536710C5Cull; // 08d17348:54a3cd and 6fce7d
struct Field {const char* name; Hash slot; bool colour=false;};
constexpr Field fields[]={
    {"paint1_colour",0xfdb508cb,true},{"paint1_specular",0xace68306},
    {"paint2_colour",0x96853611,true},{"paint2_specular",0x7f520968},
    {"paint3_colour",0x5a3d8325,true},{"paint3_specular",0x05271c29},
    {"paint4_colour",0xe2a9482f,true},{"paint4_specular",0x68dbe4f2},
    {"paint5_colour",0xca4430c4,true},{"paint5_specular",0x69d2023b},
    {"livery",0x805d8f10},{"body_kit",0x9bbfb64c},{"related_unknown",0x8a4a3454},
    {"cargo",0xf225a922}
};
void inspect(const Field& f,Vehicle boat) {
    const Hash item=vh::invoke<Hash>(equipment::get,boat,f.slot);
    char line[224],detail[100]{};
    if(f.colour && item && item!=UINT32_MAX && nativeExists(rgbNative)) {
        // Use separate aligned output lanes. Keep failed calls distinct from black.
        struct alignas(16) Output {int32_t value=-1; int32_t pad[3]{};};
        Output r,g,b;
        const bool ok=vh::invoke<BOOL>(rgbNative,item,&r,&g,&b)!=0;
        auto byte=[](int v){return v>=0 && v<=255;};
        if(ok && byte(r.value) && byte(g.value) && byte(b.value))
            std::snprintf(detail,sizeof(detail)," rgb=%d,%d,%d",r.value,g.value,b.value);
        else std::snprintf(detail,sizeof(detail)," rgb=unknown success=%d raw=%08x,%08x,%08x",
                           int(ok),unsigned(r.value),unsigned(g.value),unsigned(b.value));
    }
    std::snprintf(line,sizeof(line),"Appearance: field=%s slot=%08x item=%08x%s",f.name,f.slot,item,detail);
    logLine(line);
}
void snapshot(Ped actor) {
    const Vehicle boat=PED::GET_VEHICLE_PED_IS_USING(actor,FALSE);
    if(!exists(boat) || ENTITY::IS_ENTITY_DEAD(boat) || VEHICLE::GET_DRIVER_OF_VEHICLE(boat)!=actor ||
       !vh::invoke<bool>(boatNative,modelOf(boat)) || !(ENTITY::GET_ENTITY_SPEED(boat)<=maxRegistrationSpeed))
        return tell("Stop at the helm of a boat to capture its appearance.");
    if(!nativeExists(equipment::get)) return tell("Appearance lookup unavailable.");
    const auto pos=ENTITY::GET_ENTITY_COORDS(boat,FALSE);
    const auto bounds=readBounds(boat);
    const auto model=modelOf(boat);
    char line[230];
    std::snprintf(line,sizeof(line),"Appearance: begin model=%016llx xyz=%.3f,%.3f,%.3f heading=%.2f",
        static_cast<unsigned long long>(model),pos.x,pos.y,pos.z,ENTITY::GET_ENTITY_HEADING(boat));
    logLine(line);
    Record sample{};sample.model=model;
    identifyBoat(boat,sample);
    std::snprintf(line,sizeof(line),"Appearance: bounds valid=%d min=%.3f,%.3f,%.3f max=%.3f,%.3f,%.3f",
        int(validBounds(bounds)),bounds.minimum.x,bounds.minimum.y,bounds.minimum.z,
        bounds.maximum.x,bounds.maximum.y,bounds.maximum.z);
    logLine(line);
    for(const auto& field:fields) inspect(field,boat);
    paint::inspectTypes(boat);
    const bool full=capture::parts(boat,true);
    logLine(full?"Appearance: end":"Appearance: end (partial)");
    tell(full?"Boat appearance captured in ViceHook.log.":"Appearance captured without fitted list.");
}
}
