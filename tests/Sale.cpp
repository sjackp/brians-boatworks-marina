#include <array>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <string>
#include <cmath>
using ULONGLONG=unsigned long long;
using Hash=uint32_t;
constexpr bool FALSE=false,TRUE=true;
enum class Note {
#define MSG(k,t) k,
#include "../src/ShopMessages.inc"
#undef MSG
};
struct BoatSpec {uint64_t model; Hash preset;const char* name; const char* label; int64_t price;};
constexpr BoatSpec catalogue[]={
#include "../src/BoatCatalog.inc"
};
enum class Status {LastSeen,DeliveryPending};
struct Record {int index=0;Status status=Status::LastSeen;uint64_t model=123;};
struct DockWallet {void* object=nullptr;uint32_t id=0;};
bool failCommit=false,failJournal=false,failCredit=false,wrongPool=false,pending=false,saleReview=false;
int calls=0,refresh=0,passengers=0;
int64_t bank=0;
struct Vehicle {
    uint64_t a,b=0;
    Vehicle(int value=0):a(value){}
    operator int()const{return int(a);}
};
struct Vessel {
    Record record{};
    Vehicle tracked=0;
    bool liveBoatExists() const {return tracked!=0;}
    bool canReplaceLiveBoat() const {return true;}
    bool trackedSpawned=false;
    Vehicle purchasedHull=0;
    bool managesHull(Vehicle hull) const {
        return hull && tracked==hull && (trackedSpawned || purchasedHull==hull);
    }
    bool commit(Record next){if(failCommit)return false;record=next;return true;}
    void clearRegistration(){*this={};}
};
std::array<Vessel,5> vessels{};
struct SaleQuote {Vessel* slot;DockWallet wallet;int index;ULONGLONG started;bool released;ULONGLONG lastEvent;int64_t bank,pocket;};
struct {SaleQuote sale;Vehicle boat=1;int player=1,row=4;uint64_t model=123;} marina;
namespace feedback {
int sale[47]{},shownPrice=1,showPrice=0;
Note result{};
void switchTo(int& field,int value){field=value;}
void show(Note n){result=n;}
}
using Entity=int;
using Ped=int;
using Any=uintptr_t;
constexpr int maxVessels=5;
constexpr float degreesToRadians=0.01745329252f,maxRegistrationSpeed=1.2f;
int deletions=0,notices=0,hud=0,driver=0;
bool present=true,mission=false,touching=false,rejectDelete=false;
struct Vector3 {float x,y,z;};
struct Bounds {Vector3 minimum,maximum;};
Vector3 playerPos{};
bool exists(int e){return e && present;}
uint64_t modelOf(int){return 123;}
bool freeRoamScene(){return true;}
bool nativeExists(uint64_t){return true;}
float distanceSquared(Vector3,Vector3){return 0;}
Bounds readBounds(int){return {{-1,-5,-1},{1,5,2}};}
bool validBounds(Bounds){return true;}
std::string dollars(int64_t n){return std::to_string(n);}
std::string saleText;
void showNotification(const char* text){saleText=text;++notices;}
void logLine(const char*);
namespace PED {bool IS_PED_ON_FOOT(int){return true;}}
namespace VEHICLE {
int GET_VEHICLE_NUMBER_OF_PASSENGERS(int){return passengers;}
int GET_DRIVER_OF_VEHICLE(int){return driver;}
void DELETE_VEHICLE(Any){++deletions;if(!rejectDelete)present=false;}
}
namespace ENTITY {
bool IS_ENTITY_ATTACHED(int){return false;}
bool IS_ENTITY_A_MISSION_ENTITY(int){return mission;}
bool IS_ENTITY_DEAD(int){return false;}
float GET_ENTITY_SPEED(int){return 0;}
float GET_ENTITY_HEADING(int){return 0;}
bool IS_ENTITY_TOUCHING_ENTITY(int,int){return touching;}
Vector3 GET_ENTITY_COORDS(int e,bool){return e==2?playerPos:Vector3{};}
}
namespace ENTITY {
bool HAS_COLLISION_LOADED_AROUND_POSITION(Vector3){return true;}
void SET_ENTITY_COORDS_NO_OFFSET(int,Vector3 v,bool,bool,bool,float){playerPos=v;}
void SET_ENTITY_AS_MISSION_ENTITY(int,bool,bool){mission=true;}
void DELETE_ENTITY(Any){if(!rejectDelete)present=false;}
}
namespace STREAMING {void REQUEST_COLLISION_AT_COORD(Vector3){}}
namespace TASK {void TASK_LEAVE_ANY_VEHICLE(int,int,int){driver=0;}}
namespace PED {bool IS_PED_IN_ANY_VEHICLE(int,bool,bool,bool){return driver!=0;}}
namespace PATHFIND {bool GET_SAFE_COORD_FOR_PED(Vector3,bool,Any,int){return false;}}
namespace stockId {void release(int boat){assert(boat);}}
#include "../src/SoldHulls.h"
namespace DATABINDING {void _DATABINDING_WRITE_DATA_BOOL(int,bool){}}
constexpr int pocketPool=1;
int64_t registrationCash(DockWallet,int pool=0){return pool?(wrongPool?1:0):bank;}
int frames=0;
bool failDialog=false,rollback=false,failArchive=false;
int settleFrame=0;             // 0 pays at once, N pays after N frames, -1 never settles
int64_t owed=0;
bool legacyCredit=false,wrongAmount=false;
ULONGLONG clockNow=1000;
ULONGLONG GetTickCount64(){return clockNow;}
void WAIT(int){clockNow+=16;if(++frames==settleFrame){bank+=owed;owed=0;}if(frames==2 && rollback)bank=5000;}
bool openSaleChoice(const char*,int64_t){return !failDialog;}
bool archiveSale(){if(failArchive)return false;pending=false;return true;}
namespace saleBank {
void notifySale(DockWallet,int64_t expected){assert(bank==expected);++hud;}
struct Credit {int64_t bank=0,pocket=0,address=1,quantity=0,hudBank=0,total=0,stash=0;};
bool supported(){return true;}
bool prepare(DockWallet,int64_t,Credit& c){c.hudBank=c.total=c.bank=::bank;return true;}
bool verified(DockWallet wallet,Credit before,int64_t amount){
    return registrationCash(wallet)==before.bank+amount && registrationCash(wallet,pocketPool)==before.pocket;
}
#include "../src/SaleIncome.h"
CreditResult credit(DockWallet,Credit,int64_t amount){
    if(failCredit)return CreditResult::Refused;
    ++calls;
    if(settleFrame)owed=amount;else bank+=amount+(wrongAmount?1:0);
    return legacyCredit?CreditResult::Applied:CreditResult::Submitted;
}
}
struct Journal {uint64_t magic;Record record;uint32_t slot,wallet;int64_t before,amount;};
unsigned selectedSlot=3,expectedSlot=3;
bool diskMatches=true;
bool fleetOnDiskMatches(){return diskMatches;}
bool journalSale(Journal j){assert(j.slot==expectedSlot);if(failJournal)return false;pending=true;return true;}
bool DeleteFileW(const wchar_t*){pending=false;return true;}
std::wstring saleFile(){return L"sale";}
std::wstring paymentPath=L"payment";
bool absentFile(std::wstring){return !pending;}
Vessel* currentBoat(){return vessels[3].record.index?&vessels[3]:nullptr;}
int displayIndex(Record r){return r.index;}
bool validRecord(Record r){return r.index>0;}
bool atMarina(int,int,Record&){return true;}
DockWallet wallet{&bank,1};
DockWallet activeDockWallet(){return wallet;}
int dockQuote=0,unregisterUntil=0,phoneCallUntil=0;
void refreshAccount(){++refresh;}
void logLine(const char*){}
#include "../src/Resale.h"
struct Host {int toast(const char*){++notices;return 1;}}; struct Api {Host* host;}; Host testHost; Api api{&testHost}; Api* shopApi=&api;
int pendingSlot=maxVessels,phoneCaller=0,phoneOwner=0;
void highlight(int){}
#include "../src/SellBoat.inc"
void reset(int index=1) {
    feedback::shownPrice=1;marina.sale={};vessels[3].record.index=index;feedback::sale[index]=1;soldHulls={};
    vessels[3].trackedSpawned=false;
    hud=notices=deletions=driver=0;present=true;mission=touching=rejectDelete=false;playerPos={};
    pending=saleReview=failCredit=failJournal=failCommit=wrongPool=false;
    settleFrame=0;owed=0;legacyCredit=wrongAmount=false;
    frames=0;failDialog=rollback=failArchive=false;
    calls=refresh=passengers=0;bank=5000;
}
void confirm(){sellBoat(10);marina.sale.released=true;sellBoat(1500);}
struct FakeGame {
    uint32_t none=0xffffffffu;
    int64_t shares[6]{};
    uint32_t count=1;
    bool placed=true,begins=true,accepts=true,badParent=false;
    int failAppend=-1,begun=0,appended=0,discarded=0,submitted=0,freed=0;
    int64_t total=0;
    saleBank::Place heap[6]{};
    bool place(int64_t,saleBank::Places& out){
        if(count>4)out.data=heap;
        out.count=count;
        for(uint32_t i=0;i<count;++i){out.data[i]={};out.data[i].parent[0]=badParent?0:1;out.data[i].parent[1]=2;out.data[i].slot=3;out.data[i].amount=shares[i];}
        return placed;
    }
    void* begin(){++begun;return begins?this:nullptr;}
    bool append(void*,saleBank::Place& p){if(appended==failAppend)return false;++appended;total+=p.amount;return true;}
    void discard(void*){++discarded;}
    uint32_t submit(void*){++submitted;return accepts?42:none;}
    void release(void*){++freed;}
};
void testIncome(){
    using R=saleBank::CreditResult;
    uint32_t id=0;
    {FakeGame g;g.shares[0]=6750;assert(saleBank::payIncome(g,6750,id)==R::Submitted && id==42 && g.submitted==1 && g.total==6750 && !g.freed);}
    {FakeGame g;g.count=2;g.shares[0]=5000;g.shares[1]=1750;assert(saleBank::payIncome(g,6750,id)==R::Submitted && g.appended==2 && g.submitted==1);}
    {FakeGame g;g.count=5;for(int i=0;i<5;i++)g.shares[i]=10;assert(saleBank::payIncome(g,50,id)==R::Submitted && g.total==50 && g.freed==1);}
    // Unused tiers come back as zero and are skipped, before or after the used one.
    {FakeGame g;g.count=4;g.shares[1]=42750;assert(saleBank::payIncome(g,42750,id)==R::Submitted && g.appended==1 && g.submitted==1 && g.total==42750);}
    {FakeGame g;g.count=3;assert(saleBank::payIncome(g,42750,id)==R::Unplaced && !g.begun);}
    {FakeGame g;g.count=2;g.shares[0]=50;g.shares[1]=-10;assert(saleBank::payIncome(g,40,id)==R::Unplaced && !g.begun);}
    // Anything other than the exact amount must stop before a transaction exists.
    {FakeGame g;g.shares[0]=6000;assert(saleBank::payIncome(g,6750,id)==R::Unplaced && !g.begun);}
    {FakeGame g;g.shares[0]=7000;assert(saleBank::payIncome(g,6750,id)==R::Unplaced && !g.begun);}
    {FakeGame g;g.shares[0]=6750;g.placed=false;assert(saleBank::payIncome(g,6750,id)==R::Unplaced && !g.begun);}
    {FakeGame g;g.shares[0]=6750;g.badParent=true;assert(saleBank::payIncome(g,6750,id)==R::Unplaced && !g.begun);}
    {FakeGame g;g.shares[0]=6750;g.begins=false;assert(saleBank::payIncome(g,6750,id)==R::Unplaced && !g.submitted);}
    {FakeGame g;g.count=2;g.shares[0]=g.shares[1]=5;g.failAppend=1;assert(saleBank::payIncome(g,10,id)==R::Refused && g.discarded==1 && !g.submitted);}
    {FakeGame g;g.shares[0]=5;g.accepts=false;assert(saleBank::payIncome(g,5,id)==R::Refused && g.submitted==1);}
    {FakeGame g;assert(saleBank::payIncome(g,0,id)==R::Refused && !g.begun);}
}
int main(){
    testIncome();
    for(int i=1;i<=46;i++){
        reset(i);sellBoat(100);assert(feedback::result==Note::ConfirmSale && !calls);
        sellBoat(1200);assert(!calls);
        marina.sale.released=true;sellBoat(2000);sellBoat(3100);
        assert(calls==1 && refresh==1 && hud==0 && notices==0 && !pending && !currentBoat() && !saleReview);
        assert(bank==5000+catalogue[i-1].price*9/20);
        assert(saleText.empty());
    }
    reset();passengers=1;confirm();assert(!calls);
    reset();pending=true;confirm();assert(!calls);
    reset();sellBoat(100);marina.sale.released=true;sellBoat(8100);assert(!calls);
    reset();sellBoat(100);++wallet.id;marina.sale.released=true;sellBoat(1200);assert(!calls);
    reset();failDialog=true;confirm();assert(!calls && !pending && currentBoat());
    reset();sellBoat(10);++bank;marina.sale.released=true;sellBoat(1500);assert(!calls && !pending && currentBoat());
    reset();rollback=true;confirm();confirm();assert(calls==1 && pending && saleReview && currentBoat() && !notices);
    reset();failArchive=true;confirm();confirm();assert(calls==1 && pending && saleReview && !currentBoat() && !notices);
    reset(28);bank=1100170;confirm();assert(bank==1437670 && calls==1 && frames==2);
    reset();failCredit=true;confirm();assert(!calls && !pending && currentBoat());
    reset();settleFrame=5;confirm();assert(calls==1 && !pending && !currentBoat() && bank>5000 && notices==0);
    reset();settleFrame=-1;confirm();confirm();assert(calls==1 && pending && saleReview && currentBoat() && bank==5000);
    reset();wrongAmount=true;confirm();confirm();assert(calls==1 && pending && saleReview && currentBoat());
    reset();legacyCredit=true;confirm();assert(calls==1 && hud==1 && !notices && !pending && !currentBoat());
    reset();failJournal=true;confirm();assert(!calls && currentBoat());
    reset();failCommit=true;confirm();confirm();assert(calls==1 && pending && saleReview && currentBoat());
    reset();wrongPool=true;confirm();confirm();assert(calls==1 && pending && saleReview && currentBoat());
    reset();mission=true;confirm();assert(!calls);
    reset(14);mission=true;vessels[3].tracked=1;vessels[3].trackedSpawned=true;bank=1892620;confirm();
    assert(bank==1904995 && hud==0 && notices==0 && soldHulls.matches(1));
    soldHulls.tick(2,200000);soldHulls.tick(2,201000);assert(!deletions);
    playerPos.x=2.0f;touching=true;soldHulls.tick(2,202000);soldHulls.tick(2,203000);
    touching=false;passengers=1;soldHulls.tick(2,204000);soldHulls.tick(2,205000);
    passengers=0;driver=2;soldHulls.tick(2,206000);soldHulls.tick(2,207000);assert(!deletions);
    driver=0;rejectDelete=true;soldHulls.tick(2,208000);soldHulls.tick(2,208800);
    assert(deletions==1 && soldHulls.matches(1));
    rejectDelete=false;soldHulls.tick(2,212000);assert(deletions==2 && !soldHulls.matches(1));
    // Occupied sale must retain the hull until the driver is out and clear.
    reset();marina.player=driver=2;mission=true;
    vessels[3].tracked=1;vessels[3].purchasedHull=3;
    confirm();assert(!calls && currentBoat());
    vessels[3].purchasedHull=1;
    passengers=1;confirm();assert(!calls && currentBoat());
    passengers=0;
    confirm();
    assert(!currentBoat() && soldHulls.matches(1) && driver==2 && !deletions);
    soldHulls.tick(2,1000);
    assert(!driver && present && !deletions);
    soldHulls.tick(2,2000);
    soldHulls.tick(2,3000);
    assert(present && !deletions);
    playerPos.x=3;
    soldHulls.tick(2,4000);
    soldHulls.tick(2,4800);
    assert(deletions==1 && !soldHulls.matches(1));
    marina.player=1;
    reset(); expectedSlot=1; phoneCallUntil=123;
    auto& other=vessels[1];
    other.record.index=1;
    sellBoat(10,&other);marina.sale.released=true;sellBoat(1500,&other);
    assert(calls==1 && !other.record.index && currentBoat() && !soldHulls.matches(1) && phoneCallUntil==123);
    sellBoat(3100,&other);assert(calls==1);
    feedback::shownPrice=1;other.record.index=1;
    sellBoat(4000,&other);marina.sale.released=true;sellBoat(5000);
    assert(calls==1 && currentBoat() && other.record.index);
    diskMatches=false;
    sellBoat(6000,&other);marina.sale.released=true;sellBoat(7000,&other);
    assert(calls==1 && other.record.index);
    puts("All 46 sale amounts, confirmation, duplicate, wallet, pool, passenger and failure checks passed.");
}
