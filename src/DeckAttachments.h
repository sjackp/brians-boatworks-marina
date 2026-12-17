// Read-only counterpart to WatchGear.py for build 1794606036.
// Sample a slice per frame. Only log validated direct attachments, never cache addresses.
namespace deckAttachments {
using capture::Addr;
using saleBank::read;
constexpr unsigned capacity=27500, batch=512;
struct Sweep {
    unsigned cursor=0, rods=0, diving=0, bags=0;
    ULONGLONG next=0, start=0;
    unsigned coolers=0, other=0;
} sweep;
bool sample(Vehicle boat,ULONGLONG now,Sweep& sweep,unsigned layout=UINT32_MAX) {
    const Addr base=Addr(getGameBase()), pool=base+0xabbf3b0+568*4+20;
    Addr table=0,desc=0,data=0,stride=0,models=0,owner=0;
    uint32_t count=0,columns=0,width=0,parentId=0;
    if(!read(pool-4,count) || count!=capacity || !read(pool,columns) || columns!=64 ||
       !read(pool+12,table) || !table || !read(pool+28,desc) || !desc ||
       !read(desc+160,data) || !data || !read(desc+168,stride) || stride!=0x160 ||
       !read(base+0x76d5c98,models) || !models || !read(base+0x76d5ca0,width) || width!=8) return false;
    {
        capture::Guard guard;
        auto component=capture::component(boat,0xd35050,0x4e68150);
        if(!component || !read(component+8,owner) || !owner || !read(owner+156,parentId) ||
           (parentId&0x3e0000)!=0x40000) return false;
    }
    static uint16_t rows[batch][64];
    auto n=std::min(batch,capacity-sweep.cursor);
    SIZE_T bytes=0, size=n*sizeof(rows[0]);
    if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(table+sweep.cursor*128),
                          rows,size,&bytes) || bytes!=size) return false;
    char line[160];
    for(unsigned j=0;j<n;j++) {
        unsigned index=sweep.cursor+j, slot=rows[j][10];
        if(slot==65535) continue;
        Addr c=data+stride*slot,parent=0,obj=0,info=0,model=0,again=0;
        uint32_t id=0,idx=0,check=0;
        uint64_t key=0;
        float xyz[3]{};
        if(!read(c+16,parent) || parent!=owner || !read(c+8,obj) || !obj ||
           !read(obj+156,id) || (id&0x3fffff)!=0x80000+index ||
           !read(obj+32,info) || !info || !read(info+92,idx) ||
           !read(models+8*(idx&0x3fffff),model) || !model || !read(model+96,key) ||
           !read(c+80,xyz) || !read(c+16,again) || again!=owner || !read(c+8,again) || again!=obj ||
           !read(obj+156,check) || check!=id || !read(owner+156,check) || check!=parentId) continue;
        if(key==0x594426ed32ab3961ull) ++sweep.rods;
        else if(key==0x682ca9380a26a84bull) ++sweep.diving;
        else if(key==0xe5aa95afb409b454ull) ++sweep.bags;
        else if(key==0x1298a64d57d6d425ull || key==0xec4a6b54e68c66a8ull ||
                key==0xb43d90a56ccfce60ull) ++sweep.coolers;
        else ++sweep.other;
        if(layout!=UINT32_MAX)
            std::snprintf(line,sizeof(line),"GearShop: layout=#%02u attachment=%016llx local=(%.3f,%.3f,%.3f)",
                          layout,key,xyz[0],xyz[1],xyz[2]);
        else std::snprintf(line,sizeof(line),"GearTrace: direct id=%08x model=%016llx local=(%.3f,%.3f,%.3f)",
                      id,key,xyz[0],xyz[1],xyz[2]);
        logLine(line);
    }
    sweep.cursor+=n;
    if(sweep.cursor==capacity) {
        if(layout!=UINT32_MAX)
            std::snprintf(line,sizeof(line),"GearShop: layout=#%02u sweep rods=%u diving=%u bags=%u coolers=%u other=%u",
                          layout,sweep.rods,sweep.diving,sweep.bags,sweep.coolers,sweep.other);
        else std::snprintf(line,sizeof(line),"GearTrace: direct sweep rods=%u diving=%u bags=%u coolers=%u other=%u",
                      sweep.rods,sweep.diving,sweep.bags,sweep.coolers,sweep.other);
        logLine(line);
        sweep={0,0,0,0,now+500,capture::session.start};
    }
    return true;
}
void tick(ULONGLONG now) {
    auto& s=capture::session;
    if(!s.model || s.paused || !capture::imageOK()) return;
    if(s.start!=sweep.start) sweep={0,0,0,0,0,s.start};
    if(now<sweep.next || !exists(s.boat) || modelOf(s.boat)!=s.model) return;
    if(!sample(s.boat,now,sweep)) {
        logLine("GearTrace: direct attachment scan unavailable");
        sweep={0,0,0,0,now+5000,s.start};
    }
}
void audit(ULONGLONG now) {
    static Sweep scan{};
    static Vehicle boat{};
    static Hash item=0,extra=0;
    static bool done=false;
    if(!marina.requestedShop || marina.page!=1 || gearShop::edit.due || gearShop::edit.cancel) {
        boat={};
        return;
    }
    if(!exists(marina.boat) || !equipment::supported()) return;
    const Hash actual=gearShop::read(marina.boat);
    const unsigned index=gearShop::accessory(marina.model,4);
    const Hash accessory=index?gearShop::fitted(marina.boat,index):0;
    if(boat!=marina.boat || item!=actual || extra!=accessory) {
        extra=accessory;
        boat=marina.boat; item=actual; scan={}; scan.next=now+450; done=false;
    }
    if(done || now<scan.next) return;
    const unsigned id=gearShop::number(marina.model,item);
    if((item && !id) || !capture::imageOK() || !sample(boat,now,scan,id) || !scan.cursor) done=true;
}
}
