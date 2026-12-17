// Native Equipment page. Preview one supported equipment slot, never a whole component list.
namespace gearShop {
using equipment::Layout;
void resetTrial(Vehicle);
Vessel* owner(Vehicle,uint64_t);
struct Preview {
    Vehicle boat{};
    Ped actor{};
    uint64_t model=0;
    Hash original=0, previous=0, wanted=0;
    ULONGLONG due=0, deadline=0;
    bool cancel=false, restoring=false, confirm=false;
    Hash draft=0;
    unsigned index=0;
    Hash others[4]{};
} edit;
bool busy(){return edit.model!=0;}
bool eligible(const Layout& r,int filter) {
    if(r.incomplete && !r.observed) return false;
    switch(filter) {
        case 1:return r.rods!=0;
        case 2:return r.scuba!=0;
        case 3:return r.bags!=0;
        case 4:return int(r.rods!=0)+int(r.scuba!=0)+int(r.bags!=0)>=2;
        case 5:return true;
        default:return false;
    }
}
// Numbers are 1-based in the model's raw catalog, including any skipped rows.
unsigned number(uint64_t model,Hash item) {
    unsigned n=0;
    for(const auto& r:equipment::layouts) if(r.model==model) {
        ++n;
        if(r.item==item) return n;
    }
    return 0;
}
const Layout* next(uint64_t model,Hash current,int filter,int direction=1) {
    const Layout *first=nullptr,*last=nullptr,*before=nullptr;
    bool found=false;
    for(const auto& r:equipment::layouts) {
        if(r.model!=model || !eligible(r,filter)) continue;
        if(!first) first=&r;
        if(found && direction>0) return &r;
        if(r.item==current) { found=true; before=last; }
        last=&r;
    }
    return direction>0?first:before?before:last;
}
#include "GearSlots.h"
Note label(uint64_t model,Hash item) {
    const unsigned n=number(model,item);
    if(n>12 || (!n && item)) return Note::Unavailable;
    return static_cast<Note>(int(Note::GearID0)+n);
}
bool validItem(uint64_t model,Hash item,unsigned index=0) {
    return item!=equipment::empty && equipment::allowed(model,index,item?item:equipment::empty)
        && (!item || equipment::matches(item,index));
}
Hash read(Vehicle boat){return vh::invoke<Hash>(equipment::get,boat,equipment::slots[0]);}
void notify(Note note) {
    if(marina.requestedShop && marina.page==1 && marina.boat==edit.boat) feedback::show(note);
}
void finish(Note note) {
    if(note==Note::GearError) logLine("GearShop: fit or rollback unconfirmed. Stored record unchanged.");
    notify(note);
    edit={};
}
void highlight(int action) {
    if(!currentBoat()) return feedback::show(Note::NeedBoat);
    if(saleReview) return feedback::show(Note::Pending);
    if(!equipment::supported() || !equipment::allowed(marina.model,0,equipment::empty))
        return feedback::show(Note::Unavailable);
    if(auto index=accessory(marina.model,action)) {
        Hash item=fitted(marina.boat,index);
        if(!validItem(marina.model,item,index)) return feedback::show(Note::Unavailable);
        auto list=accessories(marina.boat,marina.model,index);
        if(list.count==1 && !item) return feedback::show(Note::GearNone);
        return feedback::show(Note::GearPick);
    }
    if(action<=5 && !next(marina.model,0,action)) return feedback::show(Note::GearNone);
    if(edit.cancel) return feedback::show(Note::GearUndo);
    if(edit.confirm) return feedback::show(Note::GearBusy);
    feedback::show(label(marina.model,busy()?edit.draft:read(marina.boat)));
}
void apply(Hash old,Hash target,ULONGLONG now) {
    edit.previous=old;
    edit.wanted=target;
    edit.due=now+140;
    edit.deadline=now+5000;
    char msg[140];
    std::snprintf(msg,sizeof(msg),"GearShop: model=%016llx slot=%u original=%08x from=%08x to=%08x rollback=%d",
        static_cast<unsigned long long>(edit.model),edit.index,edit.original,old,target,int(edit.restoring));
    logLine(msg);
    if(old) vh::invoke<void>(equipment::removeItem,edit.boat,old);
    if(target) vh::invoke<void>(equipment::fit,edit.boat,target);
    if(edit.restoring) notify(Note::GearUndo);
}
void cancel() {
    if(!busy() || edit.cancel || edit.confirm) return;
    edit.cancel=true;
    notify(Note::GearUndo);
}
bool (*afterClear)(Vessel*)=nullptr;
void commitPreview() {
    auto* v=owner(edit.boat,edit.model);
    if(!v || saleReview || v->record.model!=edit.model ||
       VEHICLE::GET_DRIVER_OF_VEHICLE(edit.boat)!=edit.actor ||
       !(ENTITY::GET_ENTITY_SPEED(edit.boat)<=maxRegistrationSpeed)) {
        edit.confirm=false;cancel();return;
    }
    Record updated=v->record;
    equipment::Snapshot observed{};
    if(!equipment::capture(edit.boat,edit.model,observed) ||
       !unchanged() || observed.item[edit.index]!=(edit.draft?edit.draft:equipment::empty)) {
        edit.confirm=false;cancel();return;
    }
    updated.gear.item[edit.index]=observed.item[edit.index];
    if(edit.index) updated.gear.item[0]=observed.item[0];
    else if(auto slot=accessory(edit.model,4)) {
        if(observed.item[slot]) updated.gear.item[slot]=observed.item[slot];
    }
    if(!v->commit(updated)) {
        edit.confirm=false;
        cancel();
        notify(Note::Failed);
        return;
    }
    resetTrial(edit.boat);
    logLine("GearShop: saved verified equipment.");
    if(!edit.index && !edit.draft && afterClear && !afterClear(v)) return finish(Note::Failed);
    finish(Note::GearSaved);
}
void tick(ULONGLONG now) {
    if(!busy()) return;
    if(!exists(edit.boat) || modelOf(edit.boat)!=edit.model || ENTITY::IS_ENTITY_DEAD(edit.boat))
        return finish(Note::GearError);
    if(!marina.requestedShop || marina.boat!=edit.boat || marina.page!=1) cancel();
    if(!edit.due && !edit.cancel && !edit.confirm) return;
    if(now<edit.due) return;
    if(!freeRoamScene() || PLAYER::PLAYER_PED_ID()!=edit.actor || !equipment::supported())
        return finish(Note::GearError);
    const Hash actual=fitted(edit.boat,edit.index);
    if(!edit.cancel && !unchanged()) {
        edit.confirm=false;
        cancel();
    }
    if(actual!=edit.wanted && actual!=edit.original && actual!=edit.previous && actual)
        return finish(Note::GearError);
    if(edit.due && actual!=edit.wanted && now<edit.deadline) return;
    edit.due=0;
    if(edit.restoring) return finish(actual==edit.original?Note::GearBack:Note::GearError);
    if(actual!=edit.wanted) {
        edit.confirm=false;
        if(actual==edit.original) return finish(Note::GearError);
        cancel();
    }
    if(edit.cancel && actual==edit.original) return finish(Note::GearBack);
    if(!edit.cancel && actual==edit.draft) {
        if(edit.confirm) return commitPreview();
        return;
    }
    const auto driver=VEHICLE::GET_DRIVER_OF_VEHICLE(edit.boat);
    const auto target=edit.cancel?edit.original:edit.draft;
    if((exists(driver) && driver!=edit.actor) || (!edit.cancel && driver!=edit.actor) ||
        !(ENTITY::GET_ENTITY_SPEED(edit.boat)<=maxRegistrationSpeed) ||
        !validItem(edit.model,actual,edit.index) || !validItem(edit.model,target,edit.index) ||
        !safePair(edit.boat,edit.model,edit.index,target)) return finish(Note::GearError);
    edit.restoring=edit.cancel;
    apply(actual,target,now);
}
// A direction updates the visible draft immediately, even if a previous fit is still pending.
// Select confirms the displayed draft. Select on an untouched row picks the first matching layout.
void input(int action,int direction,ULONGLONG now) {
    if(action<1 || action>6 || (action==6 && direction)) return;
    if(!currentBoat() || saleReview || edit.confirm || edit.cancel || !equipment::supported())
        return highlight(action);
    if(!trialSettled(marina.boat) || VEHICLE::GET_DRIVER_OF_VEHICLE(marina.boat)!=marina.player ||
       !(ENTITY::GET_ENTITY_SPEED(marina.boat)<=maxRegistrationSpeed) ||
       (busy() && (edit.boat!=marina.boat || edit.actor!=marina.player || edit.model!=marina.model)))
        return feedback::show(Note::Changed);
    const unsigned index=accessory(marina.model,action);
    if(busy() && (edit.index!=index || !unchanged())) return feedback::show(Note::Changed);
    const Hash old=fitted(marina.boat,index);
    if(!edit.due && !validItem(marina.model,old,index)) return feedback::show(Note::Unavailable);
    if(busy() && !edit.due && old!=edit.wanted) return finish(Note::GearError);
    const Hash cursor=busy()?edit.draft:old;
    Hash target=0;
    if(index) {
        auto list=accessories(marina.boat,marina.model,index);
        const unsigned pos=list.index(cursor);
        if(!direction) target=cursor;
        else if(pos==list.count) target=0;
        else target=list.values[(pos+list.count+(direction<0?-1:1))%list.count];
    } else if(action!=6) {
        const auto* layout=next(marina.model,cursor,action,direction<0?-1:1);
        if(direction && layout) {
            auto* start=layout;
            while(!safePair(marina.boat,marina.model,0,layout->item)) {
                layout=next(marina.model,layout->item,action,direction);
                if(!layout || layout==start) return feedback::show(Note::GearNone);
            }
        }
        if(!layout) return feedback::show(Note::GearNone);
        if(!direction) {
            const auto* first=next(marina.model,0,action);
            bool matches=false;
            for(const auto& r:equipment::layouts)
                if(r.model==marina.model && r.item==cursor && eligible(r,action)) matches=true;
            target=matches?cursor:first->item;
        } else target=layout->item;
    }
    if(!validItem(marina.model,target,index) || !safePair(marina.boat,marina.model,index,target)) return feedback::show(Note::Unavailable);
    if(!busy()) {
        edit={marina.boat,marina.player,marina.model,old};
        edit.index=index;
        rememberOtherSlots();
        edit.wanted=old;
        resetTrial(marina.boat);
    }
    edit.draft=target;
    edit.confirm=!direction;
    char msg[130];
    std::snprintf(msg,sizeof(msg),"GearShop: %s row=%d layout=#%02u item=%08x",
        direction?"preview":"confirm",action,number(edit.model,target),target);
    logLine(msg);
    if(edit.confirm) notify(Note::GearBusy);
    marina.scanned=false;
    marina.deck={};
    if(!edit.due && old!=target) apply(old,target,now);
    else if(!edit.due && edit.confirm) tick(now);
}
}
