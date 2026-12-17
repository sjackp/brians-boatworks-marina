// Native layout picker. Individual items share the same GearView bindings.
#include "GearView.h"
// A category list and a separate variant view share one native shop page.
// Retain the focused row and ignore focus churn while the list is hidden.
namespace gearPickerUI {
void display() {
    using namespace feedback;
    const int filter=marina.picker;
    if(!filter) return;
    if(auto slot=gearShop::accessory(marina.model,filter)) {
        auto list=gearShop::accessories(marina.boat,marina.model,slot);
        auto current=gearShop::busy()?gearShop::edit.draft:gearShop::fitted(marina.boat,slot);
        auto pos=list.index(current);
        if(pos>=list.count) return show(Note::Unavailable);
        switchTo(gearId,gearIds[pos]);
        number(gearIndex,"gearindex",pos+1);
        number(gearCount,"gearcount",list.count);
        show(pos?Note::GearPick:Note::GearID0);
        return;
    }
    const Hash item=gearShop::busy()?gearShop::edit.draft:gearShop::read(marina.boat);
    const unsigned id=gearShop::number(marina.model,item);
    int count=0,pos=0;
    for(const auto& r:equipment::layouts) {
        if(r.model!=marina.model || !gearShop::eligible(r,filter) ||
           !gearShop::safePair(marina.boat,marina.model,0,r.item)) continue;
        ++count;
        if(r.item==item) pos=count;
    }
    if(!pos || count>12 || id>12) return;
    switchTo(gearId,gearIds[id]);
    number(gearIndex,"gearindex",pos);
    number(gearCount,"gearcount",count);
    show(Note::GearPick);
}
void open(int filter,ULONGLONG now,int direction=0) {
    if(marina.picker || gearShop::busy() || !currentBoat() || saleReview || !equipment::supported())
        return gearShop::highlight(filter);
    if(filter==6) {
        marina.pickerQuiet=now+350;
        return gearShop::input(6,0,now);
    }
    if(auto slot=gearShop::accessory(marina.model,filter)) {
        auto current=gearShop::fitted(marina.boat,slot);
        if(!gearShop::validItem(marina.model,current,slot)) return feedback::show(Note::Unavailable);
        auto list=gearShop::accessories(marina.boat,marina.model,slot);
        if(list.count<2 && !current) return feedback::show(Note::GearNone);
        if(!direction && list.index(current)==list.count) return feedback::show(Note::Unavailable);
        if(direction) {
            gearShop::input(filter,direction,now);
            if(!gearShop::busy()) return;
        }
        marina.picker=filter;
        marina.pickerQuiet=now+180;
        visible(true);
        return display();
    }
    if(!gearShop::next(marina.model,0,filter)) return feedback::show(Note::GearNone);
    const Hash current=gearShop::read(marina.boat);
    bool matching=false;
    for(const auto& r:equipment::layouts)
        if(r.model==marina.model && r.item==current && gearShop::eligible(r,filter)) matching=true;
    if(direction || !matching || !gearShop::safePair(marina.boat,marina.model,0,current)) {
        gearShop::input(filter,direction?direction:1,now);
        if(!gearShop::busy()) return;
    }
    marina.picker=filter;
    marina.pickerQuiet=now+180;
    visible(true);
    display();
    logLine("GearShop: variant view opened.");
}
void handle(int,unsigned edges,unsigned buttons,ULONGLONG now) {
    const bool back=edges&shopPad::back;
    const bool keep=now>=marina.pickerQuiet && (edges&shopPad::accept) &&
        !((buttons|edges)&(shopPad::left|shopPad::right|shopPad::up|shopPad::down));
    if(back || keep) {
        if(back) gearShop::cancel();
        else gearShop::input(marina.picker,0,now);
        if(!back && gearShop::busy() && !gearShop::edit.confirm) gearShop::cancel();
        visible(false);
        marina.picker=0;
        marina.pickerQuiet=now+320;
        marina.nextAction=now+320;
        logLine(back?"GearShop: Back from variants.":"GearShop: Select from variants.");
        return;
    }
    if(buttons&shopPad::accept) marina.pickerQuiet=now+100;
    const bool previous=edges&(shopPad::left|shopPad::up);
    const bool following=edges&(shopPad::right|shopPad::down);
    if(previous==following) return;
    gearShop::input(marina.picker,previous?-1:1,now);
    display();
}
}
