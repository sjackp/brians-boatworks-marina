// These are separate, script-owned objects. Never detach or delete a Cargo object.
namespace deckMix {
struct Part { Object ref{}; uint64_t model=0; bool hidden=false; ULONGLONG check=0; bool corrected=false; };
struct Deck {
    Vehicle boat{};
    uint64_t hull=0,saved=0,blocked=0,failed=0;
    Part parts[64]{};
    unsigned attempts[64]{};
    ULONGLONG refresh=0;
} decks[maxVessels];
struct Preview {
    Vessel* owner=nullptr;
    Vehicle boat{};
    const Mount* selected=nullptr;
    bool keep=false,released=false,failed=false;
} preview;
struct Request {uint64_t model=0; ULONGLONG deadline=0;} loading;
void release() {
    if(loading.model) vh::invoke<void>(releaseModelNative,loading.model);
    loading={};
}
bool active(){return preview.owner!=nullptr;}
void cancel(){
    if(active()) decks[preview.owner-vessels.data()].refresh=1;
    preview={};
}
bool ours(const Part& obj) {
    return obj.ref.valid() && exists(obj.ref) && modelOf(obj.ref)==obj.model;
}
bool remove(Part& obj) {
    if(ours(obj)) {
        if(ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(obj.ref)) return false;
        Object copy=obj.ref;
        OBJECT::DELETE_OBJECT(reinterpret_cast<Any>(&copy));
        if(ours(obj)) return false;
    }
    obj={};
    return true;
}
bool supported() {
    static const bool ok=[](){
        for(auto id:{0x5EF7C058F31248D7ull,0x7DDC3C721FC840F9ull,0x37B27ED0E86B4B03ull,0x3893EDB145357016ull,0x54F86920946442C7ull,0x6B68FAC1EAB5C3ADull,
            0x78DD3D9C6CE6EBD9ull,0x12D3576537BEEAC2ull,0xF6BAC47309907DF6ull,
            0x4F1ED7B7E7660CD7ull,0xF848F103C6D37271ull,0x622A2E49ED7C4747ull,
            0x9DB903CF05D701C5ull,0xD742B065B5269106ull}) if(!nativeExists(id)) return false;
        return true;
    }();
    return ok;
}
bool readOccupancy(Deck& d) {
    equipment::Snapshot s{};
    for(unsigned j=0;j<4;++j) if(equipment::allowed(d.hull,j,equipment::empty)) {
        Hash item=gearShop::fitted(d.boat,j);
        if(!j && item && !equipment::allowed(d.hull,j,item)) return false;
        s.item[j]=item;
    }
    d.blocked=occupied(d.hull,s);
    return true;
}
bool sync(size_t i) {
    auto& v=vessels[i];auto& d=decks[i];
    if(d.boat==v.tracked && d.hull==v.record.model) return true;
    for(auto& obj:d.parts) if(obj.ref.valid() && !remove(obj)) return false;
    d={};
    d.hull=v.record.model;d.boat=v.tracked;
    if(d.hull) d.saved=load(i,d.hull);
    // Preserve old mask numbering. Loose rod meshes lack the native rod holder.
    if(d.saved) for(const auto& p:mounts)
        if(p.hull==d.hull && p.group==1) d.saved&=~p.bit();
    if(d.hull && d.boat.valid()) {
        char line[112];
        std::snprintf(line,sizeof(line),"DeckMix: slot=%u saved mounts=%016llx",
                      unsigned(i+1),static_cast<unsigned long long>(d.saved));
        logLine(line);
    }
    return true;
}
// Called only after the stock Cargo commit (including an already empty slot).
bool clearSaved(Vessel* v) {
    const size_t i=v-vessels.data();
    if(!sync(i)) return false;
    auto& d=decks[i];
    if(!d.saved && !load(i,d.hull)) return true;
    for(auto& part:d.parts)
        if(ours(part) && ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(part.ref)) return false;
    if(!store(i,d.hull,0)) return false;
    d.saved=d.failed=0;
    d.refresh=1;
    logLine("DeckMix v5: custom configuration cleared.");
    return true;
}
bool ready(Vessel* v) {
    return v && currentBoat()==v && marina.requestedShop && marina.page==1 &&
        !saleReview && !gearShop::busy() && trialSettled(v->tracked) &&
        VEHICLE::GET_DRIVER_OF_VEHICLE(v->tracked)==marina.player &&
        ENTITY::GET_ENTITY_SPEED(v->tracked)<=maxRegistrationSpeed;
}
void close(Note note,ULONGLONG now) {
    cancel();
    gearPickerUI::visible(false);
    marina.picker=0;
    marina.nextAction=marina.pickerQuiet=now+320;
    feedback::show(note);
}
unsigned section(const Mount& p) {
    if(p.group!=5) return p.group;
    static constexpr uint64_t storage[]={
#include "StorageModels.inc"
    };
    for(auto model:storage) if(model==p.model) return 6;
    return 7;
}
bool factory(int group){return group==1 || group==5;}
void cycle(int group,int direction,ULONGLONG now) {
    if(factory(group)) return gearPickerUI::open(group,now,direction);
    auto* v=currentBoat();
    if(!ready(v) || !supported() || !equipment::supported()) return feedback::show(Note::Unavailable);
    const size_t i=v-vessels.data();
    auto& d=decks[i];
    if(!sync(i) || !readOccupancy(d)) return feedback::show(Note::GearError);
    const Mount* list[64]{};
    int count=0,pos=-1,numbering[64]{},id=0;
    for(const auto& p:mounts) if(p.hull==d.hull && section(p)==unsigned(group)) {
        ++id;
        if(!(p.bit()&d.saved) && ((p.bit()&d.blocked) || (p.conflicts&d.saved))) continue;
        if(&p==preview.selected) pos=count;
        numbering[count]=id;
        list[count++]=&p;
    }
    if(!count) return feedback::show(Note::GearNone);
    pos=pos<0?(direction<0?count-1:0):(pos+count+direction)%count;
    const auto* p=list[pos];
    d.failed&=~p->bit();
    d.attempts[p->index]=0;
    char line[128];
    std::snprintf(line,sizeof(line),"DeckMix v5: group=%d mount=%u option=%d/%d %s",group,p->number,pos+1,count,
                  (p->bit()&d.saved)?"remove":"add");
    logLine(line);
    preview={v,v->tracked,p,false,active() && preview.released,false};
    marina.picker=group;
    marina.pickerQuiet=now+130;
    gearPickerUI::visible(true);
    using namespace feedback;
    switchTo(gearId,partIds[numbering[pos]]);
    number(gearIndex,"gearindex",pos+1);
    number(gearCount,"gearcount",count);
    show((p->bit()&d.saved)?Note::GearRemove:Note::GearPick);
}
void handle(unsigned edges,ULONGLONG now) {
    if(edges&shopPad::back) return close(Note::GearBack,now);
    if(preview.keep) return;
    // Some native row events arrive alongside a directional pad press.
    if(edges&(shopPad::right|shopPad::down)) return cycle(marina.picker,1,now);
    if(edges&(shopPad::left|shopPad::up)) return cycle(marina.picker,-1,now);
    if(preview.released && !preview.failed && (edges&shopPad::accept) && now>=marina.pickerQuiet) {
        preview.keep=true;
        return feedback::show(Note::GearBusy);
    }
}
// Selection callbacks can trail a navigation press. Only a new physical
// Cross / A / Enter edge may open, commit or clear equipment.
bool route(int choice,unsigned edges,unsigned buttons,ULONGLONG now) {
    constexpr unsigned directions=shopPad::up|shopPad::down|shopPad::left|shopPad::right;
    if(active()) {
        if(buttons&directions) edges&=~shopPad::accept;
        if(!(buttons&shopPad::accept)) preview.released=true;
        handle(edges,now);
        return true;
    }
    if(marina.picker) {
        gearPickerUI::handle(choice,edges,buttons,now);
        return true;
    }
    if(marina.page!=1 || choice==25) return false;
    if(!(edges&shopPad::accept) || ((edges|buttons)&directions))
        return choice==26 || choice==27 || choice==28 || (choice>=19 && choice<=24);
    const int row=marina.row;
    if(row<24 || row>31 || now<marina.pickerQuiet) return true;
    if(row==31) {
        marina.pickerQuiet=now+350;
        gearShop::afterClear=clearSaved;
        gearShop::input(6,0,now);
    } else if(factory(row-23)) gearPickerUI::open(row-23,now,0);
    else cycle(row-23,1,now);
    return true;
}
// Measure in the mount frame after the game has advanced physics. Never
// apply a guessed model-wide height adjustment to an already correct fit.
bool checkPlacement(Part& part,const Deck& d,const Mount& p,ULONGLONG now) {
    if(!part.check || now<part.check) return true;
    part.check=0;
    if(!ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(part.ref,d.boat)) return false;
    int bone=ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(d.boat,int(p.bone));
    if(bone<0 || bone>=65535) return false;
    auto local=[&](Vector3 point){
        return ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(d.boat,point);
    };
    auto origin=local(ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(d.boat,bone));
    auto actual=local(ENTITY::GET_ENTITY_COORDS(part.ref,FALSE));
    float x=origin.x+p.pos.x-actual.x,y=origin.y+p.pos.y-actual.y,z=origin.z+p.pos.z-actual.z;
    float dist=x*x+y*y+z*z;
    if(dist<0.0009f) return true;
    char line[140];
    std::snprintf(line,sizeof(line),"DeckMix: model=%016llx mount error=(%.3f,%.3f,%.3f)",(unsigned long long)p.model,x,y,z);
    logLine(line);
    if(part.corrected || !(dist<=0.36f)) return false;
    auto pos=p.pos;
    pos.x+=x;pos.y+=y;pos.z+=z;
    ENTITY::ATTACH_ENTITY_TO_ENTITY(part.ref,d.boat,bone,pos,p.angles,FALSE,FALSE,FALSE,FALSE,2);
    part.corrected=true;
    part.check=now+150;
    return true;
}
enum class Fit {Wait,Done,Failed};
Fit attach(Deck& d,const Mount& p,ULONGLONG now) {
    int bone=ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(d.boat,int(p.bone));
    if(bone<0 || bone>=65535 || !vh::invoke<bool>(isModelValidNative,p.model)) return Fit::Failed;
    if(loading.model!=p.model) {
        release();
        vh::invoke<void>(requestModelNative,p.model,FALSE);
        loading={p.model,now+4000};
    }
    if(!vh::invoke<bool>(hasModelLoadedNative,p.model)) {
        if(now<loading.deadline) return Fit::Wait;
        release();return Fit::Failed;
    }
    auto& part=d.parts[p.index];
    // spawnObject yields. Keep the initial physics body clear of the hull
    // until collision and gravity are off, then use the original bone transform.
    auto at=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(d.boat,p.pos);
    at.z+=8.0f;
    Object obj{};
    bool ok=spawnObject(p.model,at,&obj);
    release();
    if(!ok || !exists(obj) || modelOf(obj)!=p.model) return Fit::Failed;
    part={obj,p.model};
    if(exists(d.boat) && modelOf(d.boat)==d.hull && !ENTITY::IS_ENTITY_DEAD(d.boat)) {
        ENTITY::SET_ENTITY_VISIBLE(obj,FALSE);
        ENTITY::SET_ENTITY_COLLISION(obj,FALSE,FALSE,FALSE);
        ENTITY::SET_ENTITY_HAS_GRAVITY(obj,FALSE);
        ENTITY::SET_ENTITY_NO_COLLISION_ENTITY(obj,d.boat,FALSE);
        ENTITY::ATTACH_ENTITY_TO_ENTITY(obj,d.boat,bone,p.pos,p.angles,FALSE,FALSE,FALSE,FALSE,2);
        if(ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(obj,d.boat)) {
            if((section(p)==4 || section(p)==6) && nativeExists(0xD3651963B68394E5ull) &&
               nativeExists(0xCB97E35A7D305AF1ull)) part.check=now+150;
            ENTITY::SET_ENTITY_VISIBLE(obj,TRUE);
            return Fit::Done;
        }
    }
    remove(part);
    return Fit::Failed;
}
void unavailable() {
    preview.failed=true;
    preview.keep=false;
    feedback::show(Note::GearError);
    logLine("DeckMix v5: unavailable preview, staying in picker.");
}
void tick(ULONGLONG now) {
    if(!active() && !loading.model && !gearShop::busy()) {
        bool work=false;
        for(size_t k=0;k<maxVessels;++k) {
            const auto& d=decks[k];
            if(d.hull!=vessels[k].record.model || d.boat!=vessels[k].tracked ||
               ((d.saved || d.refresh) && now>=d.refresh && d.boat.valid())) {work=true;break;}
        }
        if(!work) return;
    }
    if(!freeRoamScene()) return;
    if(loading.model && now>loading.deadline+1000 && !active()) release();
    if(active() && (!ready(preview.owner) || preview.boat!=preview.owner->tracked))
        return close(Note::Changed,now);
    if(gearShop::busy()) {
        // Suppress only conflicting additions during a stock preview. Keep the
        // objects alive through cancellation and recheck actual slots afterwards.
        for(auto& d:decks) if(d.saved && d.boat==gearShop::edit.boat && exists(d.boat)) {
            equipment::Snapshot target{};
            target.item[0]=gearShop::edit.cancel?gearShop::edit.original:gearShop::edit.draft;
            const auto mask=occupied(d.hull,target);
            for(unsigned i=0;i<64;++i) {
                auto& part=d.parts[i];
                const bool hide=(mask&(1ull<<i))!=0;
                if(part.hidden==hide || !ours(part) || ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(part.ref)) continue;
                ENTITY::SET_ENTITY_VISIBLE(part.ref,hide?FALSE:TRUE);
                part.hidden=hide;
            }
            d.refresh=1;
        }
        return;
    }
    for(size_t i=0;i<maxVessels;++i) {
        auto& v=vessels[i];auto& d=decks[i];
        const bool editing=preview.owner==&v;
        if(active() && !editing) continue;
        if(!sync(i) || !d.hull || !d.boat.valid()) continue;
        if(!editing && now<d.refresh) continue;
        if(!editing && !d.saved && !d.refresh) continue;
        if(!v.liveBoatExists()) {
            for(auto& obj:d.parts) if(obj.ref.valid()) remove(obj);
            d.refresh=now+1000;
            continue;
        }
        if(!supported() || !equipment::supported()) continue;
        if(!editing || preview.keep) {
            if(!readOccupancy(d)) {
                if(editing) return close(Note::GearError,now);
                d.refresh=now+1500;continue;
            }
        }
        const uint64_t bit=editing?preview.selected->bit():0;
        const uint64_t draft=d.saved^bit;
        const uint64_t desired=draft&~d.blocked;
        if(editing && (draft&bit&d.blocked)) return close(Note::Changed,now);
        d.refresh=now+700;
        for(unsigned j=0;j<64;++j) if(d.parts[j].ref.valid() && !(desired&(1ull<<j))) {
            auto& part=d.parts[j];
            // Removing a saved item is a reversible visibility preview. Deletion
            // runs only after a successful save and may need several frames.
            if(editing && (d.saved&(1ull<<j)) && ours(part)) {
                if(ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(part.ref)) return unavailable();
                if(!part.hidden) ENTITY::SET_ENTITY_VISIBLE(part.ref,FALSE);
                part.hidden=true;
                continue;
            }
            d.attempts[j]=0;
            if(!remove(part)) {
                d.refresh=now+100;
                if(editing && ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(part.ref)) unavailable();
                return;
            }
        }
        for(const auto& p:mounts) if(p.hull==d.hull && (desired&p.bit())) {
            auto& obj=d.parts[p.index];
            if(ours(obj)) {
                // A surviving object handle does not prove the mount survived streaming.
                // Reuse the normal bounded fit path, never take an item from a ped.
                if(!editing && !ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(obj.ref,d.boat) &&
                   !ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(obj.ref) && d.attempts[p.index]<2 &&
                   ENTITY::GET_ENTITY_SPEED(d.boat)<=maxRegistrationSpeed) {
                    if(remove(obj)) {
                        logLine("DeckMix: retrying detached saved mount.");
                        d.refresh=now+50;
                    }
                    return;
                }
                if(obj.check && !ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(obj.ref)) {
                    if(!checkPlacement(obj,d,p,now)) {
                        d.failed|=p.bit();
                        remove(obj);
                        if(editing && (p.bit()&bit)) return unavailable();
                        continue;
                    }
                    if(obj.check) {d.refresh=now+40;return;}
                }
                if(obj.hidden) {
                    ENTITY::SET_ENTITY_VISIBLE(obj.ref,TRUE);
                    obj.hidden=false;
                }
                if(!ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(obj.ref,d.boat) && editing && (p.bit()&bit))
                    return unavailable();
                continue;
            }
            if(d.failed&p.bit()) continue;
            if(!editing && !(ENTITY::GET_ENTITY_SPEED(d.boat)<=maxRegistrationSpeed)) continue;
            auto result=d.attempts[p.index]>=2 ? Fit::Failed : attach(d,p,now);
            if(result==Fit::Done) ++d.attempts[p.index];
            if(result==Fit::Failed) {
                d.failed|=p.bit();
                logLine("DeckMix: object attachment failed.");
                if(editing && (p.bit()&bit)) return unavailable();
            }
            d.refresh=now+50;
            return;
        }
        if(editing && preview.keep) {
            if(!store(i,d.hull,draft)) return close(Note::Failed,now);
            d.saved=draft;
            return close(Note::GearSaved,now);
        }
        if(!d.saved && !active()) d.refresh=0;
    }
}
}
