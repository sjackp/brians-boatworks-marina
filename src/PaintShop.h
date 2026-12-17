namespace paintShop {
// Eleven recorded paint items followed by the three interior items.
constexpr unsigned parts=14;
struct Look {Hash item[parts];};
Hash readPart(Vehicle boat,unsigned i) {return i<11?paint::read(boat,i):interior::read(boat,i-11);}
bool validPart(unsigned i,Hash item) {return i<11?paint::valid(i,item):interior::valid(i-11,item);}
bool fitPart(Vehicle boat,unsigned i,Hash item) {return i<11?paint::fit(boat,i,item):interior::fit(boat,i-11,item);}
constexpr int channels=8; // 1-5 paint, 6-8 seats, floor and trim.
bool paired(int channel) {return channel && channel<=5;}
struct Edit {
    Vehicle boat{};
    Ped actor{};
    uint64_t model=0;
    Look original{},draft{};
    Hash cargo=0,stock=0;
    int channel=0;
    ULONGLONG quiet=0,deadline=0,stable=0,issued=0;
    ULONGLONG repeatAt=0;
    unsigned repeatDir=0;
    unsigned pending=parts;
    Hash target=0;
    bool keep=false,undo=false,liveryTouched=false,registration=false;
} e;
bool active(){return e.model!=0;}
struct Swatch {Hash item[6];};
constexpr Swatch palette[]={
#define SWATCH(name,...) {{__VA_ARGS__}},
#include "PaintPalette.inc"
#undef SWATCH
};
static_assert(std::size(palette)+1==std::size(feedback::paintNames));
struct Candidates {uint64_t hull;Hash items[8];};
constexpr Candidates liveries[]={
#include "LiveryItems.inc"
};
struct Choice {Hash color,finish;unsigned label;};
struct Options {
    Choice values[std::size(palette)+6]{};
    int count=0,index=0;
    int first=0;
    bool loaded=false,nativeScroll=false;
} cache[channels+1];
unsigned slot(int channel){return channel>5?unsigned(channel+5):channel?unsigned(channel-1)*2:10u;}
Options& options(int channel) {
    auto& list=cache[channel];
    if(list.loaded) return list;
    list.loaded=true;
    unsigned i=slot(channel);
    // Writes to an unseen area succeed without changing anything, so never offer it.
    if(!interior::paintShown(e.model,channel)) return list;
    if(channel>5 && interior::rowFor(e.model,channel-6)<0) return list;
    if(channel && !validPart(i,e.original.item[i])) return list;
    if(paired(channel) && !paint::valid(i+1,e.original.item[i+1])) return list;
    if(!channel) {
        if(!e.original.item[i] && paint::read(e.boat,i)) return list;
        if(e.stock) list.values[list.count++]={e.stock,0,0};
        list.values[list.count++]={0,0,0};
    }
    auto add=[&](Hash c,Hash f=0,unsigned label=0) {
        if(!validPart(i,c) || (paired(channel) && !paint::valid(i+1,f))) return;
        for(int j=0;j<list.count;++j) {
            auto& row=list.values[j];
            if(row.color==c && row.finish==f) {
                if(label) row.label=label;
                return;
            }
        }
        if(list.count<int(std::size(list.values))) list.values[list.count++]={c,f,label};
    };
    auto sample=[&](const auto& p){add(p.item[i],paired(channel)?p.item[i+1]:0);};
    if(!channel) {
        if(e.model==0x4788466d317ac90cull){add(0x1c73557d);add(0xaa8fd187);}
        if(e.model==0xc82c4abaac7897a2ull){add(0xb0d9aa70);add(0xf27d8f0f);}
        for(const auto& group:liveries) if(group.hull==e.model)
            for(auto item:group.items) if(item) add(item);
    } else if(channel>5) {
        unsigned label=0;
        for(const auto& row:interior::palette) add(row.item[channel-6],0,++label);
    } else if(channel<=3) {
        unsigned label=0;
        for(const auto& sw:palette) add(sw.item[i],sw.item[i+1],++label);
    } else if(channel==4) add(0xb6831b62,0xd8882d17);
    else if(channel==5) add(0x8ca22180,0xb37847d9);
    // Populate the catalogue first so reopening never promotes a saved design.
    sample(e.original);
    if(channel<=5) for(auto& v:vessels) if(v.record.model==e.model) sample(v.record.paint);
    if(!channel) {
        if(list.count==1 && !e.stock && !e.original.item[i]) list.count=0;
    }
    for(int k=0;k<list.count;++k) {
        if(list.values[k].color==e.original.item[i] &&
           (!paired(channel) || list.values[k].finish==e.original.item[i+1])) {
            list.index=k;
            break;
        }
    }
    // The private list has sixteen concrete controls. Always include the
    // installed design, even on a hull with a longer candidate catalogue.
    if(!channel && list.count>16) {
        if(list.index>=16) {
            list.values[15]=list.values[list.index];
            list.index=15;
        }
        list.count=16;
    }
    char msg[100];
    std::snprintf(msg,sizeof(msg),"Paint: channel=%d available=%d",channel,list.count);
    logLine(msg);
    return list;
}
bool step(int direction) {
    constexpr int painted=5;
    if(e.channel>painted) return false; // Each Interior row opens one area.
    for(int k=0;k<painted;++k) {
        e.channel=1+(e.channel-1+direction+painted)%painted;
        if(options(e.channel).count>1) return true;
    }
    return false;
}
// Keep each option at a stable row position for native focus and scrolling.
// The extra group holds unlabelled saved pairs and the independent livery list.
constexpr int groups[]={0,
    3,3,3,2,2,2,2,1,2,1,2,2,2,3,2,1,1,1,1,1,
    4,4,4,4,4,4,4,4,4,4,4,4,4,8,9,10,9,9,9,9,
    6,6,6,6,6,6,6,10,5,5,5,5,5,5,5,5,5,5,5,7,7};
static_assert(std::size(groups)==std::size(palette)+1);
struct Row {
    int indices[16]{},count=0,current=0,group=0;
};
Row rowFor(const Options& list,int group) {
    Row r{};r.group=group;
    for(int i=0;i<list.count;++i) if(groups[list.values[i].label]==group) {
        if(i==list.index) r.current=r.count;
        if(r.count<16) r.indices[r.count++]=i;
    }
    return r;
}
Row currentRow(const Options& list) {
    return rowFor(list,groups[list.values[list.index].label]);
}
Row adjacent(const Options& list,int group,int dir) {
    for(int i=0;i<11;++i) {
        group=(group+dir+11)%11;
        Row r=rowFor(list,group);
        if(r.count) return r;
    }
    return {};
}
void display() {
    auto& list=options(e.channel);
    auto row=currentRow(list);
    constexpr int visibleCategories=6;
    int categories[visibleCategories]={-1,-1,-1,-1,-1,-1};
    if(e.channel) {
        int available[11]{},count=0,selected=0;
        for(int group=0;group<11;++group) {
            if(!rowFor(list,group).count) continue;
            if(group==row.group) selected=count;
            available[count++]=group;
        }
        int first=selected-2;
        if(first>count-visibleCategories) first=count-visibleCategories;
        if(first<0) first=0;
        for(int i=0;i<visibleCategories && first+i<count;++i) categories[i]=available[first+i];
    }
    // Screen titles: 6 cabin steps, then 7-10 seats, floor, trim and grips.
    const int titleChannel=(e.model==0xe8c66ff6f335d9c2ull && e.channel==2)?6:e.channel>5?7+interior::rowFor(e.model,e.channel-6):e.channel;
    if(e.channel) {
        int rank=0,count=0;
        for(int i=1;i<=5;++i) if(options(i).count>1) {
            ++count;
            if(i==e.channel) rank=count;
        }
        feedback::number(feedback::channelRank,"channelrank",rank);
        feedback::number(feedback::channelCount,"channelcount",count);
    }
    feedback::paintHeader(categories,e.channel?row.group:-1,paint::swatchType(e.boat,e.channel),titleChannel);
    const unsigned part=slot(e.channel);
    // Absolute control IDs stay fixed. Only the visible slice changes.
    const int capacity=list.nativeScroll?16:(e.channel?6:8);
    if(row.current<list.first) list.first=row.current;
    if(row.current>=list.first+capacity) list.first=row.current-capacity+1;
    if(list.first+capacity>row.count) list.first=row.count>capacity?row.count-capacity:0;
    // SV_List reports clipping inside its own extent. Only the bounded
    // presentation needs hints for items omitted from that extent.
    feedback::paintArrows(e.channel && list.first>0,e.channel && list.first+capacity<row.count);
    for(int cell=0;cell<16;++cell) {
        if(cell<list.first || cell>=list.first+capacity || cell>=row.count) {feedback::paintCell(cell,0,false,false,0);continue;}
        int option=row.indices[cell];
        const auto& entry=list.values[option];
        if(!e.channel) feedback::liveryLabel(cell,!entry.color?1:entry.color==e.stock?0:2);
        bool installed=entry.color==e.original.item[part] &&
                       (!paired(e.channel) || entry.finish==e.original.item[part+1]);
        feedback::paintCell(cell,cell+1,installed,cell==row.current,entry.label);
    }
    char line[160];
    std::snprintf(line,sizeof(line),"Marina selector: channel=%d group=%d item=%d/%d first=%d native=%d preview=%08x applied=%08x",
        e.channel,row.group,row.current+1,row.count,list.first,int(list.nativeScroll),e.draft.item[part],e.original.item[part]);
    logLine(line);
    auto label=list.values[list.index].label;
    Hash title=label?feedback::paintNames[label]:feedback::headings[2];
    if(!e.channel) {
        auto item=list.values[list.index].color;
        if(!item) title=feedback::liveryBare;
        else if(item==e.stock) title=e.registration?feedback::liveryRegistered:feedback::liveryBase;
        else title=feedback::liveryDesign;
    }
    feedback::switchTo(feedback::currentHeading,title);
    feedback::number(feedback::gearIndex,"gearindex",row.current+1);
    feedback::number(feedback::gearCount,"gearcount",row.count);
    feedback::show(Note(int(Note::PaintLivery)+(e.channel>5?6:e.channel)));
}
void open(ULONGLONG now,bool liveryMenu=false,int interiorRow=-1) {
    if(!currentBoat()) return feedback::show(Note::NeedBoat);
    if(!feedback::chipsReady) return feedback::show(Note::Unavailable);
    if(saleReview || gearShop::busy() || active() || !trialSettled(marina.boat)) return feedback::show(Note::Changed);
    e={};
    for(auto& list:cache) list={};
    e.boat=marina.boat;e.actor=marina.player;e.model=marina.model;
    Paint fitted{};
    if(!paint::capture(e.boat,fitted)){e={};return feedback::show(Note::Unavailable);}
    const auto trim=interior::capture(e.boat);
    for(unsigned i=0;i<parts;++i) e.original.item[i]=i<11?fitted.item[i]:trim.item[i-11];
    e.draft=e.original;
    auto* owner=currentBoat();
    auto saved=livery::read(*owner);
    e.stock=saved.hull?saved.stock:e.original.item[10];
    // V4 inferred this ID from a random replacement. Do not present it as original.
    if(!saved.registered && e.model==0x1894b0c683e7e218ull && e.stock==0x58362ca4)
        e.stock=e.original.item[10];
    e.registration=saved.registered;
    if(e.stock && !paint::valid(10,e.stock)) {e.stock=e.original.item[10];e.registration=false;}
    e.cargo=gearShop::read(e.boat);
    e.channel=0;
    const int part=interior::partFor(e.model,interiorRow);
    if(interiorRow>=0 && part>=0) e.channel=6+part;
    if(liveryMenu ? options(0).count<2 : interiorRow>=0 ? part<0 || options(e.channel).count<2 : !step(1)) {
        e={};return feedback::show(Note::PaintNone);
    }
    int available=0;
    if(!liveryMenu && interiorRow<0) for(int i=1;i<=5;++i) if(options(i).count>1) ++available;
    feedback::setPaintMode(!liveryMenu,liveryMenu,available>1);

    paintFocus(liveryMenu); // Drain events left by a previously detached row.
    e.quiet=now+200;
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::gearList,FALSE);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::gearPicker,TRUE);
    display();
}
void cancel() {
    if(!active() || e.undo) return;
    e.undo=true;e.keep=false;e.stable=0;e.deadline=GetTickCount64()+8500;
    e.draft=e.original;
    feedback::show(Note::PaintUndo);
}
void finish(Note note,ULONGLONG now) {
    const bool liveryMenu=!e.channel;
    const int interiorRow=e.channel>5?interior::rowFor(e.model,e.channel-6):-1;
    if(interiorRow>=0 && note==Note::PaintOpen) note=Note::PaintTrimOpen;
    e={};
    if(marina.requestedShop) {
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::gearList,TRUE);
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::gearPicker,FALSE);
        feedback::setPaintMode(false,false,false);
        feedback::switchTo(feedback::currentHeading,feedback::headings[interiorRow>=0?8+interiorRow:liveryMenu?27:2]);
        marina.pickerQuiet=marina.nextAction=now+300;
        feedback::show(note);
    }
}
void input(int choice,unsigned edges,unsigned buttons,ULONGLONG now) {
    if(e.undo) return;
    if(choice==0 || choice==25 || (edges&shopPad::back)) return cancel();
    if(e.keep) return;
    auto& list=options(e.channel);
    Row row=currentRow(list);
    const int focus=paintFocus(!e.channel);
    const unsigned tabs=shopPad::previous|shopPad::following;
    const unsigned movement=shopPad::up|shopPad::down|shopPad::left|shopPad::right|tabs;
    if(e.channel && (edges&(shopPad::up|shopPad::down))) {
        step(edges&shopPad::up?-1:1);
        options(e.channel).nativeScroll=false;
        e.repeatDir=0;
        return display();
    }
    int target=list.index;
    if(e.channel && ((edges&tabs)==shopPad::previous || (edges&tabs)==shopPad::following)) {
        Row other=adjacent(list,row.group,edges&shopPad::previous?-1:1);
        if(other.group==row.group || !other.count) return;
        list.nativeScroll=false;
        list.first=0;
        target=other.indices[0];
        e.repeatDir=0;
    } else {
        unsigned previous=e.channel?shopPad::left:shopPad::up;
        unsigned next=e.channel?shopPad::right:shopPad::down;
        unsigned dir=buttons&(previous|next);
        if(dir!=previous && dir!=next) e.repeatDir=0;
        else if((edges&dir) || (dir==e.repeatDir && now>=e.repeatAt)) {
            e.repeatDir=dir;e.repeatAt=now+((edges&dir)?380:125);
            // A queued callback is a control ID, never a second navigation step.
            int cell=(row.current+row.count+(dir==previous?-1:1))%row.count;
            // Only expose the entire scroll extent while native focus tracks
            // the logical selection. Lost focus falls back to a bounded window.
            list.nativeScroll=focus==cell && cell!=row.current;
            if(focus>=0 && focus!=cell) logLine("Paint: ignoring stale native focus.");
            target=row.indices[cell];
        }
    }
    if(target==list.index) {
        if(now>=e.quiet && (edges&shopPad::accept) && !((edges|buttons)&movement)) {
            e.keep=true;e.deadline=now+8000;e.stable=0;
        } else if(buttons&shopPad::accept) e.quiet=now+100;
        return;
    }
    list.index=target;
    auto value=list.values[list.index];
    unsigned i=slot(e.channel);
    if(!e.channel) {
        e.liveryTouched=true;
        char line[112];
        std::snprintf(line,sizeof(line),"Paint: livery %d/%d item=%08x",list.index+1,list.count,value.color);
        logLine(line);
    }
    e.draft.item[i]=value.color;
    if(paired(e.channel)) e.draft.item[i+1]=value.finish;
    e.deadline=now+8000;e.stable=0;
    display();
}
void tick(ULONGLONG now) {
    if(!active()) return;
    auto* owner=gearShop::owner(e.boat,e.model);
    if(!owner || !freeRoamScene() || PLAYER::PLAYER_PED_ID()!=e.actor ||
       !exists(e.boat) || modelOf(e.boat)!=e.model || ENTITY::IS_ENTITY_DEAD(e.boat) ||
       !(ENTITY::GET_ENTITY_SPEED(e.boat)<=maxRegistrationSpeed) ||
       (VEHICLE::GET_DRIVER_OF_VEHICLE(e.boat)!=e.actor &&
        (!e.undo || exists(VEHICLE::GET_DRIVER_OF_VEHICLE(e.boat)))) ||
       !equipment::supported() || saleReview)
        return finish(Note::PaintError,now);
    if(!e.deadline) return;
    if(e.undo && e.pending<parts && now-e.issued>=5000) e.pending=parts;
    if(now>=e.deadline) {
        if(e.undo) return finish(Note::PaintError,now);
        e.pending=parts;return cancel();
    }
    if(e.pending<parts) {
        if(readPart(e.boat,e.pending)!=e.target || now-e.issued<100) return;
        e.pending=parts;
    }
    for(unsigned k=0;k<parts;++k) {
        unsigned i=(10+k)%parts; // Livery first.
        Hash target=e.draft.item[i];
        if(!target && !(i==10 && e.liveryTouched)) continue;
        if(readPart(e.boat,i)==target) continue;
        if(!fitPart(e.boat,i,target)) {
            if(e.undo) return finish(Note::PaintError,now);
            return cancel();
        }
        e.pending=i;e.target=target;e.issued=now;e.stable=0;
        return;
    }
    if(!e.stable) e.stable=now;
    if(now-e.stable<350) return;
    if(gearShop::read(e.boat)!=e.cargo) {
        if(!e.undo) return cancel();
        return finish(Note::PaintError,now);
    }
    if(e.undo) return finish(Note::PaintOpen,now);
    if(!e.keep) {e.deadline=0;return;}
    Record next=owner->record;
    for(unsigned i=0;i<11;++i) if(e.draft.item[i]) next.paint.item[i]=e.draft.item[i];
    if(e.liveryTouched) next.paint.item[10]=e.draft.item[10];
    const interior::Trim before{{e.original.item[11],e.original.item[12],e.original.item[13]}};
    const interior::Trim after{{e.draft.item[11],e.draft.item[12],e.draft.item[13]}};
    const bool trimmed=before.item[0]!=after.item[0] || before.item[1]!=after.item[1] || before.item[2]!=after.item[2];
    if(trimmed && !interior::save(*owner,after)) {cancel();return feedback::show(Note::Failed);}
    if(!(e.liveryTouched?livery::commit(*owner,next,e.stock):owner->commit(next))) {
        if(trimmed && !interior::save(*owner,before)) logLine("Interior: could not roll the saved trim back.");
        cancel();return feedback::show(Note::Failed);
    }
    logLine("Paint: fitted appearance saved.");
    if(!e.channel) {
        // Keep the list open. Back now rolls back to the last successful save.
        e.original=e.draft;
        e.keep=e.liveryTouched=false;
        e.deadline=e.stable=0;
        e.quiet=now+200;
        display();
        feedback::show(Note::PaintSaved);
        return;
    }
    finish(Note::PaintSaved,now);
}
}
