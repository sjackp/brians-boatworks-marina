// Build-specific BuckMe inventory layout and signatures adapted from Kerosene wallet.cpp
// Copyright (c) 2026 ACDevkit and the Kerosene contributors. MIT, see licenses/LICENSE-Kerosene.txt.
namespace saleBank {
constexpr uint32_t kImageSize = 0x0B06D000u;
constexpr uint32_t kMoneyItem = 0x7C407083u;      // joaat("currency_cash"): the item's type
constexpr uint64_t kQtyOff = 0x18, kDefOff = 0x38, kDefHashOff = 0x08;  // item: int64 quantity, -> definition, whose +8 is the type
constexpr uint64_t kInfoRva = 0x0AB56E38;         // the local player's physical entity; +0x9C is its ped handle
constexpr uint64_t kPedHandleOff = 0x9C;
constexpr uint64_t kEntityFromHandleRva = 0x050AB0D0;  // entity* (uint32 handle)
constexpr uint64_t kBankRva = 0x00B7C910, kStashRva = 0x00B7C990, kCashRva = 0x00B7C9E0, kTotalRva = 0x00B7CA30;  // int64 ()
constexpr uint64_t kReadyRva = 0x00129270;        // uint32 (uint32 ped[+0x0C], uint64 ped[+0x10]): the inventory is usable
constexpr uint64_t kCurrencyDefRva = 0x03338D40;  // void* (uint32 currency hash)
constexpr uint64_t kForEachRva = 0x02EB7360;      // void (ped, currency definition, callback*)
constexpr uint64_t kItemLookupRva = 0x02EB6CA0;   // item* (items, uint16 count, uint32 type, uint32 variant)
constexpr uint64_t kCopy16Rva = 0x008D04C0, kNoopRva = 0x00004380;  // the game's in-place callback copy / destroy
constexpr uint64_t kHudRva = 0x00B7CA60;          // void (int64 total, cash, stash, bank): the HUD's "wallet updated"
constexpr int64_t kMaxCash = 2000000000LL;        // clear of any 32-bit arithmetic on the HUD side

struct Sig { uint32_t rva; uint8_t b[12]; };
const Sig kSigs[] = {
    {uint32_t(kHudRva), {0x48, 0x83, 0xEC, 0x48, 0x48, 0x8D, 0x44, 0x24, 0x40, 0x4C, 0x8D, 0x5C}},
    {uint32_t(kBankRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x1D, 0xA5, 0xFD, 0x09, 0x48}},
    {uint32_t(kStashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x9D, 0xA4, 0xFD, 0x09, 0x48}},
    {uint32_t(kCashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x4D, 0xA4, 0xFD, 0x09, 0x48}},
    {uint32_t(kTotalRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0xFD, 0xA3, 0xFD, 0x09, 0x48}},
    {uint32_t(kReadyRva), {0x48, 0x89, 0xD0, 0x48, 0x85, 0xD2, 0x74, 0x0A, 0x89, 0xCA, 0x48, 0x89}},
    {uint32_t(kCurrencyDefRva), {0x56, 0x48, 0x8B, 0x05, 0x58, 0xE8, 0x87, 0x07, 0x48, 0x85, 0xC0, 0x74}},
    {uint32_t(kForEachRva), {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xF8, 0x00, 0x00, 0x00}},
    {uint32_t(kItemLookupRva), {0x56, 0x57, 0x66, 0x85, 0xD2, 0x74, 0x6D, 0x0F, 0xB7, 0xD2, 0xC1, 0xE2}},
    {uint32_t(kCopy16Rva), {0x48, 0x85, 0xC9, 0x74, 0x08, 0xC5, 0xF8, 0x10, 0x02, 0xC5, 0xF8, 0x11}},
    {uint32_t(kNoopRva), {0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
    {uint32_t(kEntityFromHandleRva), {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0}},
};

// Stock income transaction, the counterpart of the purchase. 2EC47E0 pays an item into its default pathset,
// which for cash is the pocket. The same steps with the checking pathset credit BuckMe, and stock then
// raises the inventory change that repaints the HUD balance.
constexpr uint64_t kPlaceRva = 0x008F8C70;        // bool (inventory, item, int64 amount, Places*, pathset definition, 0)
constexpr uint64_t kBeginRva = 0x02EC2410;        // transaction* (inventory, uint32 reason, uint8 tag, 0)
constexpr uint64_t kOpRva = 0x02EBA520;           // AddOp* constructor
constexpr uint64_t kAppendRva = 0x015A4F20;       // bool (transaction*, AddOp*, uint8 tag)
constexpr uint64_t kOpDestroyRva = 0x00BFE920;    // void (AddOp*)
constexpr uint64_t kSubmitRva = 0x00DAABA0;       // void (inventory, uint32* id, transaction**), takes ownership
constexpr uint64_t kFreeRva = 0x04D9C130;         // void (void*)
constexpr uint64_t kEmptyGuidRva = 0x0ABB6900;
constexpr uint32_t kIncomeReason = 0x644AFCBEu;   // joaat("sold"), the reason stock sale 2EC37D0 gives the cash it adds
const Sig kIncomeSigs[] = {
    {uint32_t(kPlaceRva), {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81}},
    {uint32_t(kBeginRva), {0x48, 0x83, 0xEC, 0x28, 0x89, 0xD0, 0x48, 0x8D, 0x54, 0x24, 0x27, 0x44}},
    {uint32_t(kOpRva), {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x48}},
    {uint32_t(kAppendRva), {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x18, 0x02, 0x00, 0x00}},
    {uint32_t(kOpDestroyRva), {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48}},
    {uint32_t(kSubmitRva), {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xD6, 0x49, 0x8B}},
    {uint32_t(kFreeRva), {0xE9, 0x1B, 0x00, 0x00, 0x00, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
};

using BalanceFn = int64_t(__fastcall*)();
using ReadyFn = uint32_t(__fastcall*)(uint32_t id, uint64_t storage);
using CurrencyDefFn = void*(__fastcall*)(uint32_t hash);
using ForEachFn = void(__fastcall*)(uint64_t owner, void* definition, void* callback);
using ItemLookupFn = uint64_t(__fastcall*)(uint64_t items, uint16_t count, uint32_t type, uint32_t variant);
using HudFn = void(__fastcall*)(int64_t total, int64_t cash, int64_t stash, int64_t bank);
using EntityFn = uint64_t(__fastcall*)(uint32_t handle);

// The game's in-place callback object: a 0x50-byte buffer whose payload starts at the first 16-byte boundary,
// then invoke / copy / destroy pointers. invoke(payload, element, variant) returns nonzero to keep going.
struct alignas(16) Callback {
    void* payload[10];
    void* invoke;
    void* copy;
    void* destroy;
};
static_assert(offsetof(Callback, invoke) == 0x50, "callback layout");
static_assert(offsetof(Callback, destroy) == 0x60, "callback layout");

struct Scan {
    ItemLookupFn lookup;
    uint32_t count;
    uint64_t items[8];
};

template<class T> bool read(uintptr_t addr, T& value) {
    SIZE_T n=0;
    return addr && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(addr),&value,sizeof(value),&n) && n==sizeof(value);
}
bool supported() {
    uint32_t pe=0,stamp=0,size=0;
    if(!readImage(0x3c,&pe,4) || pe>4096 || !readImage(pe+8,&stamp,4) || stamp!=gameBuild ||
       !readImage(pe+0x50,&size,4) || size!=kImageSize || !paymentCodeVerified()) return false;
    for(auto& sig:kSigs) {
        uint8_t bytes[12]{};
        if(!readImage(sig.rva,bytes,sizeof(bytes)) || std::memcmp(bytes,sig.b,sizeof(bytes))) return false;
    }
    return true;
}
uint32_t collect(void* payload,uint64_t entry,uint32_t variant) {
    auto& scan=**static_cast<Scan**>(payload);
    uint64_t list=0;
    uint16_t count=0;
    if(scan.count>=8 || !entry || !read(entry+8,list) || !read(entry+16,count) ||
       (count && !list)) {scan.count=9;return 0;}
    if(count) {
        auto item=scan.lookup(list,count,kMoneyItem,variant);
        if(item) scan.items[scan.count++]=item;
    }
    return 1;
}
struct Credit {
    uintptr_t address=0;
    int64_t quantity=0, bank=0, pocket=0, hudBank=0, total=0, stash=0;
};
bool prepare(DockWallet wallet,int64_t amount,Credit& out) {
    if(!wallet.object || amount<0 || !supported()) return false;
    const auto base=reinterpret_cast<uintptr_t>(getGameBase());
    uintptr_t info=0,storage=0;
    uint32_t handle=0,id=0;
    if(!readImage(kInfoRva,&info,8) || !info || !read(info+kPedHandleOff,handle) || !handle) return false;
    auto ped=reinterpret_cast<EntityFn>(base+kEntityFromHandleRva)(handle);
    if(!ped || !read(ped+12,id) || !read(ped+16,storage) ||
       !reinterpret_cast<ReadyFn>(base+kReadyRva)(id,storage)) return false;
    auto def=reinterpret_cast<CurrencyDefFn>(base+kCurrencyDefRva)(checkingPool);
    if(!def) return false;
    Scan scan{};
    scan.lookup=reinterpret_cast<ItemLookupFn>(base+kItemLookupRva);
    Callback cb{};
    cb.payload[0]=&scan;
    cb.invoke=reinterpret_cast<void*>(&collect);
    cb.copy=reinterpret_cast<void*>(base+kCopy16Rva);
    cb.destroy=reinterpret_cast<void*>(base+kNoopRva);
    reinterpret_cast<ForEachFn>(base+kForEachRva)(ped,def,&cb);
    if(!scan.count || scan.count>8) return false;
    out.bank=registrationCash(wallet);
    out.pocket=registrationCash(wallet,pocketPool);
    if(out.bank<0 || out.bank>999999999-amount || out.pocket<0) return false;
    const auto balance=[&](uintptr_t rva){return reinterpret_cast<BalanceFn>(base+rva)();};
    out.hudBank=balance(kBankRva);
    out.total=balance(kTotalRva);
    out.stash=balance(kStashRva);
    // The stock HUD sums checking and the secondary bank pool (B7C94B).
    const auto secondary=registrationCash(wallet,0x3cc9bcdcu);
    if(secondary<0 || secondary>kMaxCash || out.hudBank!=out.bank+secondary ||
       balance(kCashRva)!=out.pocket || out.total<0 || out.stash<0) return false;
    const auto extra=registrationCash(wallet,0x060676cbu);
    if(extra<0 || extra>kMaxCash || out.pocket>kMaxCash || out.stash>kMaxCash ||
       out.total!=out.hudBank+out.stash+out.pocket+extra) return false;
    int64_t sum=0;
    for(unsigned i=0;i<scan.count;i++) {
        uintptr_t typeDef=0;
        uint32_t type=0;
        int64_t qty=0;
        auto addr=scan.items[i]+kQtyOff;
        if(!read(scan.items[i]+kDefOff,typeDef) || !typeDef || !read(typeDef+kDefHashOff,type) ||
           type!=kMoneyItem || !read(addr,qty) || qty<0 || qty>out.bank) return false;
        for(unsigned j=0;j<i;++j) if(scan.items[j]==scan.items[i]) return false;
        sum+=qty;
        // VISE AddCall uses the last unlocked bank tier for positive deltas.
        out.address=addr;
        out.quantity=qty;
    }
    if(sum!=out.bank) return false;
    MEMORY_BASIC_INFORMATION mi{};
    return !(out.address&7) && VirtualQuery(reinterpret_cast<void*>(out.address),&mi,sizeof(mi)) &&
           mi.State==MEM_COMMIT && mi.Protect==PAGE_READWRITE;
}
bool verified(DockWallet wallet,const Credit& before,int64_t amount) {
    Credit after{};
    if(!prepare(wallet,0,after)) return false;
    char line[220];
    std::snprintf(line,sizeof(line),"Marina sale readback wallet=%08x checking=%lld HUD-bank=%lld pocket=%lld stash=%lld total=%lld",
        wallet.id,after.bank,after.hudBank,after.pocket,after.stash,after.total);
    logLine(line);
    return after.bank==before.bank+amount && after.pocket==before.pocket &&
        after.hudBank==before.hudBank+amount && after.total==before.total+amount &&
        after.stash==before.stash;
}
// Notify the HUD once after the verified balance change. This does not transfer funds.
bool refreshHud(int64_t expected) {
    const auto base=reinterpret_cast<uintptr_t>(getGameBase());
    const auto balance=[&](uintptr_t rva){return reinterpret_cast<BalanceFn>(base+rva)();};
    const auto bank=balance(kBankRva),cash=balance(kCashRva),stash=balance(kStashRva),total=balance(kTotalRva);
    if(bank!=expected || cash<0 || stash<0 || total<0) return false;
    reinterpret_cast<HudFn>(base+kHudRva)(total,cash,stash,bank);
    return true;
}
struct HudRefresh {
    uint32_t wallet=0;
    ULONGLONG expires=0;
    ULONGLONG readyAt=0;
} pendingHud;

void queueHudRefresh(DockWallet wallet) {
    if(supported()) pendingHud={wallet.id,GetTickCount64()+300000,0};
}

void notifySale(DockWallet wallet,int64_t expected) {
    refreshHud(expected);
    queueHudRefresh(wallet);
}

void refreshAfterShop(ULONGLONG now) {
    if(!pendingHud.expires) return;
    if(now>=pendingHud.expires) {pendingHud={};return;}
    // NMVI can still be restoring the gameplay HUD on the first camera tick.
    if(!pendingHud.readyAt) {pendingHud.readyAt=now+1000;return;}
    if(now<pendingHud.readyAt) return;
    const auto wallet=activeDockWallet();
    if(!wallet.object || wallet.id!=pendingHud.wallet) return;
    const auto checking=registrationCash(wallet);
    const auto secondary=registrationCash(wallet,0x3cc9bcdcu);
    if(checking<0 || checking>kMaxCash || secondary<0 || secondary>kMaxCash ||
       !refreshHud(checking+secondary)) return;
    pendingHud={};
    logLine("Marina: native HUD wallet refreshed after shop exit.");
}
bool creditDirectly(const Credit& c,int64_t amount) {
    return InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(c.address),
                                        c.quantity+amount,c.quantity)==c.quantity;
}

#include "SaleIncome.h"

bool incomeSupported() {
    for(auto& sig:kIncomeSigs) {
        uint8_t bytes[12]{};
        if(!readImage(sig.rva,bytes,sizeof(bytes)) || std::memcmp(bytes,sig.b,sizeof(bytes))) return false;
    }
    return true;
}
struct StockIncome {
    uintptr_t base;
    void* inventory;
    void* pool;
    uint32_t none=0;
    alignas(16) uint8_t guid[16]{};

    bool place(int64_t amount,Places& out) {
        const bool ok=reinterpret_cast<uint8_t(*)(void*,uint32_t,int64_t,Places*,void*,void*)>(base+kPlaceRva)(
            inventory,kMoneyItem,amount,&out,pool,nullptr)!=0;
        char line[160];
        std::snprintf(line,sizeof(line),"Marina sale: placement ok=%d entries=%u.",ok,out.count);
        logLine(line);
        for(uint32_t i=0;out.data && i<out.count && i<16;++i) {
            const auto& p=out.data[i];
            std::snprintf(line,sizeof(line),"Marina sale: place %u slot=%08x amount=%lld parent=%d",
                          i,p.slot,static_cast<long long>(p.amount),p.parent[0] && p.parent[1]);
            logLine(line);
        }
        return ok;
    }
    void* begin() {
        reinterpret_cast<void(*)()>(base+preparePaymentThreadRva)();
        return reinterpret_cast<void*(*)(void*,uint32_t,uint8_t,uint32_t)>(base+kBeginRva)(inventory,kIncomeReason,0,0);
    }
    bool append(void* tx,Place& p) {
        alignas(16) uint8_t op[0x200]{};
        reinterpret_cast<void*(*)(void*,uint32_t,int64_t,Place*,uint32_t,uint8_t,uint32_t,void*,void*,uint8_t)>(base+kOpRva)(
            op,kMoneyItem,p.amount,&p,p.slot,0,kIncomeReason,guid,nullptr,1);
        const bool ok=reinterpret_cast<uint8_t(*)(void*,void*,uint8_t)>(base+kAppendRva)(tx,op,0)!=0;
        reinterpret_cast<void(*)(void*)>(base+kOpDestroyRva)(op);
        return ok;
    }
    void discard(void* tx) {
        (*reinterpret_cast<void(***)(void*,uint32_t)>(tx))[3](tx,1);
    }
    uint32_t submit(void* tx) {
        uint32_t id=none;
        reinterpret_cast<void(*)(void*,uint32_t*,void**)>(base+kSubmitRva)(inventory,&id,&tx);
        return id;
    }
    void release(void* p) {reinterpret_cast<void(*)(void*)>(base+kFreeRva)(p);}
};

// Applied and Submitted must never be followed by another credit. Refused means no money moved.
CreditResult credit(DockWallet wallet,const Credit& c,int64_t amount) {
    const auto base=reinterpret_cast<uintptr_t>(getGameBase());
    StockIncome stock{base,wallet.object,nullptr};
    char line[160];
    if(incomeSupported() && readImage(invalidPaymentIdRva,&stock.none,4) && readImage(kEmptyGuidRva,stock.guid,16) &&
       (stock.pool=reinterpret_cast<CurrencyDefFn>(base+kCurrencyDefRva)(checkingPool))) {
        uint32_t id=stock.none;
        const auto result=payIncome(stock,amount,id);
        std::snprintf(line,sizeof(line),"Marina sale: stock income result=%d transaction=%08x amount=%lld.",
                      int(result),id,static_cast<long long>(amount));
        logLine(line);
        if(result!=CreditResult::Unplaced) return result;
    }
    // No transaction was created, so the earlier direct credit remains safe.
    logLine("Marina sale: stock income unavailable. Crediting the checking stack directly.");
    return creditDirectly(c,amount)?CreditResult::Applied:CreditResult::Refused;
}
} // namespace saleBank
