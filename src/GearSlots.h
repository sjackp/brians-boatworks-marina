// Only use the previously empty Combined Gear row. Keep a hull's factory
// combinations in that row whenever they exist.
unsigned accessory(uint64_t model,int action) {
    if(action!=4 || next(model,0,4)) return 0;
    if(model==0xc82c4abaac7897a2ull || model==0xca0d7cd291657c2aull) return 2;
    if(model==0x1d607a69053f1e1dull) return 3;
    return equipment::allowed(model,1,equipment::empty)?1:0;
}
struct Conflict {uint64_t model;Hash cargo,extra;};
constexpr Conflict conflicts[]={
#include "GearConflicts.inc"
};
bool compatible(uint64_t model,Hash cargo,Hash extra) {
    for(const auto& c:conflicts)
        if(model==c.model && cargo==c.cargo && extra==c.extra) return false;
    return true;
}
Hash fitted(Vehicle boat,unsigned index) {
    return vh::invoke<Hash>(equipment::get,boat,equipment::slots[index]);
}
struct Choices {
    Hash values[5]{}; // zero removes only this accessory
    unsigned count=1;
    unsigned index(Hash item) const {
        for(unsigned i=0;i<count;++i) if(values[i]==item) return i;
        return count;
    }
};
Choices accessories(Vehicle boat,uint64_t model,unsigned index) {
    Choices list{};
    Hash cargo=fitted(boat,0);
    if(cargo && (!equipment::allowed(model,0,cargo) || !equipment::matches(cargo,0))) return list;
    for(const auto& x:equipment::extras)
        if(x.model==model && x.slot==equipment::slots[index] &&
           compatible(model,cargo,x.item) && equipment::matches(x.item,index) &&
           list.count<std::size(list.values)) list.values[list.count++]=x.item;
    return list;
}
bool safePair(Vehicle boat,uint64_t model,unsigned index,Hash target) {
    if(!target) return true;
    if(index) return compatible(model,fitted(boat,0),target);
    for(unsigned i=1;i<4;++i) if(equipment::allowed(model,i,equipment::empty) &&
        !compatible(model,target,fitted(boat,i))) return false;
    return true;
}
void rememberOtherSlots() {
    for(unsigned i=0;i<4;++i) if(i!=edit.index && equipment::allowed(edit.model,i,equipment::empty))
        edit.others[i]=fitted(edit.boat,i);
}
bool unchanged() {
    for(unsigned i=0;i<4;++i) if(i!=edit.index && equipment::allowed(edit.model,i,equipment::empty)
        && edit.others[i]!=fitted(edit.boat,i)) return false;
    return true;
}
