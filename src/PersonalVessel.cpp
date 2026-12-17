#include "natives.h"
#include "nmvi.h"
#include <vise/game_ui.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>

namespace {

constexpr uint32_t gameBuild = 1794606036;
// Oldest ViceHook accepted. Upstream never removes or changes an export (STABILITY.md), so newer ones pass.
constexpr uint32_t minHookVersion = 0x000302;
constexpr uint64_t modelNative = 0x6DEF2C9A2589560Cull;
constexpr uint64_t boatNative = 0xA48BC4EA86630383ull;
constexpr uint64_t dimensionsNative = 0x2FAB58182347222Aull;
constexpr uint64_t entityBoundsNative = 0x9CD285459F2C40F9ull;
constexpr uintptr_t missionSetterRva = 0x3e95dd0;
constexpr uintptr_t missionByteRva = 0x98f84a8;
// The pause map's filter matches a blip's own style hashes, never their parents, so the base must be a style it lists.
constexpr Hash mapVehicleStyle = 0x41b6ed57;    // BLIP_STYLE_TEMPORARY_VEHICLE, the stock Last Watercraft base.
constexpr Hash mapLocationStyle = 0xfa79d23f;   // safehouse style, the parent of BLIP_STYLE_DOCK
constexpr Hash boatSprite = 0x525cc367, dockSprite = 0x7d52716d;  // BLIP_BOAT, BLIP_LOCATION_DOCK
constexpr Hash personalBoatStyle = 0x4c022f17;  // BLIP_MODIFIER_PERSONAL_VEHICLE_BOAT, layered on the base.
constexpr Hash luciaPersonalModifier = 0x90300b6b;
constexpr Hash jasonPersonalModifier = 0x3081450d;
constexpr Hash pauseMapOnlyModifier = 0xb170e8af;  // BLIP_MODIFIER_PAUSE_MAP_ONLY
constexpr uintptr_t uiEventQueueRva = 0x9e249a8;
constexpr float deliveryTolerance = 8.0f;
constexpr float observationRange = 65.0f;
constexpr float degreesToRadians = 0.01745329252f;
constexpr float maxRegistrationSpeed = 1.2f;
constexpr float maxRecoveryHullLength = 40.0f;
constexpr float maxDeliveryRadius = 26.f;
constexpr uint64_t preferredDockworkerModel = 0xcbbb0eef8595f151ull;  // Brian's attendant, profile 0xe229b11c
constexpr uint64_t isModelValidNative = 0xF848F103C6D37271ull;
constexpr uint64_t isPedModelNative = 0x292E82253C0F6216ull;
constexpr uint64_t hasModelLoadedNative = 0x622A2E49ED7C4747ull;
constexpr uint64_t requestModelNative = 0x9DB903CF05D701C5ull;
constexpr uint64_t releaseModelNative = 0xD742B065B5269106ull;
constexpr uint32_t checkingPool = 0x545aa73a;
constexpr uint32_t pocketPool = 0x96f2de61;
constexpr uintptr_t activeWalletRva = 0x2ede700;
constexpr uintptr_t cashBalanceRva = 0x2ee6510;
constexpr uintptr_t submitPaymentRva = 0x2ee6090;
constexpr uintptr_t preparePaymentThreadRva = 0x55db994;
constexpr uintptr_t invalidPaymentIdRva = 0xab3cd80;
constexpr uint32_t cashPools[] = {0x96f2de61, 0xa1768710, 0x545aa73a, 0x3cc9bcdc, 0x060676cb};
constexpr float dockInteractionRange = 6.0f;
constexpr float dockBoatRange = 24.0f;

enum class Status : uint32_t { LastSeen, LegacyAway, DeliveryPending, Missing };
enum class Action { None, ToggleShop, Capture, ScanProps, Call, Unregister, PlaceDockmaster, InspectDockmaster, RemoveDockmaster,
                    RestoreCargo, Rods, Diving, Swimwear, CombinedCargo, SaveEquipment, InspectAppearance,
                    TrialBerth, RemoveTrial };
enum class LoadResult { Empty, Loaded, Error };
enum class Clearance { Clear, Blocked, Unavailable };

struct alignas(16) Bounds {
    Vector3 minimum{};
    Vector3 maximum{};
};

bool freeRoamScene();
bool exists(Entity);
uint64_t modelOf(Entity);
#include "Equipment.h"

#include "FleetRecord.h"
#include "Paint.h"

struct DockSite {
    Vector3 position{};
    float heading = 0;
};

struct Vessel {
    Record record{};
    Vehicle tracked{};
    Vehicle markerEntity{};
    bool markerFollowsByPosition = false;
    bool markerPauseMapOnly = false;
    bool trackedSpawned = false;
    // Session only. A model match alone never authorizes removal of a world boat.
    Vehicle purchasedHull{};
    bool managesHull(Vehicle hull) const {
        return hull.valid() && tracked==hull && (trackedSpawned || purchasedHull==hull);
    }
    bool returning = false;
    bool notifyStorage = false;
    ULONGLONG returnLogAt=0;
    Status rollbackStatus = Status::LastSeen;
    void assignTo(Hash owner);
    void finishReturn();
    unsigned refitRetries = 0;
    int marker = 0;
    bool markerFailureLogged = false;
    ULONGLONG retryMarkerAt = 0;
    ULONGLONG retryStatusAt = 0;
    ULONGLONG clearSince = 0;
    Hash ownerModifier = 0, markerModifier = 0;

    bool commit(const Record& next);
    bool changeStatus(Status status);
    void logRecord(const char* label) const;
    void removeMarker();
    void clearRegistration();
    bool knownBoatExists() const;
    bool liveBoatExists() const;
    void updateMinimapVisibility(Vehicle live);
    void maintainMarker();
    bool matchingVehicleNear(Vector3 position, float radius) const;
    bool matchingRecentVehicle() const;
    void trackBoat(Ped player);
    Bounds deliveryBounds() const;
    bool canReplaceLiveBoat() const;
    void callBoat(Ped player);
    void unregisterBoat();
};

std::array<Vessel, maxVessels> vessels{};
Vehicle trialBoat{};
std::wstring legacyPath;
std::wstring fleetV2Path,fleetV3Path;
std::wstring dockPath;
std::wstring paymentPath;
std::wstring recordPath;
std::wstring tempPath;
HANDLE registryLock = INVALID_HANDLE_VALUE;
Action action = Action::None;
ULONGLONG unregisterUntil = 0;
ULONGLONG phoneCallUntil = 0;
Ped phoneCaller;
Hash phoneOwner=0;
bool delivering=false;
size_t selectedSlot = 0;
size_t pendingSlot=maxVessels;
size_t unregisterSlot = maxVessels;
DockSite dockSite;
bool dockConfigured = false;
bool dockSupported = false;
Ped dockmaster;
uint64_t dockmasterModel = 0;
uint64_t savedDockmasterModel = 0;
uint64_t requestedDockmasterModel = 0;
uint64_t failedDockmasterModel = 0;
bool preferredDockworkerFailed = false;
ULONGLONG dockModelDeadline = 0;
ULONGLONG retryDockmasterAt = 0;
bool dockmasterPlaced = false;
bool dockPlacementKeyDown = false;
bool dockRemovalKeyDown = false;
bool dockInteractionKeyDown = false;

const NMVI_Shop* shopApi=nullptr;
const NMVI_Client marinaClient{sizeof(NMVI_Client),NMVI_ABI_VERSION,"marina",nullptr,nullptr,nullptr};
void confirmation(const char* message) {
    if (shopApi && shopApi->host) shopApi->host->toast(message);
}
void deliveryNotice(const char* message) {
    logLine(message);
    if(!shopApi || !shopApi->host || shopApi->host->toast(message)!=0)
        showNotification(message);
}
namespace feedback {
enum class Note {
#define MSG(key, text) key,
#include "ShopMessages.inc"
#undef MSG
    Count
};
constexpr const char* names[] = {
#define MSG(key, text) "msg" #key,
#include "ShopMessages.inc"
#undef MSG
};
constexpr Hash key(const char* s,bool exact=false) {
    Hash h=0;
    while (*s) {
        unsigned char c=*s++;
        h+=!exact && c>='A' && c<='Z' ? c+32 : c;
        h+=h<<10; h^=h>>6;
    }
    h+=h<<3; h^=h>>11; return h+(h<<15);
}
Hash root=0, status[std::size(names)]{}, price[47]{}, sale[47]{};
bool active=false;
Hash current=0, shownPrice=0, headings[29]{}, canopyAvailable{}, hasBodywork{}, hasInterior{}, interiorRows[4]{}, currentHeading=0, showPrice=0;
Hash fleetIndex{},fleetCount{},fleetValue{},activeHull[5]{},storedHull[5]{};
Hash stored[5]{}, absent[4]{}, lengths[41]{}, length=0, spec=0, bank=0, pocket=0;
Hash owned=0, unowned=0, repaired=0, needsRepair=0, specValid=0, moneyValid=0;
Hash saleSelect=0;
Hash bankEnabled=0,pocketEnabled=0,cashImmediate=0;
Hash paintNames[62]{};
Hash gearList=0,gearPicker=0,gearTitles[8]{},gearIds[13]{},partIds[41]{},liveryBase=0,liveryBare=0,liveryDesign=0,liveryRegistered=0;
Hash gearTitle=0,gearId=0,gearIndex=0,gearCount=0;
bool number(Hash& field,const char* name,int value) {
    if(!field) field=DATABINDING::_DATABINDING_ADD_DATA_INT_BY_HASH(root,key(name),value);
    if(field==UINT32_MAX) field=0;
    if(field) DATABINDING::_DATABINDING_WRITE_DATA_INT(field,value);
    return field!=0;
}
struct PaintCell { Hash valid,saved,selected,paint,numbered,color,index; };
PaintCell chips[16]{};
Hash paintLeft{},paintRight{},paintPreview{};
void paintArrows(bool left,bool right) {
    if(!paintLeft || !paintRight) return;
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(paintLeft,left);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(paintRight,right);
}
Hash resprayMode{},liveryMode{},paintChannels{},paintSaved{},liveryLabels[16][3]{};
void setPaintMode(bool paint,bool livery,bool channels) {
    using namespace DATABINDING;
    _DATABINDING_WRITE_DATA_BOOL(resprayMode,paint);
    _DATABINDING_WRITE_DATA_BOOL(liveryMode,livery);
    _DATABINDING_WRITE_DATA_BOOL(paintChannels,channels);
    if(paintSaved) _DATABINDING_WRITE_DATA_BOOL(paintSaved,FALSE);
}
void liveryLabel(int row,int kind) {
    if(!liveryLabels[row][2]) return;
    for(int i=0;i<3;++i) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(liveryLabels[row][i],i==kind);
}
Hash categoryActive[11]{},categoryInactive[11]{},paintType{},channelNames[11]{},activeChannel{};
Hash channelRank{},channelCount{};
bool chipsReady=false;
void paintCell(int i,int index,bool saved,bool selected,unsigned label) {
    if(!chipsReady) return;
    auto& c=chips[i];
    using namespace DATABINDING;
    if(index) {
        _DATABINDING_WRITE_DATA_INT(c.color,int(label));
        _DATABINDING_WRITE_DATA_INT(c.index,index);
        _DATABINDING_WRITE_DATA_BOOL(c.numbered,!label);
        _DATABINDING_WRITE_DATA_BOOL(c.paint,label!=0);

        if(selected) {
            _DATABINDING_WRITE_DATA_BOOL(paintSaved,saved);
            if(paintPreview) _DATABINDING_WRITE_DATA_BOOL(paintPreview,!saved);
        }
    }
    _DATABINDING_WRITE_DATA_BOOL(c.saved,index && saved);
    _DATABINDING_WRITE_DATA_BOOL(c.selected,index && selected);
    _DATABINDING_WRITE_DATA_BOOL(c.valid,index!=0);
}
void switchTo(Hash& old,Hash next) {
    if (old && old!=next) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(old,FALSE);
    if (next) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(next,TRUE);
    old=next;
}
void paintHeader(const int (&tabs)[6],int group,int type,int channel) {
    if(!chipsReady) return;
    static int lastType=-1,lastGroup=-1;
    if(lastType!=type || lastGroup!=group) {
        lastType=type;lastGroup=group;
        char line[96];
        std::snprintf(line,sizeof(line),"Marina paint row: group=%d fitted type=%d",group,type);
        logLine(line);
    }
    for(int g=0;g<11;++g) {
        bool visible=false;
        for(int tab:tabs) visible|=tab==g;
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(categoryActive[g],visible && g==group);
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(categoryInactive[g],visible && g!=group);
    }
    switchTo(activeChannel,channelNames[channel]);
    DATABINDING::_DATABINDING_WRITE_DATA_INT(paintType,type);
}
void show(Note note) {
    if (!active) return;
    // The choice band owns confirmation text while the native yes/no prompts are active.
    if(note==Note::ConfirmSale) return switchTo(current,0);
    const auto field=status[static_cast<size_t>(note)];
    if (field!=current && note==Note::GearSaved) confirmation("Equipment saved for recall.");
    if (field!=current && note==Note::PaintSaved) confirmation("Appearance saved for delivery.");
    switchTo(current,field);
}
bool init(int index) {
    if (!root || index<0 || index>=47 || !nativeExists(0xD1358F29436A2C51ull) ||
        !nativeExists(0x6EFB988F547774B4ull)) return false;
    auto bind=[](Hash& field,const char* name) {
        if (!field) field=DATABINDING::_DATABINDING_ADD_DATA_BOOL_BY_HASH(root,key(name),FALSE);
        if(field==UINT32_MAX) field=0;
        return field!=0;
    };
    for(size_t i=0;i<std::size(names);++i) if(!bind(status[i],names[i])) return false;
    for(size_t i=1;i<std::size(price);++i)
        if(!bind(price[i],("price"+std::to_string(i)).c_str())) return false;
    for(size_t i=1;i<std::size(sale);++i)
        if(!bind(sale[i],("sale"+std::to_string(i)).c_str())) return false;
    if(!bind(showPrice,"showprice") || !number(fleetValue,"fleetvalue",0)) return false;
    for(size_t i=1;i<std::size(paintNames);++i)
        if(!bind(paintNames[i],("paintname"+std::to_string(i)).c_str())) return false;
    if(!bind(resprayMode,"respraymode") || !bind(liveryMode,"liverymode") ||
       !bind(paintChannels,"paintchannels")) return false;
    setPaintMode(false,false,false);
    number(channelRank,"channelrank",0);
    number(channelCount,"channelcount",0);
    chipsReady=number(paintType,"swatchtype",0) && bind(paintSaved,"paintsaved");
    // Optional presentation fields must never disable a working selector.
    if(!bind(paintPreview,"paintpreview") || !bind(paintLeft,"paintleft") || !bind(paintRight,"paintright"))
        logLine("Marina: optional paint hints unavailable.");

    for(int g=0;g<11;++g) {
        chipsReady=bind(categoryActive[g],("paintcategory"+std::to_string(g)).c_str()) &&
            bind(categoryInactive[g],("paintunselected"+std::to_string(g)).c_str()) && chipsReady;
        if(categoryActive[g]) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(categoryActive[g],FALSE);
        if(categoryInactive[g]) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(categoryInactive[g],FALSE);
    }
    for(int i=1;i<=10;++i)
        chipsReady=bind(channelNames[i],("paintchannel"+std::to_string(i)).c_str()) && chipsReady;
    for(int i=0;i<16;++i) {
        constexpr const char* labels[]={"liveryfactory","liverybare","liverydesign"};
        for(int j=0;j<3;++j)
            chipsReady=bind(liveryLabels[i][j],(labels[j]+std::to_string(i)).c_str()) && chipsReady;
        auto& c=chips[i];
        auto prefix="chip"+std::to_string(i);
        chipsReady=bind(c.valid,(prefix+"valid").c_str()) && bind(c.saved,(prefix+"saved").c_str())
            && bind(c.selected,(prefix+"focus").c_str())
            && bind(c.paint,(prefix+"paint").c_str()) && bind(c.numbered,(prefix+"number").c_str())
            && number(c.color,(prefix+"color").c_str(),0) && number(c.index,(prefix+"index").c_str(),0) && chipsReady;
    }
    if(!chipsReady) logLine("Paint fields unavailable, customization disabled");
    if(!bind(gearList,"gearlist") || !bind(gearPicker,"gearpicker")) return false;
    for(int i=0;i<=12;++i) {
        if(!bind(gearIds[i],("gearid"+std::to_string(i)).c_str())) return false;

        if(i<8 && !bind(gearTitles[i],("geartitle"+std::to_string(i+19)).c_str())) return false;
    }
    for(int i=1;i<=40;++i) if(!bind(partIds[i],("partid"+std::to_string(i)).c_str())) return false;
    if(!bind(liveryBase,"liverybase") || !bind(liveryBare,"liverybare") ||
       !bind(liveryDesign,"liverydesign") || !bind(liveryRegistered,"liveryregistered")) return false;
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(gearList,TRUE);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(gearPicker,FALSE);
    switchTo(gearTitle,0);switchTo(gearId,0);if(!number(gearIndex,"gearindex",0) || !number(gearCount,"gearcount",0)) return false;
    if(!bind(canopyAvailable,"canopyavailable") || !bind(hasBodywork,"hasbodywork") || !bind(hasInterior,"hasinterior")) return false;
    for(int i=0;i<4;++i) if(!bind(interiorRows[i],("interiorrow"+std::to_string(i+1)).c_str())) return false;
    for(int i=1;i<=28;++i) if(!bind(headings[i],("heading"+std::to_string(i)).c_str())) return false;
    if(!bind(bankEnabled,"bankedenabled") || !bind(pocketEnabled,"pocketenabled") ||
       !bind(cashImmediate,"cashimmediate") || !bind(saleSelect,"saleselect")) return false;
    if(!bind(unowned,"unownedboat") || !bind(repaired,"repaired") || !bind(needsRepair,"needsrepair")) return false;
    if(!bind(owned,"ownedboat") || !bind(specValid,"specvalid") || !bind(moneyValid,"moneyvalid")) return false;
    for(int i=0;i<5;i++) {
        if(!bind(activeHull[i],("activehull"+std::to_string(i+1)).c_str()) ||
           !bind(storedHull[i],("storedhull"+std::to_string(i+1)).c_str())) return false;
    }
    for(int i=0;i<5;i++) if(!bind(stored[i],("stored"+std::to_string(i+1)).c_str())) return false;
    for(int i=0;i<4;i++) if(!bind(absent[i],("absent"+std::to_string(i+1)).c_str())) return false;
    for(int i=0;i<=40;i++) if(!bind(lengths[i],("length"+std::to_string(i)).c_str())) return false;
    active=true;
    switchTo(currentHeading,headings[1]);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(showPrice,index!=0);
    switchTo(shownPrice,price[index]);
    show(index ? Note::Welcome : Note::Unavailable);
    return true;
}
}
using feedback::Note;
void tell(const char* message) {
    char line[240];
    std::snprintf(line, sizeof(line), "Brian's Marina: %s", message);
    logLine(line);
    if (delivering && !feedback::active) {
        if(!shopApi || !shopApi->host || shopApi->host->toast(message)!=0) showNotification(line);
        return;
    }
    if (!feedback::active) return showNotification(line);
    auto note=Note::Blocked;
    if(std::strstr(message,"already be registered")) note=Note::Duplicate;
    else if(std::strstr(message,"five slots")) note=Note::Full;
    else if(std::strstr(message,"Spendable")) note=Note::Poor;
    else if(std::strstr(message,"registered in slot")) note=Note::Paid;
    else if(std::strstr(message,"review") || std::strstr(message,"unconfirmed") ||
            std::strstr(message,"registry write failed")) note=Note::Pending;
    feedback::show(note);
}

float distanceSquared(Vector3 a, Vector3 b) {
    const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return x * x + y * y + z * z;
}

#include "FleetStorage.h"
#include "LiveryStorage.h"
#include "Canopy.h"
#include "Interior.h"

bool Vessel::changeStatus(Status status) {
    Record next = record;
    next.status = status;
    if (commit(next)) return true;
    tell("Could not save the updated boat status.");
    return false;
}

bool readImage(uintptr_t rva, void* out, size_t size) {
    const auto base = reinterpret_cast<uintptr_t>(getGameBase());
    SIZE_T count = 0;
    return base && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(base + rva),
                                     out, size, &count) && count == size;
}

bool freeRoamScene() {
    uint8_t mission = 0;
    return readImage(missionByteRva, &mission, sizeof(mission)) && mission == 0 &&
           !STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() && CAM::IS_SCREEN_FADED_IN();
}

bool gameplayReady() {
    return freeRoamScene() && CAM::IS_GAMEPLAY_CAM_RENDERING();
}

bool exists(Entity entity) {
    return entity.valid() && ENTITY::DOES_ENTITY_EXIST(entity);
}

uint64_t modelOf(Entity entity) {
    return vh::invoke<uint64_t>(modelNative, entity);
}

Bounds readBounds(Vehicle boat) {
    Bounds bounds;
    // Script 08d17348:0x191d49 uses these results as min/max entity extents.
    vh::invoke<void>(entityBoundsNative, boat, &bounds.minimum, &bounds.maximum);
    return bounds;
}

bool validBounds(const Bounds& bounds) {
    const auto lo = bounds.minimum, hi = bounds.maximum;
    return std::fabs(lo.x) < 100.0f && std::fabs(lo.y) < 100.0f && std::fabs(lo.z) < 100.0f &&
           std::fabs(hi.x) < 100.0f && std::fabs(hi.y) < 100.0f && std::fabs(hi.z) < 100.0f &&
           hi.x > lo.x && hi.y > lo.y && hi.z > lo.z;
}

float horizontalRadius(const Bounds& bounds) {
    return std::hypot((std::max)(std::fabs(bounds.minimum.x), std::fabs(bounds.maximum.x)),
                      (std::max)(std::fabs(bounds.minimum.y), std::fabs(bounds.maximum.y)));
}

bool deliverableHull(const Bounds& hull) {
    return validBounds(hull) && horizontalRadius(hull) <= maxDeliveryRadius &&
        (std::max)(hull.maximum.x-hull.minimum.x,hull.maximum.y-hull.minimum.y) <= maxRecoveryHullLength;
}

void Vessel::logRecord(const char* label) const {
    equipment::log(label,record.model,record.gear);
    char line[280];
    std::snprintf(line, sizeof(line),
                  "Brian's Marina: %s model=%016llx position=(%.2f, %.2f, %.2f) heading=%.2f status=%u bounds=(%.2f, %.2f, %.2f) to (%.2f, %.2f, %.2f)",
                  label, static_cast<unsigned long long>(record.model), record.lastPosition.x, record.lastPosition.y,
                  record.lastPosition.z, record.heading, static_cast<unsigned>(record.status),
                  record.bounds.minimum.x, record.bounds.minimum.y, record.bounds.minimum.z,
                  record.bounds.maximum.x, record.bounds.maximum.y, record.bounds.maximum.z);
    logLine(line);
}

#include "VesselMarkers.inc"

bool waterHeight(Vector3 probe, float& water) {
    water = std::numeric_limits<float>::quiet_NaN();
    return WATER::GET_WATER_HEIGHT_NO_WAVES(probe, reinterpret_cast<Any>(&water)) && std::isfinite(water);
}

bool validDockSite(const DockSite& site) {
    return std::fabs(site.position.x) < 100000.0f && std::fabs(site.position.y) < 100000.0f &&
           std::fabs(site.position.z) < 10000.0f && std::fabs(site.heading) <= 360.0f;
}

void loadDockSite() {
    wchar_t line[160];
    GetPrivateProfileStringW(L"Dockmaster", L"Position", L"", line, ARRAYSIZE(line), dockPath.c_str());
    DockSite loaded{};
    if (std::swscanf(line, L"%f %f %f %f", &loaded.position.x, &loaded.position.y,
                     &loaded.position.z, &loaded.heading) == 4 && validDockSite(loaded)) {
        // Only recover the previous model. A test NPC requires an explicit placement this session.
        unsigned long long model = 0;
        GetPrivateProfileStringW(L"Dockmaster", L"Model", L"", line, ARRAYSIZE(line), dockPath.c_str());
        if (std::swscanf(line, L"%llx", &model) == 1) savedDockmasterModel = model;
    }
}

void releaseDockmaster() {
    dockmasterPlaced = false;
    if (!exists(dockmaster) || modelOf(dockmaster) != dockmasterModel) {
        dockmaster = {};
        dockmasterModel = 0;
        return;
    }
    Ped removal = dockmaster;
    PED::DELETE_PED(reinterpret_cast<Any>(&removal));
    if (!exists(dockmaster)) {
        dockmaster = {};
        dockmasterModel = 0;
    }
}

void releaseDockModel() {
    if (!requestedDockmasterModel) return;
    vh::invoke<void>(releaseModelNative, requestedDockmasterModel);
    requestedDockmasterModel = 0;
    dockModelDeadline = 0;
}

void removeDockSite() {
    if (dockConfigured && !WritePrivateProfileStringW(L"Dockmaster", L"Position", nullptr, dockPath.c_str())) {
        return tell("Could not clear the saved dockmaster position.");
    }
    dockConfigured = false;
    releaseDockModel();
    releaseDockmaster();
    tell(exists(dockmaster) ? "Dockmaster disabled. Removal pending." :
                              "Dockmaster removed. Ctrl+Shift+D sets a new spot.");
}

bool nearWater(Vector3 position) {
    constexpr float range = 8.0f;
    for (const Vector3 offset : {Vector3{range, 0, 0, 0}, Vector3{-range, 0, 0, 0},
                                 Vector3{0, range, 0, 0}, Vector3{0, -range, 0, 0}}) {
        float height;
        const Vector3 probe{position.x + offset.x, position.y + offset.y, position.z + 2.0f, 0};
        if (waterHeight(probe, height) && std::fabs(position.z - height) < 5.0f) return true;
    }
    return false;
}

void placeDockmaster(Ped player) {
    DockSite site{ENTITY::GET_ENTITY_COORDS(player, FALSE), ENTITY::GET_ENTITY_HEADING(player)};
    site.position._w = 0;
    if (!validDockSite(site) || !PED::IS_PED_ON_FOOT(player) || ENTITY::IS_ENTITY_IN_WATER(player) ||
        !nearWater(site.position)) {
        return tell("Stand on a clear dock close to the water to set the test dockmaster.");
    }
    wchar_t line[160];
    if (std::swprintf(line, ARRAYSIZE(line), L"%.4f %.4f %.4f %.4f", site.position.x, site.position.y,
                      site.position.z, site.heading) < 0 ||
        !WritePrivateProfileStringW(L"Dockmaster", L"Position", line, dockPath.c_str())) {
        return tell("Could not save the test dockmaster position.");
    }
    releaseDockmaster();
    releaseDockModel();
    dockSite = site;
    dockConfigured = true;
    preferredDockworkerFailed = false;
    failedDockmasterModel = 0;
    retryDockmasterAt = 0;
    tell("Dockmaster location set. Step back two meters, then wait for the dockmaster.");
}

bool validDockModel(uint64_t model) {
    return model && vh::invoke<bool>(isModelValidNative, model) && vh::invoke<bool>(isPedModelNative, model);
}

uint64_t chooseDockModel(Ped player) {
    if (!preferredDockworkerFailed) {
        if (validDockModel(preferredDockworkerModel)) return preferredDockworkerModel;
        preferredDockworkerFailed = true;
        logLine("Brian's Marina: the preferred dockworker model is unavailable on this build.");
    }
    if (savedDockmasterModel != failedDockmasterModel && validDockModel(savedDockmasterModel)) return savedDockmasterModel;
    Ped ambient{};
    if (!PED::GET_CLOSEST_PED(dockSite.position, 110.0f, TRUE, TRUE, reinterpret_cast<Any>(&ambient),
                              FALSE, FALSE, TRUE, FALSE) ||
        ambient == player || ambient == dockmaster || !exists(ambient) ||
        ENTITY::IS_ENTITY_A_MISSION_ENTITY(ambient) || ENTITY::IS_ENTITY_DEAD(ambient) ||
        !PED::IS_PED_HUMAN(ambient)) return 0;
    const uint64_t model = modelOf(ambient);
    return model != failedDockmasterModel && validDockModel(model) ? model : 0;
}

void failDockSpawn(uint64_t model, const char* reason) {
    if (model == preferredDockworkerModel) preferredDockworkerFailed = true;
    failedDockmasterModel = model;
    char line[192];
    std::snprintf(line, sizeof(line), "Brian's Marina: dockmaster model=%016llx %s.",
                  static_cast<unsigned long long>(model), reason);
    logLine(line);
    releaseDockModel();
    retryDockmasterAt = GetTickCount64() + 5000;
}

void maintainDockmaster(Ped player, bool ready) {
    if (!dockConfigured) {
        if (ready && dockmaster.valid()) releaseDockmaster();
        return;
    }
    uint8_t mission = 0;
    if ((readImage(missionByteRva, &mission, sizeof(mission)) && mission) ||
        (exists(player) && distanceSquared(ENTITY::GET_ENTITY_COORDS(player, FALSE), dockSite.position) > 80.0f * 80.0f)) {
        releaseDockmaster();
        releaseDockModel();
        failedDockmasterModel = 0;
        return;
    }
    if (!ready) return;
    if (exists(dockmaster)) {
        if (modelOf(dockmaster) == dockmasterModel && !ENTITY::IS_ENTITY_DEAD(dockmaster)) {
            if (dockmasterPlaced) return;
            const Vector3 actual = ENTITY::GET_ENTITY_COORDS(dockmaster, FALSE);
            if (distanceSquared(actual, dockSite.position) > 1.0f ||
                std::fabs(actual.z - dockSite.position.z) > 0.65f || ENTITY::IS_ENTITY_IN_WATER(dockmaster) ||
                !ENTITY::IS_ENTITY_VISIBLE(dockmaster)) {
                failDockSpawn(dockmasterModel, "ped did not stay visible at the dock");
                releaseDockmaster();
                return;
            }
            ENTITY::FREEZE_ENTITY_POSITION(dockmaster, TRUE);
            dockmasterPlaced = true;
            savedDockmasterModel = dockmasterModel;
            wchar_t modelText[24];
            std::swprintf(modelText, ARRAYSIZE(modelText), L"%016llx", static_cast<unsigned long long>(dockmasterModel));
            WritePrivateProfileStringW(L"Dockmaster", L"Model", modelText, dockPath.c_str());
            char line[180];
            std::snprintf(line, sizeof(line), "Brian's Marina: dockmaster model=%016llx at (%.2f, %.2f, %.2f).",
                          static_cast<unsigned long long>(dockmasterModel), actual.x, actual.y, actual.z);
            logLine(line);
            return tell("Dockmaster at the saved spot. Walk up and press Ctrl+Shift+E.");
        }
        releaseDockmaster();
        if (exists(dockmaster)) return;
    }
    const auto now = GetTickCount64();
    if (now < retryDockmasterAt ||
        distanceSquared(ENTITY::GET_ENTITY_COORDS(player, FALSE), dockSite.position) < 2.0f * 2.0f ||
        !ENTITY::HAS_COLLISION_LOADED_AROUND_POSITION(dockSite.position)) return;
    if (!requestedDockmasterModel) {
        requestedDockmasterModel = chooseDockModel(player);
        if (!requestedDockmasterModel) {
            retryDockmasterAt = now + 5000;
            return;
        }
        vh::invoke<void>(requestModelNative, requestedDockmasterModel, FALSE);
        dockModelDeadline = now + 6000;
    }
    const uint64_t model = requestedDockmasterModel;
    if (!vh::invoke<bool>(hasModelLoadedNative, model)) {
        if (now >= dockModelDeadline) failDockSpawn(model, "timed out while loading");
        return;
    }
    Ped spawned{};
    if (!spawnPed(model, dockSite.position, dockSite.heading, &spawned) || !exists(spawned)) {
        failDockSpawn(model, "loaded but spawn did not return a live ped");
        return;
    }
    releaseDockModel();
    dockmaster = spawned;
    dockmasterModel = model;
    if (!gameplayReady() || PLAYER::PLAYER_PED_ID() != player ||
        modelOf(dockmaster) != model || ENTITY::IS_ENTITY_IN_WATER(dockmaster)) {
        releaseDockmaster();
        return;
    }
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(dockmaster, TRUE, FALSE);
    // Spawn interprets Z as the feet, while the saved point is the player's
    // entity origin. Apply that origin directly, then settle against the pier.
    const BOOL grounded = ENTITY::PLACE_ENTITY_ON_GROUND_PROPERLY(dockmaster, FALSE);
    const Vector3 groundPosition = ENTITY::GET_ENTITY_COORDS(dockmaster, FALSE);
    if (!grounded || std::fabs(groundPosition.z - dockSite.position.z) > 0.65f) {
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(dockmaster, dockSite.position, FALSE, FALSE, TRUE, -1.0f);
    }
    ENTITY::SET_ENTITY_VISIBLE(dockmaster, TRUE);
    ENTITY::RESET_ENTITY_ALPHA(dockmaster);
    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(dockmaster, TRUE);
}

struct BoatSpec {
    uint64_t model;
    Hash preset;
    const char* name;
    const char* label;
    int64_t price;
};
constexpr BoatSpec catalogue[] = {
#include "BoatCatalog.inc"
};
static_assert(std::size(catalogue) == 46);

const BoatSpec* lookup(uint64_t model, Hash preset) {
    for (const auto& spec : catalogue)
        if (spec.model == model && spec.preset == preset) return &spec;
    return nullptr;
}

const BoatSpec* identifyBoat(Vehicle boat, Record& record) {
    // Same identifier queried by stock vehicle details in 08d17348:0x43947.
    // Only accept a preset when both the model and the exact progress ID match.
    const Hash id = nativeExists(0xDE8970004F3DF5DEull)
        ? vh::invoke<Hash>(0xDE8970004F3DF5DEull, boat) : 0;
    record.preset = lookup(record.model, id) ? id : 0;
    const auto* spec = lookup(record.model, record.preset);
    char line[180];
    std::snprintf(line, sizeof(line), "Marina: vehicle=%016llx detail=%08x matched=%s",
        static_cast<unsigned long long>(record.model), id, spec ? spec->name : "unknown");
    logLine(line);
    return spec;
}

std::string dollars(int64_t amount) {
    auto text = std::to_string(amount);
    for (int i = static_cast<int>(text.size())-3; i > 0; i-=3) text.insert(i, ",");
    return "$" + text;
}

bool paymentCodeVerified() {
    auto matches = [](uintptr_t rva, const auto& expected) {
        std::array<uint8_t, sizeof(expected)> bytes{};
        return readImage(rva, bytes.data(), bytes.size()) &&
               std::memcmp(bytes.data(), expected, bytes.size()) == 0;
    };
    constexpr uint8_t wallet[] = {0x48, 0x8b, 0x05, 0x31, 0x87, 0xc7, 0x07, 0x48, 0x85, 0xc0};
    constexpr uint8_t balance[] = {0x56, 0x48, 0x83, 0xec, 0x20, 0x89, 0xd6, 0x89, 0xca};
    constexpr uint8_t submit[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53};
    constexpr uint8_t prepare[] = {0x45, 0x33, 0xc0, 0x33, 0xc9, 0x41, 0x8d, 0x50, 0x02};
    // Stock alternative-payment branch at 0x2b03bd1 explicitly supplies the checking pool.
    constexpr uint8_t branch[] = {0xc7,0x44,0x24,0x30,0x76,0x8b,0x98,0x73,0xc7,0x44,0x24,0x28,0x3a,0xa7,0x5a,0x54};
    constexpr uint8_t frame[] = {0x48,0x81,0xec,0x08,0x02,0x00,0x00};
    return matches(activeWalletRva, wallet) && matches(cashBalanceRva, balance) &&
           matches(submitPaymentRva, submit) && matches(submitPaymentRva+12, frame) &&
           matches(preparePaymentThreadRva, prepare) && matches(0x2b03bd1, branch);
}

struct DockWallet {
    void* object = nullptr;
    uint32_t id = UINT32_MAX;
};

DockWallet activeDockWallet() {
    const auto base = reinterpret_cast<uintptr_t>(getGameBase());
    auto resolve = reinterpret_cast<void* (*)()>(base + activeWalletRva);
    void* object = resolve();
    uintptr_t vtable = 0, getId = 0;
    if (!object ||
        !ReadProcessMemory(GetCurrentProcess(), object, &vtable, sizeof(vtable), nullptr) ||
        !vtable || !ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(vtable + 8),
                                      &getId, sizeof(getId), nullptr)) return {};
    MEMORY_BASIC_INFORMATION region{};
    if (!VirtualQuery(reinterpret_cast<void*>(getId), &region, sizeof(region)) ||
        region.AllocationBase != getGameBase() ||
        !(region.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) ||
        (region.Protect & PAGE_GUARD)) return {};
    const auto id = reinterpret_cast<uint32_t (*)(void*)>(getId)(object);
    return id == UINT32_MAX ? DockWallet{} : DockWallet{object, id};
}

int64_t registrationCash(const DockWallet& wallet, uint32_t pool = checkingPool) {
    const auto base = reinterpret_cast<uintptr_t>(getGameBase());
    return reinterpret_cast<int64_t (*)(uint32_t, uint32_t)>(base + cashBalanceRva)(wallet.id, pool);
}

void logCash(const char* stage, const DockWallet& wallet, int64_t total) {
    const auto base = reinterpret_cast<uintptr_t>(getGameBase());
    auto balance = reinterpret_cast<int64_t (*)(uint32_t, uint32_t)>(base + cashBalanceRva);
    long long parts[5]{};
    for (size_t i = 0; i < std::size(cashPools); ++i) parts[i] = balance(wallet.id, cashPools[i]);
    char line[256];
    std::snprintf(line, sizeof(line), "Brian's Marina: %s wallet=%08x checking=%lld pools=[%lld,%lld,%lld,%lld,%lld]",
                  stage, wallet.id, static_cast<long long>(total), parts[0], parts[1], parts[2], parts[3], parts[4]);
    logLine(line);
}

#include "PaymentJournal.h"

struct DockQuote {
    Ped player{};
    Vehicle boat{};
    uint64_t model = 0;
    uint32_t wallet = UINT32_MAX;
    ULONGLONG expires = 0;
    Hash preset = 0;
} dockQuote;

bool trialSettled(Vehicle boat);
#include "RegisterBoat.inc"

// Presence only. Runtime prop handles cannot serve as persistent equipment IDs.
void logPropSlots(Vehicle boat, uint64_t model, const char* stage) {
    if (!nativeExists(0x9FD7FC1A31D53290ull)) {
        logLine("Marina: vehicle prop lookup unavailable.");
        return;
    }
    unsigned mask = 0;
    for (int slot=0; slot<8; ++slot)
        if (PROPSET::_GET_VEHICLE_PROP_SET(boat,slot).valid()) mask |= 1u << slot;
    char line[224];
    std::snprintf(line,sizeof(line),"Marina: %s model=%016llx prop-slot mask=0x%02x hull=%llx/%llx last=%d lastB=%d livery=%08x",
        stage,model,mask,boat.a,boat.b,PLAYER::GET_PLAYERS_LAST_VEHICLE()==boat,
        PLAYER::VI_GET_PLAYERS_LAST_VEHICLE_B()==boat,equipment::supported()?paint::read(boat,10):0u);
    logLine(line);
}

// Diagnostic only. The item set is a temporary list, never a persistent handle.
// Stock script 08d17348:0xd73d4 resolves indexed items to two-cell entities.
constexpr uint64_t deckKeys[]={0x55372a04b40fd03full,0x045fa2af544dc613ull,0x575732670bbbfea4ull,0xfd8a572bfcd11e2bull};
struct Deck {
    Entity objects[4]{};
    uint64_t models[4]{};
    unsigned found=0, repeated=0;
    void add(int slot,uint64_t model,Entity object) {
        if(!model || slot<0 || slot>=8) return;
        for(int i=0;i<4;i++) if(models[i]==model) {
            repeated|=1u<<i;
            return;
        }
        for(int i=0;i<4;i++) if(!models[i]) {
            objects[i]=object;
            models[i]=model;
            found|=1u<<i;
            return;
        }
    }
    unsigned unique() const {return found & ~repeated;}
    uint32_t signature() const {
        uint32_t h=2166136261u;
        for(auto m:models) for(int i=0;i<8;i++) h=(h^uint8_t(m>>(8*i)))*16777619u;
        return 0x80000000u|(h&0x7ffffff0u);
    }
    // Old L35P masks used the original four keys, independent of scan order.
    int mask(uint32_t saved) const {
        if(!saved) return 0;
        if(saved&0x80000000u) return (saved&~15u)==signature() ? int(saved&15u) : -1;
        int bits=0;
        for(int k=0;k<4;k++) if(saved&(1u<<k)) {
            int i=0;
            while(i<4 && models[i]!=deckKeys[k]) ++i;
            if(i==4) return -1;
            bits|=1<<i;
        }
        return bits;
    }
};
bool readDeck(Vehicle boat, Deck& deck, bool trace=false, Entity interaction={}) {
    if (!exists(boat)) return false;
    constexpr uint64_t required[] = {
        0x9FD7FC1A31D53290ull,0x9F01F96A8C7D8E49ull,0xCCDFF9A55E50E9F7ull,
        0xAC10A3892CF89A2Eull,0x539FE756AA0D1C8Aull,0xF05489EDD8A5D1D3ull,
        0x36387e8742391c9bull,0x2B1050F111FB3F50ull,0xEFAB646D8ED43960ull
    };
    for (auto id : required)
        if (!nativeExists(id)) return false;
    const auto model = modelOf(boat);
    const auto* spec = lookup(model,0);
    const auto origin = ENTITY::GET_ENTITY_COORDS(boat,FALSE);
    const float angle = ENTITY::GET_ENTITY_HEADING(boat)*degreesToRadians;
    const float ca=std::cos(angle), sa=std::sin(angle);
    char line[210];
    int total=0;
    logPropSlots(boat,model,"manual scan");
    for (int slot=0; slot<8; ++slot) {
        const auto props = PROPSET::_GET_VEHICLE_PROP_SET(boat,slot);
        if (!props.valid()) continue;
        const int items = ITEMSET::CREATE_ITEMSET(TRUE);
        if (!ITEMSET::IS_ITEMSET_VALID(items)) return false;
        // The build reads the optional model key as a full 64-bit cell. Zero includes all models.
        const int found = vh::invoke<int>(0x9F01F96A8C7D8E49ull, props, items, uint64_t{0}, FALSE, FALSE);
        const int count = ITEMSET::GET_ITEMSET_SIZE(items);
        std::snprintf(line,sizeof(line),"Marina: %s set=%d reported=%d items=%d",spec ? spec->name : "boat",slot,found,count);
        logLine(line);
        for (int i=0; i<count && i<256; ++i) {
            const int item = ITEMSET::GET_INDEXED_ITEM_IN_ITEMSET(i,items);
            if (!vh::invoke<bool>(0x36387e8742391c9bull,item)) continue;
            const auto obj = MISC::_GET_ENTITY_FROM_ITEM(item);
            if (!exists(obj)) continue;
            const auto pos = ENTITY::GET_ENTITY_COORDS(obj,FALSE);
            const float dx=pos.x-origin.x,dy=pos.y-origin.y;
            std::snprintf(line,sizeof(line),"Marina: set=%d item=%d model=%016llx offset=(%.2f,%.2f,%.2f)",
                          slot,i,modelOf(obj),dx*ca+dy*sa,dy*ca-dx*sa,pos.z-origin.z);
            logLine(line);
            if(trace && obj!=boat) {
                int visible=nativeExists(0x805BFB3500369134ull)?int(!!ENTITY::IS_ENTITY_VISIBLE(obj)):-1;
                int attached=nativeExists(0x6B68FAC1EAB5C3ADull)?int(!!ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(obj,boat)):-1;
                std::snprintf(line,sizeof(line),"GearTrace: set=%d item=%d visible=%d attached=%d scenarioTarget=%d relativeHeading=%.2f",
                              slot,i,visible,attached,int(obj==interaction),std::remainder(ENTITY::GET_ENTITY_HEADING(obj)-ENTITY::GET_ENTITY_HEADING(boat),360.f));
                logLine(line);
            }
            if(obj!=boat) deck.add(slot,modelOf(obj),obj);
            ++total;
        }
        ITEMSET::DESTROY_ITEMSET(items);
    }
    std::snprintf(line,sizeof(line),"%s | Prop scan logged %d objects.",spec ? spec->name : "Boat",total);
    logLine(line);
    return true;
}
void scanBoatProps(Ped player) {
    auto boat=PED::GET_VEHICLE_PED_IS_USING(player,FALSE);
    Deck deck{};
    if(!exists(boat) || VEHICLE::GET_DRIVER_OF_VEHICLE(boat)!=player ||
       !vh::invoke<bool>(boatNative,modelOf(boat)) || !readDeck(boat,deck))
        return tell("Scan unavailable. Drive a boat first.");
    tell("Deck survey saved to ViceHook.log.");
}
bool visibilityAvailable() {
    return nativeExists(0x37B27ED0E86B4B03ull) && nativeExists(0x805BFB3500369134ull);
}
void finishBoat(Vehicle boat,const Record& r) {
    if((r.finish&1) && nativeExists(0x0A0EB658A09199B2ull))
        VEHICLE::SET_VEHICLE_INTERIORLIGHT(boat,(r.finish&2)!=0);
    if((r.finish&4) && nativeExists(0x116EA2F58A73CB9Full))
        VEHICLE::SET_VEHICLE_DIRT_LEVEL(boat,0.f);
}
bool restoreDeck(Vehicle boat,const Record& r) {
    if(!r.hiddenDeck || !visibilityAvailable()) return true;
    Deck deck{};
    if(!readDeck(boat,deck)) return false;
    const int mask=deck.mask(r.hiddenDeck);
    if(mask<0 || (deck.unique()&mask)!=unsigned(mask)) return false;
    for(int i=0;i<4;++i) if(mask&(1u<<i))
        ENTITY::SET_ENTITY_VISIBLE(deck.objects[i],FALSE);
    return true;
}

bool inMarina(Vector3);
#include "StockId.h"
#include "Sale.h"
#include "SaleChoice.inc"

bool checkRegistration(Vehicle boat, Record& next, DockWallet& wallet, int64_t& cash) {
    auto reject = [](const char* reason) { dockQuote = {}; tell(reason); return false; };
    if (trialBoat.valid() && boat == trialBoat) return reject("The dock test boat cannot be registered.");
    if(saleReview) return reject("A sale needs review.");
    if(soldHulls.matches(boat)) return reject("This boat has been sold.");
    if (GetFileAttributesW(paymentPath.c_str()) != INVALID_FILE_ATTRIBUTES || GetLastError() != ERROR_FILE_NOT_FOUND) {
        return reject("A previous payment needs review. See ViceHook.log.");
    }
    if (std::any_of(vessels.begin(), vessels.end(), [&](const Vessel& vessel) {
            return vessel.record.model == next.model && (vessel.tracked == boat ||
                   (!vessel.knownBoatExists() && vessel.record.status == Status::LastSeen &&
                    distanceSquared(vessel.record.lastPosition, next.lastPosition) <=
                        deliveryTolerance * deliveryTolerance));
        })) {
        return reject("This boat may already be registered. Check Brian's Marina before paying.");
    }
    if (!availableSlot()) return reject("All five slots are occupied.");
    const auto* spec = identifyBoat(boat, next);
    if (!spec) return reject("No registration price for this model. No charge.");
    next.bounds = readBounds(boat);
    Vessel preview{};
    preview.record = next;
    const auto hull = preview.deliveryBounds();
    logPropSlots(boat, next.model, "registration check");
    const auto lo=hull.minimum, hi=hull.maximum;
    char detail[260];
    std::snprintf(detail,sizeof(detail),
        "Marina: %s liveValid=%d envelope=(%.2f,%.2f,%.2f)..(%.2f,%.2f,%.2f) span=%.2f x %.2f radius=%.2f",
        spec->name,validBounds(next.bounds),lo.x,lo.y,lo.z,hi.x,hi.y,hi.z,hi.x-lo.x,hi.y-lo.y,horizontalRadius(hull));
    logLine(detail);
    if (!validBounds(hull)) return reject("Hull dimensions unavailable. No charge. See ViceHook.log.");
    if (!deliverableHull(hull)) {
        std::snprintf(detail,sizeof(detail),"%s | %.1f x %.1f m, radius %.1f m. Limits %.0f m / %.0f m. No charge.",
            spec->name,hi.x-lo.x,hi.y-lo.y,horizontalRadius(hull),maxRecoveryHullLength,maxDeliveryRadius);
        return reject(detail);
    }
    static const bool paymentSupported = paymentCodeVerified();
    if (!paymentSupported) return reject("This build's wallet code could not be verified.");
    wallet = activeDockWallet();
    if (!wallet.object) return reject("The current player's payment wallet is unavailable.");
    cash = registrationCash(wallet);
    logCash("BuckMe quote", wallet, cash);
    if (cash < spec->price) {
        const auto reason = std::string(spec->name) + " costs " + dollars(spec->price) +
            ". Spendable BuckMe balance: " + dollars((std::max)(cash,int64_t{0})) + ".";
        return reject(reason.c_str());
    }

    return true;
}


// Brian's Boat Works and Marina, KY_41. Both the hoist and sling placements use this origin.
constexpr Vector3 hoist{-2545.920f, -5793.084f, 2.2545f};
constexpr Hash attendantId = 0xea2163f5; // Persistent character, schedule 0x98c8548b.
constexpr Hash contextAction = 0xb73bca77;
constexpr Hash cancelAction = 0x308588e6;
constexpr Hash inspectLabel = 0x237b9d9d;
constexpr Hash payLabel = 0x05e844ae;
#include "ShopPad.h"
#include "ExitHold.h"
struct MarinaSession {
    bool repaired=false, verifyRepair=false;
    ExitHold exitHold{};
    SaleQuote sale{};
    Ped player{};
    Vehicle boat{};
    uint64_t model = 0;
    int prompt = 0;
    int camera = 0;
    ULONGLONG started = 0;
    bool armed = false;
    DockWallet wallet{};
    Hash preset = 0;
    float angle = 0, elevation = 0, range = 0;
    ULONGLONG cameraTick = 0, nextLink = 0;
    ULONGLONG nextScan=0, nextAction=0, nextTab=0;
    shopPad::Edges pad{};
    int picker=0;
    ULONGLONG pickerQuiet=0;
    int page=0, row=0;
    Deck deck{};
    bool scanned=false;
    Record inspected{};
    bool shopResponsive = false, requestedShop = false, linked = false, linkPending = false;
} marina;

// NMVI owns the host. Marina consumes its own nonuniform focus and action channels.
namespace shopTest {
bool enabled=true;
bool active() { return shopApi && shopApi->active(&marinaClient); }
bool link(const char* target=nullptr) { return shopApi && shopApi->link(&marinaClient,target); }
bool event(Hash id) {
    alignas(16) std::array<uint32_t,8> buffer{};
    if (!UIEVENTS::EVENTS_UI_PEEK_MESSAGE(id,reinterpret_cast<Any>(buffer.data()))) return false;
    UIEVENTS::EVENTS_UI_POP_MESSAGE(id);
    return true;
}
// Page route acceptance alone does not mean any row has focus.
#define PRIVATE_CHANNEL(s) {feedback::key(s),feedback::key(s,true)}
int focusRow() {
    constexpr Hash rows[][2]={
        {0x61f7bc8a,0xb7c2e7d9}, // MARINA_ROW_FOCUS_1
        {0x4fed1875,0xa193bb7b}, // MARINA_ROW_FOCUS_2
        {0xb794e7c3,0x541f2093}, // MARINA_ROW_FOCUS_3
        {0xa55f4358,0x4614847e}, // MARINA_ROW_FOCUS_4
        {0xb4bbe215,0xec4850e3}, // MARINA_ROW_FOCUS_5
        {0xa48641aa,0xdde1b416}, // MARINA_ROW_FOCUS_6
        {0x9a482d2e,0x909a1988}, // MARINA_ROW_FOCUS_7
        {0xfdcf743b,0x025d7d0d}, // MARINA_ROW_FOCUS_8
        {0xedc4d426,0x2531c2b5}, // MARINA_ROW_FOCUS_9
        {0xd3c8de26,0x3e554a4c}, // MARINA_ROW_FOCUS_10
        {0x0b33ccfb,0x507feea1}, // MARINA_ROW_FOCUS_11
        {0xf66da36f,0x1ad88353}, // MARINA_ROW_FOCUS_12
        {0xbfb2b5f6,0x2d0e27be}, // MARINA_ROW_FOCUS_13
        {0x18f06874,0x1797fcde}, // MARINA_ROW_FOCUS_14
        {0x51815995,0xe165907a}, // MARINA_ROW_FOCUS_15
        {0x433ebd10,0xe9a2a0f4}, // MARINA_ROW_FOCUS_16
        {0xe804069c,0xbae0c371}, // MARINA_ROW_FOCUS_17
        {0x61bbfa0a,0xcd1767de}, // MARINA_ROW_FOCUS_18
        {0x768c23ce,0xb63e3a2c}, // MARINA_ROW_FOCUS_19
        {0x0742c1f5,0x6bfc26b1}, // MARINA_ROW_FOCUS_20
        {0x00093382,0x66181ae9}, // MARINA_ROW_FOCUS_21
        {0xf54e1e0c,0x58717f9c}, // MARINA_ROW_FOCUS_22
        {0x3a8c2883,0x40b45022}, // MARINA_ROW_FOCUS_23
        PRIVATE_CHANNEL("MARINA_ROW_FOCUS_24"), PRIVATE_CHANNEL("MARINA_ROW_FOCUS_25"),
        PRIVATE_CHANNEL("MARINA_ROW_FOCUS_26"), PRIVATE_CHANNEL("MARINA_ROW_FOCUS_27"),
        PRIVATE_CHANNEL("MARINA_ROW_FOCUS_28"), PRIVATE_CHANNEL("MARINA_ROW_FOCUS_29"),
        PRIVATE_CHANNEL("MARINA_ROW_FOCUS_30"), PRIVATE_CHANNEL("MARINA_ROW_FOCUS_31"), PRIVATE_CHANNEL("MARINA_ROW_FOCUS_32"),
        PRIVATE_CHANNEL("MARINA_ROW_FOCUS_33"),
    };
    for(size_t i=0;i<std::size(rows);++i) if(event(rows[i][0]) || event(rows[i][1])) return int(i)+1;
    return 0;
}
constexpr Hash channels[][2]={
        {0x9900ed72,0x21eec05e}, // MARINA_LEAVE
        {0x5c98a3f9,0xb0368b4c}, // MARINA_REGISTER
        {0x152a48e5,0xbafbbc35}, // MARINA_NAV
        {0xcda3e842,0x36b907ec}, // MARINA_DETAILS_1
        {0xc07b4df1,0xaf93f98c}, // MARINA_DETAILS_2
        {0x5f600bc0,0x81521d09}, // MARINA_DETAILS_3
        {0x90bbee77,0x340d8281}, // MARINA_DETAILS_4
        {0xb1833005,0x45d3260c}, // MARINA_DETAILS_5
        {0xdaffcf22,0x7dcbb1e6}, // MARINA_REPAIR
        {0x3fb31ce5,0x056300a9}, // MARINA_CABIN
        {0xdb37b637,0x341189a3}, // MARINA_WASH
        {0x217297df,0xbc36038b}, // MARINA_PAINT
        {0x2a39b629,0xb35a3e1a}, // MARINA_SELL
        {0x5a26678a,0x35f8e832}, // MARINA_ON
        {0xb6a9507d,0xeb4b9b32}, // MARINA_OFF
        {0x0b9d3ae7,0x6493f243}, // MARINA_PROP_1
        {0xfaee998a,0xf76f97f8}, // MARINA_PROP_2
        {0xb4788c9f,0x31c30ca2}, // MARINA_PROP_3
        {0xdf1ee1eb,0x551b5352}, // MARINA_PROP_4
        PRIVATE_CHANNEL("MARINA_GEAR_1"), PRIVATE_CHANNEL("MARINA_GEAR_2"),
        PRIVATE_CHANNEL("MARINA_GEAR_3"), PRIVATE_CHANNEL("MARINA_GEAR_4"),
        PRIVATE_CHANNEL("MARINA_GEAR_5"), PRIVATE_CHANNEL("MARINA_GEAR_6"),
        PRIVATE_CHANNEL("MARINA_VARIANT_BACK"), PRIVATE_CHANNEL("MARINA_VARIANT_KEEP"),
        PRIVATE_CHANNEL("MARINA_GEAR_7"), PRIVATE_CHANNEL("MARINA_GEAR_8"),
        PRIVATE_CHANNEL("MARINA_LIVERY"), PRIVATE_CHANNEL("MARINA_CANOPY"),
};
#undef PRIVATE_CHANNEL
int poll() {
    for (size_t i=0; i<std::size(channels); ++i)
        if (event(channels[i][0]) || event(channels[i][1])) return static_cast<int>(i);
    return -1;
}
void end() {
    if (!marina.requestedShop) return;
    marina.requestedShop=false;
    shopApi->end(&marinaClient);
    logLine("Marina shop: requested targeted close.");
}
} // namespace shopTest

bool marinaSupported() {
    constexpr uint64_t ids[] = {
        0xA5AE6BE6FB06821Bull, 0x6B5F7DA74ACAD48Bull, 0x62CFE87AB90C8339ull,
        0x66888BE43399A986ull, 0x5DD527460855D969ull, 0x22EA7656CB8B9604ull,
        0xC59CF2DE75F04B2Full, 0x021F8A118EDEA533ull, 0xE2C0533AD878339Eull,
        0xB2EC30A6FF121772ull, 0xFF799680DE19F1DCull, 0xE224B6D0A7FBE8EFull,
        0x15B993B9A8320786ull, 0x89B028FBEAC52BA8ull, 0x611B6219061182BEull,
        0xE3C5BF3D6B74C6CBull, 0x77262BD6D89991A6ull, 0x9EC7FF3778D6A435ull,
        0x1B6BD1B0CCD7EE98ull, 0x2802AEBAB1981F49ull, 0xE7EF47199C103381ull,
        0x6A8DA5B50C5DE432ull, 0xACD84A9C13C36472ull
    };
    return std::all_of(std::begin(ids), std::end(ids), [](uint64_t id){ return nativeExists(id); });
}

void clearMarinaPrompt() {
    if (marina.prompt && HUD::_UI_PROMPT_IS_VALID(marina.prompt))
        HUD::_UI_PROMPT_DELETE(marina.prompt);
    marina.prompt = 0;
    marina.armed = false;
}

namespace paintShop {void cancel();}
namespace gearShop { void cancel(); }
namespace deckMix { void cancel(); }
void closeInspection() {
    closeSaleChoice();
    deckMix::cancel();
    paintShop::cancel();
    shopPad::dual::close();
    gearShop::cancel();
    feedback::active=false;
    shopTest::end();
    clearMarinaPrompt();
    if (marina.camera && CAM::DOES_CAM_EXIST(marina.camera)) {
        if (CAM::IS_CAM_ACTIVE(marina.camera))
            CAM::RENDER_SCRIPT_CAMS(FALSE, FALSE, 0, TRUE, FALSE, 0);
        CAM::DESTROY_CAM(marina.camera, FALSE);
    }
    marina = {};
}

bool showMarinaPrompt(Hash label) {
    clearMarinaPrompt();
    int id = HUD::_UI_PROMPT_REGISTER_BEGIN();
    if (!id) return false;
    HUD::_UI_PROMPT_SET_CONTROL_ACTION(id, contextAction);
    // Stock prompt builder 48391b87:0x12805 passes the localized text hash.
    vh::invoke<void>(0x62CFE87AB90C8339ull, id, label);
    HUD::_UI_PROMPT_SET_STANDARD_MODE(id, 0);
    HUD::_UI_PROMPT_REGISTER_END(id);
    if (!HUD::_UI_PROMPT_IS_VALID(id)) return false;
    marina.prompt = id;
    HUD::_UI_PROMPT_SET_ENABLED(id, TRUE);
    HUD::_UI_PROMPT_SET_VISIBLE(id, TRUE);
    logLine(label == payLabel ? "Brian's Marina: hoist Pay prompt." : "Brian's Marina: hoist Inspect prompt.");
    return true;
}

void probeAttendant() {
    static bool logged = false;
    if (logged || !nativeExists(0x39FE8C2E5FF208F9ull) || !nativeExists(0x8213FCAC2369AA2Bull)) return;
    // Stock script 08d17348:0x8a994 consumes a full 64-bit model, unlike the SDK declaration.
    auto model = vh::invoke<uint64_t>(0x39FE8C2E5FF208F9ull, attendantId);
    auto outfit = vh::invoke<uint32_t>(0x8213FCAC2369AA2Bull, attendantId);
    char line[160];
    std::snprintf(line, sizeof(line), "Brian's Marina: Brian's attendant ea2163f5 model=%016llx outfit=%08x.",
                  static_cast<unsigned long long>(model), outfit);
    logLine(line);
    logged = true;
}

// Approximate the working waterfront from KY_41 moorings. Keep the KY_39
// jetty outside the northern section. Water and driver checks are separate.
bool inMarina(Vector3 pos) {
    if (!(std::fabs(pos.z-hoist.z) <= 10.f)) return false;
    struct Point { float x, y; };
    constexpr Point edge[] = {{hoist.x,hoist.y},{-2561,-5795},{-2565,-5759},
                              {-2576,-5743},{-2593,-5733}};
    for (size_t i=1; i<std::size(edge); ++i) {
        const auto a=edge[i-1], b=edge[i];
        const float dx=b.x-a.x, dy=b.y-a.y, x=pos.x-a.x, y=pos.y-a.y;
        const float t=std::clamp((x*dx+y*dy)/(dx*dx+dy*dy),0.f,1.f);
        const float reach = i == 1 || x < 0.f ? 24.f : 15.f;
        if ((x-dx*t)*(x-dx*t)+(y-dy*t)*(y-dy*t) <= reach*reach) return true;
    }
    return false;
}

bool atMarina(Ped player, Vehicle boat, Record& next) {
    if (!exists(player) || ENTITY::IS_ENTITY_DEAD(player) || PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player, FALSE) ||
        !exists(boat) || VEHICLE::GET_DRIVER_OF_VEHICLE(boat) != player ||
        ENTITY::IS_ENTITY_DEAD(boat) || !(ENTITY::GET_ENTITY_SPEED(boat) <= maxRegistrationSpeed)) return false;
    next.lastPosition = ENTITY::GET_ENTITY_COORDS(boat, FALSE);
    next.lastPosition._w = 0;
    if (!inMarina(next.lastPosition)) return false;
    next.model = modelOf(boat);
    next.heading = ENTITY::GET_ENTITY_HEADING(boat);
    if (!validRecord(next) || !vh::invoke<bool>(boatNative, next.model)) return false;
    Vector3 probe = next.lastPosition;
    probe.z += 2;
    float water;
    return ENTITY::IS_ENTITY_IN_WATER(boat) ||
           (waterHeight(probe, water) && std::fabs(water - next.lastPosition.z) < 3.0f);
}

void inspectAtMarina(const Record& next, ULONGLONG now) {
    clearMarinaPrompt();
    const auto bounds = readBounds(marina.boat);
    const float radius = validBounds(bounds) ? std::clamp(horizontalRadius(bounds), 3.f, maxDeliveryRadius) : 6.f;
    Vector3 target = next.lastPosition;
    target.z += 0.85f;
    const float angle = (next.heading + 25.f) * degreesToRadians;
    const float range = radius * 2.1f + 2.f;
    // Prefer the broadside facing away from the hoist structure.
    const float side = (target.x-hoist.x)*std::cos(angle) + (target.y-hoist.y)*std::sin(angle) < 0 ? -1.f : 1.f;
    Vector3 eye{target.x + side*range*std::cos(angle), target.y + side*range*std::sin(angle),
                target.z + 2.0f + radius*0.5f};
    marina.angle = angle + (side < 0 ? 3.14159265f : 0.f);
    marina.elevation = eye.z-target.z;
    marina.range = range;
    marina.cameraTick = now;
    marina.preset = next.preset;
    marina.camera = CAM::CREATE_CAMERA(0x019286a9, FALSE);
    if (!marina.camera || !CAM::DOES_CAM_EXIST(marina.camera)) {
        closeInspection();
        return tell("Inspection camera unavailable. No payment sent.");
    }
    CAM::SET_CAM_COORD(marina.camera, eye, FALSE);
    CAM::SET_CAM_FOV(marina.camera, 52.f);
    CAM::POINT_CAM_AT_COORD(marina.camera, target);
    CAM::SET_CAM_ACTIVE(marina.camera, TRUE);
    CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, 500, TRUE, FALSE, 0);
    marina.started = now;
    if (marina.requestedShop) return;
    const auto& spec = *lookup(next.model, next.preset);
    const auto text = std::string("Brian's Marina | ") + spec.name + " | BuckMe " + dollars(spec.price) +
        ". Right stick or arrows to orbit. Pay to register.";
    tell(text.c_str());
}

void orbitInspection(Vector3 target, ULONGLONG now) {
    const float dt = (std::min)(now-marina.cameraTick, ULONGLONG{100}) * .001f;
    marina.cameraTick = now;
    auto axis = [](Hash input, int positive, int negative) {
        float value = PAD::GET_CONTROL_NORMAL(0, input);
        if (!std::isfinite(value) || std::fabs(value) < 0.12f) value = 0.f;
        if (!marina.requestedShop && (GetAsyncKeyState(positive)&0x8000)) value = 1.f;
        if (!marina.requestedShop && (GetAsyncKeyState(negative)&0x8000)) value = -1.f;
        return std::clamp(value,-1.f,1.f);
    };
    marina.angle += axis(0xa987235f, VK_RIGHT, VK_LEFT)*dt*1.65f;
    marina.elevation = std::clamp(marina.elevation + axis(0xd2047988,VK_DOWN,VK_UP)*dt*marina.range*.55f,
                                   1.0f,marina.range*1.12f);
    target.z += .85f;
    Vector3 eye{target.x+marina.range*std::cos(marina.angle),target.y+marina.range*std::sin(marina.angle),
                target.z+marina.elevation};
    CAM::SET_CAM_COORD(marina.camera, eye, FALSE);
    CAM::POINT_CAM_AT_COORD(marina.camera,target);
}

int displayIndex(const Record&);
Vessel* currentBoat() {
    for(auto& v:vessels)
        if(v.record.model==marina.model && v.tracked==marina.boat && v.liveBoatExists()) return &v;
    return nullptr;
}
void syncFleetBindings();
void refreshFleetRows(int selected) {
    using namespace feedback;
    int total=0,rank=0;
    for(int i=0;i<5;++i) {
        const auto state=fleetState(vessels[i]);
        const bool active=state==FleetState::Active;
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(activeHull[i],active);
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(storedHull[i],state==FleetState::Stored);
        if(state!=FleetState::Empty) {
            ++total;
            if(i==selected) rank=total;
        }
    }
    number(fleetIndex,"fleetindex",rank);
    number(fleetCount,"fleetcount",total);
}
void refreshBalances(bool force) {
    using namespace feedback;
    static int64_t lastBank=-1,lastPocket=-1;
    static uint32_t lastWallet=0;
    static bool visible=false;
    const auto wallet=paymentCodeVerified()?activeDockWallet():DockWallet{};
    int64_t b=-1,p=-1;
    if(wallet.object) {
        const auto checking=registrationCash(wallet);
        const auto other=registrationCash(wallet,0x3cc9bcdcu);
        if(checking>=0 && checking<=INT32_MAX && other>=0 && other<=INT32_MAX) b=checking+other;
        p=registrationCash(wallet,pocketPool);
    }
    if(!force && visible && b==lastBank && p==lastPocket && wallet.id==lastWallet) return;
    const bool valid=b>=0 && b<=INT32_MAX && p>=0 && p<=INT32_MAX;
    // Purchases and sales in this shop use BuckMe. Keep the pocket amount visible but inactive.
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(bankEnabled,TRUE);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(pocketEnabled,FALSE);
    visible=valid && number(bank,"banked",int(b)) && number(pocket,"pocket",int(p));
    if(visible && nativeExists(0x7DA68AEDA8F87B28ull)) {
        const int bankField=DATABINDING::DATABINDING_READ_INT(bank);
        const int pocketField=DATABINDING::DATABINDING_READ_INT(pocket);
        if(bankField!=b || pocketField!=p) {
            char mismatch[160];
            std::snprintf(mismatch,sizeof(mismatch),"Marina HUD readback mismatch: fields=%d/%d account=%lld/%lld",bankField,pocketField,b,p);
            logLine(mismatch);
            visible=false;
        }
    }
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(moneyValid,visible);
    if(visible) {
        lastWallet=wallet.id;lastBank=b;lastPocket=p;
        char line[176];
        std::snprintf(line,sizeof(line),"Marina HUD wallet=%08x banked=%lld field=%08x pocket=%lld field=%08x",wallet.id,b,bank,p,pocket);
        logLine(line);
    }
}
// A tab exists only for a boat that has something to change on it.
bool hasBodyworkTab() {return canopy::find(marina.model) && equipment::supported();}
bool hasInteriorTab() {return interior::offered(marina.model) && equipment::supported();}
void refreshAccount() {
    refreshFleetRows(-1);
    using namespace feedback;
    syncFleetBindings();
    for(int i=0;i<5;i++)
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(stored[i],vessels[i].record.model || (!i && !vessels[1].record.model && !vessels[2].record.model && !vessels[3].record.model && !vessels[4].record.model));
    const bool registered=currentBoat()!=nullptr;
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(canopyAvailable,hasBodyworkTab());
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(hasBodywork,hasBodyworkTab());
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(hasInterior,hasInteriorTab());
    for(int i=0;i<4;++i) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(interiorRows[i],interior::partFor(marina.model,i)>=0);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(owned,registered);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(unowned,!registered);
    refreshBalances(true);
}
void showSpec(const Record& r) {
    using namespace feedback;
    const int index=displayIndex(r);
    const int metres=validBounds(r.bounds) ? std::clamp(int(std::round(r.bounds.maximum.y-r.bounds.minimum.y)),1,40) : 0;
    switchTo(length,lengths[metres]);
    const bool valid=number(spec,"specmodel",index) && index!=0;
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(specValid,valid);
}
void survey(ULONGLONG now) {
    marina.deck={};
    marina.scanned=readDeck(marina.boat,marina.deck);
    for(int i=0;i<4;i++) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::absent[i],!(marina.deck.unique()&(1u<<i)));
    marina.nextScan=now+2500;
}
void inspectRepair(const char* phase) {
    const auto boat=marina.boat;
    float body=-1,engine=-1;
    if(exists(boat) && !ENTITY::IS_ENTITY_DEAD(boat) &&
       nativeExists(0x81CC3E91BDEEC47Aull) && nativeExists(0xBC4DDF7E6F240053ull)) {
        body=VEHICLE::GET_VEHICLE_BODY_HEALTH(boat);
        engine=VEHICLE::GET_VEHICLE_ENGINE_HEALTH(boat);
    }
    // 1.0.2.1 returned 1.00 for both after SET_VEHICLE_FIXED on the S23 CCS.
    marina.repaired=body==1.f && engine==1.f;
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::repaired,marina.repaired);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::needsRepair,!marina.repaired);
    char line[176];
    std::snprintf(line,sizeof(line),"Marina repair %s hull=%llx/%llx body=%.2f engine=%.2f full=%d",
        phase,boat.a,boat.b,body,engine,marina.repaired);
    logLine(line);
}
void beginShop(Record next, ULONGLONG now) {
    clearMarinaPrompt();
    uintptr_t queue=0;
    if (!shopApi) return tell("NMVI has not bound the Marina screens. Check vise.log and ViceHook.log.");
    if (!readImage(uiEventQueueRva,&queue,sizeof(queue)) || !queue)
        return tell("Shop unavailable or already in use.");
    for (int i=0; i<16 && shopTest::poll()>=0; ++i) {}
    for (int i=0; i<16 && shopTest::focusRow(); ++i) {}
    identifyBoat(marina.boat,next);
    syncFleetBindings();
    if(!feedback::init(displayIndex(next))) return tell("Marina status fields unavailable. No payment sent.");
    next.bounds=readBounds(marina.boat);
    marina.inspected=next;
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::cashImmediate,TRUE);
    refreshAccount();
    showSpec(next);
    survey(now);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,FALSE);
    inspectRepair("open");
    feedback::show(marina.repaired?Note::Fixed:Note::Repair);
    const int result=shopApi->open(&marinaClient);
    char line[96];
    std::snprintf(line,sizeof(line),"Marina shop: open result=%d",result);
    logLine(line);
    if (result!=0 && result!=1) {
        feedback::active=false;
        return tell("Shop request declined. No payment sent.");
    }
    marina.requestedShop=true;
    marina.nextLink=now+150;
    inspectAtMarina(next,now);
}

void registration(Ped player,Record next) {
    if(marina.row!=3) return;
    if(currentBoat()) return feedback::show(Note::Owned);
    DockWallet wallet{};
    int64_t cash=0;
    if(!checkRegistration(marina.boat,next,wallet,cash)) return;
    const int index=displayIndex(next);
    if(!index || next.preset!=marina.preset || feedback::shownPrice!=feedback::price[index])
        return feedback::show(Note::Blocked);
    auto* slot=availableSlot();
    if(!slot) return feedback::show(Note::Full);
    feedback::show(Note::Wait);
    completeDockRegistration(player,marina.boat,*slot,next,wallet,cash);
    refreshAccount();
    if(slot->record.model) {
        saleBank::queueHudRefresh(wallet);
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,FALSE);
        confirmation("Boat registered at Brian's Marina.");
    }
}
bool fleetOnDiskMatches() {
    Fleet disk{};
    if(readRegistryFile(recordPath,&disk,sizeof(disk))!=LoadResult::Loaded ||
       disk.magic!=Fleet{}.magic || disk.reserved) return false;
    for(size_t i=0;i<vessels.size();++i)
        if(std::memcmp(&disk.records[i],&vessels[i].record,sizeof(Record))) return false;
    return true;
}
void highlight(int row);
#include "SellBoat.inc"
void slotInfo(int i) {
    const auto& v=vessels[i];
    refreshFleetRows(i);
    const auto index=displayIndex(v.record);
    const bool priced=index && feedback::number(feedback::fleetValue,"fleetvalue",int(resale(catalogue[index-1].price)));
    feedback::switchTo(feedback::shownPrice,priced?feedback::sale[index]:0);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,priced);
    if(saleReview) return feedback::show(Note::Pending);
    if(marina.sale.slot==&v) return feedback::show(Note::ConfirmSale);
    if(fleetState(v)==FleetState::Unresolved) return feedback::show(Note::Unavailable);
    if(fleetState(v)==FleetState::Requested) return feedback::show(Note::Unavailable);
    feedback::show(!v.record.model ? Note::Empty : v.tracked==marina.boat ? Note::Here :
                   v.liveBoatExists() ? Note::Tracked : Note::Away);
}
#include "GearShop.h"
#include "GearPicker.h"
#include "DeckPlan.h"
#include "DeckMix.h"
int paintFocus(bool livery=false) {
    static const auto channels=[] {
        std::array<std::array<Hash,2>,32> result{};
        for(int i=0;i<32;++i) {
            auto name=std::string(i<16?"MARINA_CHIP_":"MARINA_LIVERY_FOCUS_")+std::to_string(i%16);
            result[i]={feedback::key(name.c_str()),feedback::key(name.c_str(),true)};
        }
        return result;
    }();
    int found=-1;
    for(int i=0;i<16;++i)
        if(const auto& channel=channels[i+(livery?16:0)]; shopTest::event(channel[0]) || shopTest::event(channel[1])) found=i;
    if(found>=0) {
        char msg[64];
        std::snprintf(msg,sizeof(msg),"Marina native paint focus: %d",found);
        logLine(msg);
    }
    return found;
}
#include "PaintShop.h"
void canopyService(bool change) {
    auto* v=currentBoat();
    if(!v) return feedback::show(Note::NeedBoat);
    const auto* options=canopy::find(v->record.model);
    if(!options || !equipment::supported() || saleReview || !trialSettled(marina.boat))
        return feedback::show(Note::Unavailable);
    auto item=canopy::current(marina.boat);
    if(canopy::index(*options,item)<0) return feedback::show(Note::Unavailable);
    if(change) {
        if(!fleetOnDiskMatches()) return feedback::show(Note::Changed);
        const auto target=canopy::next(*options,canopy::index(*options,item));
        if(!canopy::fit(marina.boat,marina.player,target,true) || !canopy::save(*v,target)) {
            const bool restored=canopy::fit(marina.boat,marina.player,item,true);
            return feedback::show(restored?Note::Failed:Note::GearError);
        }
        item=target;
        char line[112];
        std::snprintf(line,sizeof(line),"Canopy: saved model=%016llx item=%08x",options->model,item);
        logLine(line);
    }
    if(options->model==canopy::s23)
        return feedback::show(item==canopy::canvas?Note::GearCanvas:item?Note::GearHardtop:Note::GearRoof0);
    feedback::show(Note(int(Note::GearRoof0)+canopy::index(*options,item)));
}
int pageFor(int row) {
    if(row==33) return 3;
    if(row==32) return 0;
    if(row>=24) return 1;
    return row<=11 ? 0 : row<=16 ? 2 : 4;
}
void highlight(int row) {
    // 5-11, 17, 18 and 23 belonged to the retired Customization page.
    if(row<1 || row>33 || (row>=5 && row<=11) || row==17 || row==18 || row==23) return;
    if(row!=marina.row && marina.sale.slot) {closeSaleChoice();marina.sale={};}
    marina.page=pageFor(row);
    marina.row=row;
    if(row==33) {
        feedback::switchTo(feedback::currentHeading,feedback::headings[28]);
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,FALSE);
        showSpec(marina.inspected);
        return canopyService(false);
    }
    if(row==32) {
        feedback::switchTo(feedback::currentHeading,feedback::headings[27]);
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,FALSE);
        showSpec(marina.inspected);
        return feedback::show(currentBoat()?Note::PaintLiveryOpen:Note::NeedBoat);
    }
    if(row>=24) {
        feedback::switchTo(feedback::currentHeading,feedback::headings[row-5]);
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,FALSE);
        showSpec(marina.inspected);
        if(row==31) return feedback::show(Note::GearClear);
        if(row==24 || row==28) return feedback::show(Note::GearLayout);
        if(!currentBoat()) return feedback::show(Note::NeedBoat);
        return feedback::show(Note::GearPick);
    }
    if(row>=19) {
        feedback::switchTo(feedback::currentHeading,feedback::headings[row-11]);
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,FALSE);
        showSpec(marina.inspected);
        return feedback::show(currentBoat()?Note::PaintTrimOpen:Note::NeedBoat);
    }
    feedback::switchTo(feedback::currentHeading,feedback::headings[row]);
    const auto* v=currentBoat();
    const int sellIndex=row==4 && v ? displayIndex(v->record) : 0;
    feedback::switchTo(feedback::shownPrice,row==4?feedback::sale[sellIndex]:feedback::price[displayIndex(marina.inspected)]);
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::showPrice,feedback::shownPrice && ((row==3 && !v) || sellIndex));
    showSpec(marina.inspected);
    if(row>=12 && row<=16) return slotInfo(row-12);
    if(row==1) return feedback::show(marina.repaired?Note::Fixed:Note::Repair);
    if(row==4) return feedback::show(saleReview?Note::Pending:soldHulls.matches(marina.boat)?Note::Sold:
        !v?Note::NeedBoat:!sellIndex?Note::SaleBlocked:marina.sale.slot?Note::ConfirmSale:Note::Sell);
    if(row==2) return feedback::show(v?Note::PaintOpen:Note::NeedBoat);
    if(row==3) return feedback::show(v?Note::Owned:!feedback::shownPrice?Note::Unavailable:
                                     availableSlot()?Note::Register:Note::Full);
    if(row==5) return feedback::show(Note::Welcome);
    if(row>=8 && row<=11) {
        auto& d=marina.deck;
        int i=row-8;
        if(!marina.scanned || !visibilityAvailable()) return feedback::show(Note::Unavailable);
        if(!(d.unique()&(1u<<i)) || !exists(d.objects[i])) return feedback::show(Note::NoProp);
        if(!v) return feedback::show(Note::NeedBoat);
        return feedback::show(ENTITY::IS_ENTITY_VISIBLE(d.objects[i]) ? Note::Shown : Note::Hidden);
    }
    if(!v) return feedback::show(Note::NeedBoat);
    if(row==7) return feedback::show(Note::Wash);
    feedback::show(!(v->record.finish&1) ? Note::Light : (v->record.finish&2)?Note::On:Note::Off);
}
void category(ULONGLONG now,int direction) {
    if(now<marina.nextTab) return;
    constexpr int order[]={0,3,4,1,2}; // Services, Bodywork, Interior, Equipment, Stored.
    constexpr int count=int(std::size(order));
    int at=0;
    while(at<count-1 && order[at]!=marina.page) ++at;
    do at=(at+(direction<0?count-1:1))%count;
    while((order[at]==3 && !hasBodyworkTab()) || (order[at]==4 && !hasInteriorTab()));
    const int next=order[at];
    constexpr const char* links[]={"to_marina_services","to_marina_gear","to_marina_fleet",
                                  "to_marina_bodywork","to_marina_interior"};
    if(shopTest::link(links[next])) {
        if(marina.page==1) gearShop::cancel();
        logLine(direction<0?"Marina shop: previous tab":"Marina shop: next tab");
        closeSaleChoice();
        marina.sale={};
        marina.nextTab=now+140;
        marina.row=0;
        marina.page=next;
    } else logLine("Marina: category link declined.");
}
void tickShop(Ped player, const Record& next, ULONGLONG now) {
    if (!marina.linked) {
        if (now-marina.started>6000) {
            closeInspection();
            return tell("Marina page unavailable. See ViceHook.log.");
        }
        if (now<marina.nextLink) return;
        marina.nextLink=now+200;
        if (!shopTest::active()) return;
        if (!shopTest::link()) {
            if (!marina.linkPending) logLine("Marina shop: waiting for private link.");
            marina.linkPending=true;
            return;
        }
        marina.linked=true;
        refreshBalances(true);
        logLine("Marina shop: private route accepted.");
        return;
    }
    if (!shopTest::active()) {
        return closeInspection();
    }
    static ULONGLONG nextBalance=0;
    if(marina.verifyRepair) {
        marina.verifyRepair=false;
        inspectRepair("after");
        if(marina.row==1) feedback::show(marina.repaired?Note::Fixed:Note::RepairIncomplete);
    }
    if(now>=nextBalance) {
        nextBalance=now+400;
        refreshBalances(false);
        if(marina.shopResponsive) DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::cashImmediate,FALSE);
    }
    const unsigned buttons=shopPad::sample();
    const unsigned edges=marina.pad.update(buttons);
    if(marina.exitHold.update((buttons&shopPad::back)!=0,now)) return closeInspection();
    const int choice=shopTest::poll();
    const int focus=shopTest::focusRow();
    if(marina.sale.slot) {
        const int expected=marina.row==4 ? 12 : marina.row-9;
        if((edges&shopPad::back) || choice==0 || choice==25 ||
           now-marina.sale.started>=8000 || !saleChoiceActive()) {
            closeSaleChoice();
            marina.sale={};
            highlight(marina.row);
            marina.nextAction=now+350;
            return;
        } else {
            const bool accept=choice==expected || (edges&shopPad::accept);
            if(!accept && !(buttons&shopPad::accept) &&
               !PAD::IS_CONTROL_PRESSED(0,0xc7b5340a) && !PAD::IS_CONTROL_PRESSED(2,0xc7b5340a) &&
               !PAD::IS_CONTROL_PRESSED(0,0x7fcf6103) && !PAD::IS_CONTROL_PRESSED(2,0x7fcf6103))
                marina.sale.released=true;
            if(!accept || !marina.sale.released || now-marina.sale.started<750) return;
            auto* selected=marina.sale.slot;
            const bool sellingOccupied=selected==currentBoat();
            closeSaleChoice();
            sellBoat(now,selected);
            if(!selected->record.model) {
                if(sellingOccupied) return closeInspection();
                marina.row=0;
                showSpec(marina.inspected);
            }
            marina.nextAction=GetTickCount64()+450;
            return;
        }
    }
    if(paintShop::active()) return paintShop::input(choice,edges,buttons,now);
    if (focus && !marina.picker) {
        char text[64];
        std::snprintf(text,sizeof(text),"Marina shop: focused row %d",focus);
        logLine(text);
        highlight(focus);
    }
    if (focus || choice>=0) marina.shopResponsive=true;
    if (!marina.shopResponsive && now-marina.started>=15000) {
        closeInspection();
        return tell("No marina input detected. Preview closed. See ViceHook.log.");
    }
    if(marina.page==0 && (marina.row==2 || marina.row==32) && now>=marina.pickerQuiet && choice!=0 &&
       (edges&shopPad::accept) && !(buttons&(shopPad::up|shopPad::down|shopPad::left|shopPad::right))) return paintShop::open(now,marina.row==32);
    if(marina.page==4 && marina.row>=19 && marina.row<=22 && now>=marina.pickerQuiet && now>=marina.nextAction && choice!=0 &&
       (edges&shopPad::accept) && !(buttons&(shopPad::up|shopPad::down|shopPad::left|shopPad::right)))
        return paintShop::open(now,false,marina.row-19);

    if(marina.page==3 && marina.row==33 && !marina.picker && !deckMix::active() &&
       !gearShop::busy() && choice!=0 && !(edges&shopPad::back) &&
       (choice==30 || (edges&shopPad::accept)) && !((edges|buttons)&(shopPad::up|shopPad::down|shopPad::left|shopPad::right))) {
        if(now>=marina.nextAction && now>=marina.pickerQuiet) {
            canopyService(true);
            marina.nextAction=GetTickCount64()+400;
        }
        return;
    }
    if(deckMix::route(choice,edges,buttons,now)) return;
    if(marina.page==2 && choice==0) return closeInspection();
    if(choice==0 || choice==25 || (edges&shopPad::back)) return;
    const auto tab=edges&(shopPad::previous|shopPad::following);
    if(tab==shopPad::previous || tab==shopPad::following)
        return category(now,tab==shopPad::previous?-1:1);
    if(choice==2) return; // NavigatePage carries no direction.
    if (choice<0) return;
    char line[100];
    std::snprintf(line,sizeof(line),"Marina shop: private action %d",choice);
    logLine(line);
    if(now<marina.nextAction || !marina.row) return;
    marina.nextAction=now+350;
    if(gearShop::busy()) return feedback::show(Note::Changed);
    if(choice==1 && marina.row==3) return registration(player,next);
    if(choice==8 && marina.row==1) {
        inspectRepair("before");
        if(marina.repaired) return feedback::show(Note::Fixed);
        if(!nativeExists(0x562E51A9867EED7Dull)) return feedback::show(Note::Unavailable);
        VEHICLE::SET_VEHICLE_FIXED(marina.boat);
        marina.verifyRepair=true;
        return;
    }
    constexpr int rowByAction[]={0,3,0,12,13,14,15,16,1,6,7,2,4,17,18,8,9,10,11};
    if(choice>=int(std::size(rowByAction))) return;
    if(marina.row!=rowByAction[choice]) return;
    if(choice>=3 && choice<=7) {
        auto& selected=vessels[choice-3];
        if(!selected.record.model) return feedback::show(Note::Empty);
        return sellBoat(now,&selected);
    }
    if(choice==12) return sellBoat(now);
}

// Poll only near the waterfront. While inspecting, the mod's camera intentionally replaces gameplay.
void updateMarina(ULONGLONG now, bool interrupted) {
    static ULONGLONG nextProbe = 0;
    if (!marina.model && now < nextProbe) return;
    nextProbe = now + 350;
    if (interrupted || !freeRoamScene() || (!marina.camera && !CAM::IS_GAMEPLAY_CAM_RENDERING()) ||
        (marina.camera && (now - marina.started >= (marina.requestedShop ? 300000u : 30000u) || !CAM::DOES_CAM_EXIST(marina.camera) ||
         !CAM::IS_CAM_ACTIVE(marina.camera) || (!marina.requestedShop && PAD::IS_CONTROL_JUST_PRESSED(2, cancelAction))))) {
        closeInspection();
        return;
    }
    Ped player = PLAYER::PLAYER_PED_ID();
    if (!exists(player) || distanceSquared(ENTITY::GET_ENTITY_COORDS(player, FALSE), hoist) > 135.f*135.f) {
        closeInspection();
        return;
    }
    probeAttendant();
    Vehicle boat = PED::GET_VEHICLE_PED_IS_USING(player, FALSE);
    Record next{};
    if (!atMarina(player, boat, next) || (marina.model &&
        (player != marina.player || boat != marina.boat || next.model != marina.model))) {
        closeInspection();
        return;
    }
    if (marina.requestedShop) {
        orbitInspection(next.lastPosition,now);
        return tickShop(player,next,now);
    }
    if (!shopTest::enabled) {
        for (const auto& v : vessels)
            if (v.record.model == next.model && v.tracked == boat) return closeInspection();
    }
    if (marina.camera) orbitInspection(next.lastPosition,now);
    if (!marina.model) {
        marina.player = player;
        marina.boat = boat;
        marina.model = next.model;
    }
    if (!marina.prompt) {
        if (marina.camera && now - marina.started < 900) return;
        if (!showMarinaPrompt(marina.camera ? payLabel : inspectLabel)) {
            closeInspection();
            nextProbe = now + 5000;
            tell("Marina prompt unavailable. No payment sent.");
        }
        return;
    }
    if (!HUD::_UI_PROMPT_IS_VALID(marina.prompt)) return closeInspection();
    if (!marina.armed) {
        if (!HUD::_UI_PROMPT_IS_PRESSED(marina.prompt) && !PAD::IS_CONTROL_PRESSED(0, contextAction))
            marina.armed = true;
        return;
    }
    if (!HUD::_UI_PROMPT_IS_JUST_PRESSED(marina.prompt)) return;
    if (shopTest::enabled) return beginShop(next,now);
    const bool paying = marina.camera != 0;
    const auto quotedWallet = marina.wallet;
    const auto quotedPreset = marina.preset;
    if (paying) closeInspection();
    else marina.armed = false;
    DockWallet wallet{};
    int64_t cash = 0;
    if (!checkRegistration(boat, next, wallet, cash)) return;
    if (!paying) {
        marina.wallet = wallet;
        return inspectAtMarina(next, now);
    }
    if (quotedPreset != next.preset || wallet.id != quotedWallet.id || wallet.object != quotedWallet.object)
        return tell("Wallet changed. Start another inspection.");
    next.bounds = readBounds(boat);
    if (auto* slot = availableSlot()) {
        completeDockRegistration(player, boat, *slot, next, wallet, cash);
        if(slot->record.model) saleBank::queueHudRefresh(wallet);
    }
}


void inspectDockmaster(Ped player) {
    if (!dockConfigured || !dockmasterPlaced || !exists(dockmaster) || ENTITY::IS_ENTITY_DEAD(dockmaster) ||
        !PED::IS_PED_ON_FOOT(player) ||
        distanceSquared(ENTITY::GET_ENTITY_COORDS(player, FALSE), dockSite.position) >
            dockInteractionRange * dockInteractionRange) {
        dockQuote = {};
        return tell("Approach the dockmaster on foot.");
    }
    const Vehicle boat = PLAYER::GET_PLAYERS_LAST_VEHICLE();
    if (!exists(boat) || ENTITY::IS_ENTITY_DEAD(boat) ||
        !(ENTITY::GET_ENTITY_SPEED(boat) <= maxRegistrationSpeed) ||
        VEHICLE::GET_DRIVER_OF_VEHICLE(boat).valid()) {
        dockQuote = {};
        return tell("Stop the boat at the dock, get out, and speak to the dockmaster.");
    }
    Record next{};
    next.model = modelOf(boat);
    next.lastPosition = ENTITY::GET_ENTITY_COORDS(boat, FALSE);
    next.lastPosition._w = 0;
    next.heading = ENTITY::GET_ENTITY_HEADING(boat);
    float water = 0.0f;
    Vector3 probe = next.lastPosition;
    probe.z += 2.0f;
    if (!validRecord(next) || !vh::invoke<bool>(boatNative, next.model) ||
        distanceSquared(next.lastPosition, dockSite.position) > dockBoatRange * dockBoatRange ||
        !(ENTITY::IS_ENTITY_IN_WATER(boat) ||
          (waterHeight(probe, water) && std::fabs(water - next.lastPosition.z) < 3.0f))) {
        dockQuote = {};
        return tell("Bring the boat you last drove alongside this dock.");
    }
    DockWallet wallet{};
    int64_t cash = 0;
    if (!checkRegistration(boat, next, wallet, cash)) return;
    Vessel& slot = *availableSlot();
    const auto now = GetTickCount64();
    if (dockQuote.player != player || dockQuote.boat != boat || dockQuote.model != next.model ||
        dockQuote.wallet != wallet.id || dockQuote.preset != next.preset || now >= dockQuote.expires) {
        dockQuote = {player, boat, next.model, wallet.id, now + 12000, next.preset};
        const auto& spec = *lookup(next.model, next.preset);
        char message[180];
        std::snprintf(message, sizeof(message), "Register %s for %s from BuckMe. Press Ctrl+Shift+E again to pay.",
                      spec.name, dollars(spec.price).c_str());
        return tell(message);
    }
    dockQuote = {};
    next.bounds = readBounds(boat);
    completeDockRegistration(player, boat, slot, next, wallet, cash);
}
Clearance checkWaterSpace(Vector3 position, float heading, const Bounds& hull, Ped player) {
    constexpr int collisionMask = 31;  // World, vehicles, pedestrians, ragdolls, and objects.
    constexpr float padding = 0.5f;
    const float angle = heading * degreesToRadians;
    const auto lo = hull.minimum, hi = hull.maximum;
    const float x = (lo.x + hi.x) * 0.5f, y = (lo.y + hi.y) * 0.5f;
    const Vector3 center{
        position.x + x * std::cos(angle) - y * std::sin(angle),
        position.y + x * std::sin(angle) + y * std::cos(angle),
        position.z + (lo.z + hi.z) * 0.5f,
    };
    const Vector3 size{hi.x - lo.x + padding, hi.y - lo.y + padding, hi.z - lo.z + padding};
    const Vector3 rotation{0, 0, heading};
    const int query = SHAPETEST::START_SHAPE_TEST_BOX(center, size, rotation, 2, collisionMask, {}, 4);
    if (query <= 0) return Clearance::Unavailable;
    const auto deadline = GetTickCount64() + 800;
    do {
        int hit = -1;
        alignas(16) Vector3 point{}, normal{};
        alignas(16) Entity obstacle{};
        const Hash state = SHAPETEST::GET_SHAPE_TEST_RESULT(query, reinterpret_cast<Any>(&hit),
            reinterpret_cast<Any>(&point), reinterpret_cast<Any>(&normal), reinterpret_cast<Any>(&obstacle), FALSE);
        if (state == 2 && hit == 1) {
            char message[150];
            std::snprintf(message, sizeof(message), "Brian's Marina: delivery collision hit entity=%d at (%.2f, %.2f, %.2f).",
                          obstacle.valid(), point.x, point.y, point.z);
            logLine(message);
            return Clearance::Blocked;
        }
        if (state == 2 && hit == 0 && gameplayReady() && PLAYER::PLAYER_PED_ID() == player) {
            return Clearance::Clear;
        }
        if (state != 1) return Clearance::Unavailable;
        WAIT(0);
    } while (GetTickCount64() < deadline);
    return Clearance::Unavailable;
}

bool Vessel::matchingVehicleNear(Vector3 position, float radius) const {
    // This exact-build filter includes both road vehicles and the watercraft types.
    constexpr int vehicleSearchFlags = 0x7001;
    return exists(vh::invoke<Vehicle>(0xC9BAE7E4AD0BA2FCull, position, radius, record.model, vehicleSearchFlags));
}

bool Vessel::matchingRecentVehicle() const {
    for (Vehicle candidate : {PLAYER::GET_PLAYERS_LAST_VEHICLE(), PLAYER::VI_GET_PLAYERS_LAST_VEHICLE_B()}) {
        if (exists(candidate) && modelOf(candidate) == record.model && !ENTITY::IS_ENTITY_DEAD(candidate)) return true;
    }
    return false;
}

void Vessel::trackBoat(Ped player) {
    if(saleReview) return;
    if (!record.model || record.status == Status::DeliveryPending || record.status == Status::LegacyAway) return;
    const auto now = GetTickCount64();
    if (now < retryStatusAt) return;
    if (knownBoatExists()) {
        if(refitRetries && liveBoatExists()) {
            --refitRetries;
            if(restoreDeck(tracked,record)) refitRetries=0;
            else if(!refitRetries) logLine("Marina: saved deck objects missing or ambiguous.");
        }
        clearSince = 0;
        Record next = record;
        next.lastPosition = ENTITY::GET_ENTITY_COORDS(tracked, FALSE);
        next.lastPosition._w = 0;
        next.heading = ENTITY::GET_ENTITY_HEADING(tracked);
        next.status = ENTITY::IS_ENTITY_DEAD(tracked) ? Status::Missing : Status::LastSeen;
        if (next.status == record.status && distanceSquared(next.lastPosition, record.lastPosition) < 4.0f &&
            std::fabs(std::remainder(next.heading - record.heading, 360.0f)) < 15.0f) return;
        if (!commit(next)) tell("Could not save the boat's latest location.");
        retryStatusAt = now + 1800;
        return;
    }
    if (record.status != Status::LastSeen ||
        distanceSquared(ENTITY::GET_ENTITY_COORDS(player, FALSE), record.lastPosition) > observationRange * observationRange ||
        !ENTITY::HAS_COLLISION_LOADED_AROUND_POSITION(record.lastPosition) ||
        matchingRecentVehicle() || matchingVehicleNear(record.lastPosition, observationRange)) {
        clearSince = 0;
        return;
    }
    if (!clearSince) clearSince = now;
    if (now - clearSince >= 3000) {
        if (changeStatus(Status::Missing)) logRecord("no matching boat observed near its last position");
        clearSince = 0;
    }
}

Bounds Vessel::deliveryBounds() const {
    Bounds modelBounds;
    vh::invoke<void>(dimensionsNative, record.model, &modelBounds.minimum, &modelBounds.maximum);
    const bool savedValid = validBounds(record.bounds), modelValid = validBounds(modelBounds);
    Bounds envelope = savedValid ? record.bounds : modelBounds;
    if (savedValid && modelValid) {
        envelope.minimum.x = (std::min)(envelope.minimum.x, modelBounds.minimum.x);
        envelope.minimum.y = (std::min)(envelope.minimum.y, modelBounds.minimum.y);
        envelope.minimum.z = (std::min)(envelope.minimum.z, modelBounds.minimum.z);
        envelope.maximum.x = (std::max)(envelope.maximum.x, modelBounds.maximum.x);
        envelope.maximum.y = (std::max)(envelope.maximum.y, modelBounds.maximum.y);
        envelope.maximum.z = (std::max)(envelope.maximum.z, modelBounds.maximum.z);
    }
    return envelope;
}

struct DeliveryPoint {
    Vector3 position{};
    float heading = 0;
};

bool deliveryStillSafe(Ped player, Vector3 origin) {
    return gameplayReady() && PLAYER::PLAYER_PED_ID() == player && exists(player) &&
           !ENTITY::IS_ENTITY_DEAD(player) && !PED::IS_PED_IN_ANY_VEHICLE(player, TRUE, TRUE, TRUE) &&
           distanceSquared(ENTITY::GET_ENTITY_COORDS(player, FALSE), origin) < 16.0f;
}

bool waterUnderHull(Vector3 center, float heading, const Bounds& hull, float surface) {
    const float angle = heading * degreesToRadians;
    const float cosine = std::cos(angle), sine = std::sin(angle);
    // Check intermediate points along long hulls as well as the corners.
    const auto span = hull.maximum.y-hull.minimum.y;
    const auto beam = hull.maximum.x-hull.minimum.x;
    const int nx = static_cast<int>(std::ceil(beam/12.f));
    const int ny = static_cast<int>(std::ceil(span/12.f));
    for (int i=0; i<=nx; ++i) {
        const float x = hull.minimum.x + beam*i/nx;
        for (int k=0; k<=ny; ++k) {
            const float y = hull.minimum.y + span*k/ny;
            float cornerWater;
            const Vector3 probe{center.x + x * cosine - y * sine, center.y + x * sine + y * cosine, surface + 2.0f};
            if (!waterHeight(probe, cornerWater) || std::fabs(cornerWater - surface) > 0.6f) return false;
        }
    }
    return true;
}

bool findDeliveryPoint(Ped player, Vector3 origin, const Bounds& hull, DeliveryPoint& out) {
    constexpr int directions = 12;
    const float closest = (std::max)(14.0f, horizontalRadius(hull) + 6.0f);
    int checked = 0;
    for (float radius : {closest, closest + 10.0f, closest + 22.0f, closest + 36.0f}) {
        for (int i = 0; i < directions; ++i) {
            const float heading = i * (360.0f / directions);
            const float angle = heading * degreesToRadians;
            Vector3 position{origin.x + radius * std::cos(angle), origin.y + radius * std::sin(angle), origin.z + 8.0f};
            float surface;
            if (!waterHeight(position, surface) || std::fabs(surface - origin.z) > 6.0f) continue;
            position.z = surface + 0.25f;
            if (!ENTITY::HAS_COLLISION_LOADED_AROUND_POSITION(position) || !waterUnderHull(position, heading, hull, surface)) continue;
            if (!deliveryStillSafe(player, origin) || ++checked > 6) return false;
            if (checkWaterSpace(position, heading, hull, player) == Clearance::Clear) {
                out = {position, heading};
                return true;
            }
        }
    }
    return false;
}

#include "BerthTrial.h"

bool Vessel::canReplaceLiveBoat() const {
    return knownBoatExists() && !exists(VEHICLE::GET_DRIVER_OF_VEHICLE(tracked)) &&
           VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(tracked) == 0 &&
           !ENTITY::IS_ENTITY_ATTACHED(tracked) && ENTITY::GET_ENTITY_SPEED(tracked) <= maxRegistrationSpeed &&
           (managesHull(tracked) || !ENTITY::IS_ENTITY_A_MISSION_ENTITY(tracked));
}

#include "Delivery.inc"

void Vessel::unregisterBoat() {
    if(saleReview) return tell("Sale pending review. Check ViceHook.log.");
    if (!record.model) return tell("No boat is registered.");
    const auto now = GetTickCount64();
    const size_t index = static_cast<size_t>(this - vessels.data());
    if (now >= unregisterUntil || index != unregisterSlot) {
        unregisterSlot = index;
        unregisterUntil = now + 5000;
        const auto* spec = lookup(record.model, record.preset);
        const auto msg = "Slot " + std::to_string(index+1) + " | " + (spec ? spec->name : "Boat") +
            ". Press Ctrl+Shift+U again within five seconds to unregister.";
        return tell(msg.c_str());
    }
    unregisterUntil = 0;
    if (!commit({})) {
        return tell("Could not remove the registry record.");
    }
    clearRegistration();
    phoneCallUntil = 0;
    tell("Boat unregistered.");
}

#include "GearTrace.h"
#include "AppearanceTrace.h"
#include "DeckAttachments.h"
#include "CargoTrial.h"

Vessel* gearShop::owner(Vehicle boat,uint64_t model) {
    for(auto& v:vessels)
        if(v.record.model==model && v.tracked==boat && v.liveBoatExists()) return &v;
    return nullptr;
}

void gearShop::resetTrial(Vehicle boat) {
    if(cargo::trial.boat==boat) cargo::trial={};
    deckAttachments::sweep={};
}

bool trialSettled(Vehicle boat) {
    const auto& t=cargo::trial;
    if(!t.original || t.boat!=boat) return true;
    return !t.checkAt && t.actor==PLAYER::PLAYER_PED_ID() && exists(boat) &&
           t.model==modelOf(boat) && cargo::current(boat)==t.expected;
}

void saveCurrentEquipment(Ped player) {
    Vehicle boat=PED::GET_VEHICLE_PED_IS_USING(player,FALSE);
    if(saleReview || !exists(boat) || VEHICLE::GET_DRIVER_OF_VEHICLE(boat)!=player ||
       !(ENTITY::GET_ENTITY_SPEED(boat)<=maxRegistrationSpeed) || marina.camera || marina.requestedShop ||
       PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player,FALSE))
        return tell("Stop at the helm of your registered boat in free roam.");
    for(auto& v:vessels) {
        if(v.tracked!=boat || !v.liveBoatExists() || v.record.status!=Status::LastSeen) continue;
        bool testing=cargo::trial.original && cargo::trial.boat==boat;
        if(!trialSettled(boat))
            return tell("Wait for the Cargo check before saving.");
        Record next=v.record;
        if(!equipment::capture(boat,next.model,next.gear) || !next.gear.recorded())
            return tell("No verified equipment slots. Previous setup retained.");
        paint::capture(boat,next.paint);
        if(!v.commit(next)) return tell("Could not save equipment. Previous setup retained.");
        if(testing) cargo::trial={};
        return tell("Equipment and available paint saved for delivery.");
    }
    tell("Save equipment on the exact boat registered or delivered this session.");
}

void keyboard(DWORD key, WORD, BYTE, BOOL, BOOL alt, BOOL held, BOOL released) {
    if (released || held || alt || !(GetAsyncKeyState(VK_CONTROL) & 0x8000) ||
        !(GetAsyncKeyState(VK_SHIFT) & 0x8000)) return;
    switch (key) {
        case '0': action = Action::RestoreCargo; break;
        case '1': action = Action::Rods; break;
        case '2': action = Action::Diving; break;
        case '3': action = Action::Swimwear; break;
        case '4': action = Action::CombinedCargo; break;
        case 'P': action = Action::SaveEquipment; break;
        case 'L': action = Action::InspectAppearance; break;
        case '7': action = Action::TrialBerth; break;
        case '8': action = Action::RemoveTrial; break;
        case 'M': action = Action::ToggleShop; break;
        case 'K': action = Action::Capture; break;
        case 'J': action = Action::ScanProps; break;
        case 'R': action = Action::Call; break;
        case 'U': action = Action::Unregister; break;
    }
}

// Stock 11fd0000/1000/5000/6000 publish to CELLPHONE. Observe just those
// action hashes, without consuming the game's queue or logging message data.
void observeVehiclePhone(ULONGLONG now) {
    static ULONGLONG next=0,lastAction=0;
    static Hash last=0;
    static bool observing=false;
    if(now<next) return;
    const auto player=PLAYER::PLAYER_PED_ID();
    if(!exists(player) || !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player,FALSE)) {
        if(observing && lastAction) {
            char line[128];
            std::snprintf(line,sizeof(line),"Marina phone trace: task ended %llu ms after last card/action.",now-lastAction);
            logLine(line);
        }
        observing=false;
        lastAction=last=0;
        next=now+250;
        return;
    }
    observing=true;
    uintptr_t queue=0;
    if(!readImage(uiEventQueueRva,&queue,sizeof(queue)) || !queue) return;
    alignas(16) std::array<uint32_t,8> data{};
    if(!UIEVENTS::EVENTS_UI_PEEK_MESSAGE(0xc44a10d7,reinterpret_cast<Any>(data.data()))) {
        last=0;
        return;
    }
    for(auto value:data) {
        const char* name=nullptr;
        switch(value) {
        case 0x60aae281: case 0x2550b557: name="vehicle card";break;
        case 0x5becf933: case 0x07d79629: name="service card";break;
        case 0x6202c44b: case 0xabf982c7: name="premium service";break;
        case 0x84bda079: case 0xaf0b18d6: name="action selected";break;
        default:continue;
        }
        if(last!=value) {
            char line[128];
            std::snprintf(line,sizeof(line),"Marina phone trace: %s owner=%08x",name,driverModifier(player));
            logLine(line);
            lastAction=now;
            last=value;
        }
        break;
    }
}

// NMVI dispatches the private screen channels on the same ViceHook thread.
// Defer delivery to our normal gameplay tick after the player closes the phone.
// Phone positions are dense and ordered by section. Shop channels stay slot-based.
struct PhoneRow {
    size_t slot=maxVessels;
    uint64_t model=0;
    bool active=false;
};
PhoneRow phoneRows[maxVessels];
uint64_t detailModel=0;
size_t detailSlot=maxVessels;
bool detailActive=false;
ULONGLONG dismissAt=0;
bool marinaHome() {
    // Same verified host link as NMVI PhoneRuntime. Only this private state maps this Back link.
    constexpr uintptr_t linkRva=0x44d0a50;
    constexpr uint8_t expected[]={0x56,0x57,0x53,0x48,0x83,0xec,0x40,0x89,0xd6,0x89,0xcf,0xe8};
    uint8_t bytes[sizeof(expected)]{};
    if(!readImage(linkRva,bytes,sizeof(bytes)) || std::memcmp(expected,bytes,sizeof(bytes)))
        return false;
    auto link=reinterpret_cast<bool(*)(Hash,Hash)>(reinterpret_cast<uintptr_t>(getGameBase())+linkRva);
    const bool accepted=link(feedback::key("cellphone"),feedback::key("to_settings_main"));
    logLine(accepted?"Marina phone: Back to home accepted.":"Marina phone: Back to home declined.");
    return accepted;
}
void openBoatList() {
    dismissAt=0;
    detailSlot=maxVessels;
    syncFleetBindings();
}
void chooseSlot(unsigned row) {
    if(row==7) {
        if(detailSlot<maxVessels) {
            logLine("Marina phone: detail Back to list.");
            return openBoatList();
        }
        marinaHome();
        return;
    }
    if(delivering || phoneCallUntil || pendingSlot!=maxVessels) return;
    if(row>=1 && row<=maxVessels && detailSlot==maxVessels) {
        const auto entry=phoneRows[row-1];
        if(entry.slot>=maxVessels) return;
        const auto& vessel=vessels[entry.slot];
        if(vessel.record.model!=entry.model || vessel.returning ||
           fleetState(vessel)!=(entry.active?FleetState::Active:FleetState::Stored)) return openBoatList();
        detailSlot=entry.slot;
        detailModel=entry.model;
        detailActive=entry.active;
        logRequest(detailActive?"detail return":"detail request",vessel.ownerModifier,detailSlot);
        return syncFleetBindings();
    }
    if(row!=6 || detailSlot>=maxVessels) return;
    auto& target=vessels[detailSlot];
    if(target.record.model!=detailModel || target.returning ||
       fleetState(target)!=(detailActive?FleetState::Active:FleetState::Stored)) return openBoatList();
    if(detailActive) {
        const auto owner=driverModifier(PLAYER::PLAYER_PED_ID());
        if(!owner || (target.ownerModifier && target.ownerModifier!=owner))
            return deliveryNotice("The other character is using this boat.");
        if(!target.canReplaceLiveBoat()) return deliveryNotice("Leave the boat and wait for it to stop.");
        target.notifyStorage=true;
        target.returning=true;
        target.removeMarker();
        target.finishReturn();
    } else pendingSlot=detailSlot;
    openBoatList();
}
const NMVI_Phone vesselPhone{sizeof(NMVI_Phone),NMVI_ABI_VERSION,"personal_vessel",
    "Brian's Marina","MARINA_SLOT_",7,openBoatList,chooseSlot};

int displayIndex(const Record& r) {
    const auto* spec = lookup(r.model,r.preset);
    return spec ? static_cast<int>(spec-catalogue)+1 : 0;
}

void syncFleetBindings() {
    static const bool supported = nativeExists(0x8717141B28246B54ull) &&
        nativeExists(0x0BCAF521D9806AD8ull) && nativeExists(0xC8994726CCA3C094ull);
    if (!supported) return;
    static bool bankLogged = false;
    if (!bankLogged && paymentCodeVerified()) {
        const auto wallet = activeDockWallet();
        if (wallet.object) {
            logCash("opening balances", wallet, registrationCash(wallet));
            auditLastSale(wallet);
            bankLogged = true;
        }
    }
    auto& root=feedback::root;
    static Hash fields[maxVessels]{};
    static int shown[maxVessels]{};
    constexpr Hash keys[] = {0x3e70659c,0xd8c19a3c,0x22e3ae83,0x2d9cc3f5,0xacef429c};
    if (!root) {
        root = DATABINDING::_DATABINDING_ADD_DATA_CONTAINER_FROM_PATH_BY_HASH(0,0x30eedf32);
        if (root == UINT32_MAX) root=0;
        if (!root) return;
    }
    auto publish=[](Hash& field,const std::string& name,bool value) {
        if(!field) {
            field=DATABINDING::_DATABINDING_ADD_DATA_BOOL_BY_HASH(feedback::root,feedback::key(name.c_str()),value);
            if(field==UINT32_MAX) field=0;
        } else DATABINDING::_DATABINDING_WRITE_DATA_BOOL(field,value);
    };
    static Hash list{},detail{},request{},store{},title{},listFocus{},actionFocus{};
    if(detailSlot<maxVessels && (vessels[detailSlot].record.model!=detailModel || vessels[detailSlot].returning ||
       fleetState(vessels[detailSlot])!=(detailActive?FleetState::Active:FleetState::Stored))) detailSlot=maxVessels;
    const bool managing=detailSlot<maxVessels;
    publish(list,"phonelist",!managing);
    publish(detail,"phonedetail",managing);
    publish(request,"phonerequest",managing && !detailActive);
    publish(store,"phonereturn",managing && detailActive);
    feedback::number(title,"phonetitle",managing?displayIndex(vessels[detailSlot].record):0);
    static Hash personalHeader{},headers[maxVessels]{},names[maxVessels]{},visible[maxVessels]{},
        activeIcon[maxVessels]{},storedIcon[maxVessels]{},ownedIcon[maxVessels]{},overlay[maxVessels]{};
    size_t count=0,activeCount=0;
    FleetState states[maxVessels];
    for(size_t i=0;i<maxVessels;++i) states[i]=fleetState(vessels[i]);
    for(auto state:{FleetState::Active,FleetState::Stored}) {
        for(size_t i=0;i<maxVessels;++i) {
            const auto& v=vessels[i];
            const bool pending=state==FleetState::Stored && states[i]==FleetState::Requested;
            if((states[i]!=state && !pending) || v.returning || !displayIndex(v.record)) continue;
            phoneRows[count++]={i,v.record.model,state==FleetState::Active};
        }
        if(state==FleetState::Active) activeCount=count;
    }
    publish(personalHeader,"phonepersonal",activeCount!=0);
    for(size_t i=0;i<maxVessels;++i) {
        if(i>=count) phoneRows[i]={};
        const auto entry=phoneRows[i];
        const auto suffix=std::to_string(i+1);
        const auto owner=entry.active?vessels[entry.slot].ownerModifier:0;
        feedback::number(names[i],("phonename"+suffix).c_str(),
            i<count?displayIndex(vessels[entry.slot].record):0);
        publish(headers[i],"phoneheader"+suffix,i==activeCount && i<count);
        publish(activeIcon[i],"phoneactive"+suffix,entry.active);
        publish(storedIcon[i],"phonestored"+suffix,!entry.active && i<count);
        // 17ca1d94:1a34dd/1a34f8 and blip_data 1c2b9000, component 15dc3aaf.
        const Hash txn=owner==jasonPersonalModifier?0xd1f6831au:owner==luciaPersonalModifier?0x8f027d27u:0u;
        feedback::number(overlay[i],("phoneoverlay"+suffix).c_str(),static_cast<int>(txn));
        publish(ownedIcon[i],"phoneowned"+suffix,txn!=0);
        publish(visible[i],"phonerow"+suffix,!managing && i<count);
        int index=displayIndex(vessels[i].record);
        if (!fields[i]) {
            fields[i] = DATABINDING::_DATABINDING_ADD_DATA_INT_BY_HASH(root,keys[i],index);
            if (fields[i] == UINT32_MAX) fields[i]=0;
            if (!fields[i]) continue;
        } else if (shown[i] != index) {
            DATABINDING::_DATABINDING_WRITE_DATA_INT(fields[i],index);
        } else continue;
        shown[i]=index;
        char line[138];
        std::snprintf(line,sizeof(line),"Marina: slot %u field=%08x index=%d %s",
            static_cast<unsigned>(i+1),fields[i],index,index ? catalogue[index-1].name : "Empty");
        logLine(line);
    }
    // Only request focus on a page or membership change, never on every refresh.
    static unsigned lastLayout=~0u;
    unsigned layout=managing?1u:0u;
    for(const auto& row:phoneRows) layout=layout*8+unsigned(row.slot);
    if(layout!=lastLayout || !listFocus || !actionFocus) {
        feedback::number(listFocus,"phonelistfocus",!managing && count?0:-1);
        feedback::number(actionFocus,"phoneactionfocus",managing?0:-1);
        lastLayout=layout;
    }
}

bool supportVerified() {
    const uint32_t hook = getHookVersion(), build = getGameVersion();
    char compatibility[160];
    std::snprintf(compatibility, sizeof(compatibility),
                  "Brian's Marina: ViceHook=%u.%u.%u build=%u (needs ViceHook 0.3.2 or newer, build %u).",
                  hook >> 16, (hook >> 8) & 0xff, hook & 0xff, build, gameBuild);
    logLine(compatibility);
    if (build != gameBuild || hook < minHookVersion) return false;
    constexpr std::array<uint8_t, 7> expected = {0x88, 0x0d, 0xd2, 0x26, 0xa6, 0x05, 0xc3};
    std::array<uint8_t, expected.size()> bytes{};
    if (!readImage(missionSetterRva, bytes.data(), bytes.size()) || bytes != expected) {
        logLine("Brian's Marina: mission setter bytes differ from the supported build.");
        return false;
    }
    constexpr uint64_t natives[] = {
        modelNative, boatNative, dimensionsNative, 0xAD6886E212DF34E0ull, 0x0430B50DC8065BD9ull, 0xB7CB1BED799F158Eull,
        0xD1F0E9882BD42914ull, entityBoundsNative, 0xBF7F4C4E327D05E8ull, 0xB8555AB50D3C3625ull,
        0x09692FFDAAB262ACull, 0xE5D157829F6B52FEull, 0x9C8175D8D69C4A3Eull, 0xB24B442EEC7E6F09ull,
        0x18AFB44582A4E077ull, 0x53BB98DC221A3EDAull, 0x5ACC207E04945AEFull, 0x6C660BB25792A0F9ull,
        0x91D0AAF83DCF226Aull, 0xF4F4E615D069188Dull, 0x4696A1E656B0C1F5ull, 0xE2DA35F466854298ull, 0xEC63BA54940423B9ull,
        0x5D9D3FC0230C96F5ull, 0xC9BAE7E4AD0BA2FCull, 0x3BBFE2E701B99E9Dull, 0xAEF704E212175383ull,
        0x6471F11FF69D8A77ull, 0x2591839EDC08B3D0ull, 0xF812ADA38B08B2CDull, 0x40E921D099D2C9B5ull, 0xC2873E904FA62842ull,
        0x8832864DA60C0E9Aull, 0x40A63F48119529C5ull, 0x73B58F071DF56F62ull, 0x1DC2B631B0098B0Aull,
        0x0D8086C86FDC8EFCull, 0x0B7137C67175DC96ull, 0x7D0DA88AD501AD08ull,
    };
    for (uint64_t id : natives) {
        if (nativeExists(id)) continue;
        char line[100];
        std::snprintf(line, sizeof(line), "Brian's Marina: missing native %016llx.",
                      static_cast<unsigned long long>(id));
        logLine(line);
        return false;
    }
    return true;
}

void run() {
    if (!supportVerified()) {
        tell("Unsupported game or ViceHook build. See ViceHook.log.");
        return;
    }
    // ViceHook cannot remove our blip from DllMain. Require a process restart after a hot reload.
    wchar_t processMarker[64];
    std::swprintf(processMarker, ARRAYSIZE(processMarker), L"PersonalVessel_Loaded_%lu", GetCurrentProcessId());
    if (GetEnvironmentVariableW(processMarker, nullptr, 0)) {
        tell("Hot reload detected. Restart the game to resume the boat prototype.");
        return;
    }
    if (!openRegistry() || !loadFleet() ||
        !SetEnvironmentVariableW(processMarker, L"1")) {
        tell("Could not open the boat registry. See the prototype notes.");
        return;
    }
    saleReview=!absentFile(saleFile());
    if(saleReview) tell("A sale needs review. Preserve dock-payment.pending.sale. Fleet changes paused.");
    const auto recovery = saleReview?Recovery::Review:recoverReviewedPayment();
    if (!saleReview && recovery == Recovery::Review) {
        tell("Reviewed payment conflicts with the registry. Records preserved for review.");
    }
    for (const Vessel& vessel : vessels) {
        if (vessel.record.model) vessel.logRecord("loaded");
    }
    constexpr uint64_t dockNatives[] = {
        0x84FAC91ED5FE7B56ull, 0x066C9A3A33F10EBFull, 0x9268240B607556B2ull,
        0x294E68AB82610485ull, 0x4C80A64DFE011982ull,
        0x58807E9B3CC54789ull, 0x566D8862467FF9E2ull,
        0xF7D1A79123E63D77ull, 0x37B27ED0E86B4B03ull, 0xB88626548BB4610Bull, 0x805BFB3500369134ull,
        0x6188D2D66A786EC4ull, 0x53E25C7ADC65CCAEull,
        isModelValidNative, isPedModelNative, hasModelLoadedNative, requestModelNative, releaseModelNative,
    };
    dockSupported = std::all_of(std::begin(dockNatives), std::end(dockNatives),
                               [](uint64_t native) { return nativeExists(native); });
    if (dockSupported) loadDockSite();
    keyboardHandlerRegister(keyboard);
    const bool hasMarina = marinaSupported();
    shopTest::enabled=hasMarina;
    if (recovery == Recovery::Restored) tell("Brian's Marina: paid registration recovered. No new charge.");
    else if (recovery == Recovery::None && !hasMarina) tell("Marina natives unavailable. Use keyboard recall.");
    const bool tracePhone=nativeExists(0x0D8086C86FDC8EFCull);
    ULONGLONG nextCheck = 0, observationReadyAt = 0, nextReturnCheck = 0;
    while (true) {
        const auto now = GetTickCount64();
        if(tracePhone && !marina.camera) observeVehiclePhone(now);
        capture::tick(now);
        gearShop::tick(now);
        deckMix::tick(now);
        paintShop::tick(now);
        cargo::tick(now);
        deckAttachments::tick(now);
        deckAttachments::audit(now);
        Action requested = action;
        action = Action::None;
        const bool dockModifiers = (GetAsyncKeyState(VK_CONTROL) & 0x8000) &&
                                   (GetAsyncKeyState(VK_SHIFT) & 0x8000) &&
                                   !(GetAsyncKeyState(VK_MENU) & 0x8000);
        const bool placingDock = dockModifiers && (GetAsyncKeyState('D') & 0x8000);
        const bool removingDock = dockModifiers && (GetAsyncKeyState('X') & 0x8000);
        const bool talkingToDock = dockModifiers && (GetAsyncKeyState('E') & 0x8000);
        if (placingDock && !dockPlacementKeyDown) requested = Action::PlaceDockmaster;
        if (removingDock && !dockRemovalKeyDown) requested = Action::RemoveDockmaster;
        if (talkingToDock && !dockInteractionKeyDown) requested = Action::InspectDockmaster;
        dockPlacementKeyDown = placingDock;
        dockRemovalKeyDown = removingDock;
        dockInteractionKeyDown = talkingToDock;
        const size_t selection=pendingSlot;
        pendingSlot=maxVessels;
        const bool phoneSelected = selection < maxVessels;
        if (requested==Action::ToggleShop) {
            closeInspection();
            if (shopTest::enabled) {
                shopTest::enabled=false;
                tell("Marina menu off. Normal registration restored.");
            } else if (hasMarina && shopApi) {
                shopTest::enabled=true;
                tell("Brian's Marina | Inspect to open. Register charges BuckMe. Hold Back to exit.");
            } else tell("Marina menu unavailable. Check NMVI client binding.");
            requested=Action::None;
        }
        const bool cargoKey = requested >= Action::RestoreCargo && requested <= Action::SaveEquipment;
        if (cargoKey && (paintShop::active() || gearShop::busy() || marina.camera || marina.requestedShop || phoneSelected || phoneCallUntil)) {
            tell("Finish the marina or phone action before testing Cargo.");
            requested=Action::None;
        }
        if (hasMarina) updateMarina(now, requested != Action::None || phoneSelected || phoneCallUntil);
        // Retire pending hulls in free roam even when the gameplay camera is temporarily inactive.
        if(now>=nextReturnCheck) {
            nextReturnCheck=now+400;
            if(freeRoamScene()) for(auto& vessel:vessels)
                if(vessel.returning && (!marina.boat.valid() || vessel.tracked!=marina.boat)) vessel.finishReturn();
        }
        if (requested != Action::None || now >= nextCheck || phoneSelected || phoneCallUntil) {
            const Ped player = PLAYER::PLAYER_PED_ID();
            const bool ready = gameplayReady() && exists(player) && !ENTITY::IS_ENTITY_DEAD(player);
            // Avoid the automatic closest-vehicle query during initial world streaming.
            if(!ready && STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) {
                if(phoneCallUntil) logRequest("switch cancelled",phoneOwner,selectedSlot);
                phoneCallUntil=0;
                for(auto& vessel:vessels) if(vessel.marker) vessel.removeMarker();
            }
            if(!ready) observationReadyAt=0;
            else if(!observationReadyAt) observationReadyAt=now+10000;
            if (phoneSelected && !phoneCallUntil && exists(player) && !STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) {
                unregisterUntil = 0;
                const auto owner=driverModifier(player);
                auto& target=vessels[selection];
                if(const auto error=requestError(target,owner)) deliveryNotice(error);
                else {
                    selectedSlot = selection;
                    phoneCallUntil = now + 15000;
                    phoneCaller = player;
                    phoneOwner = owner;
                    const auto* chosen=lookup(target.record.model,target.record.preset);
                    logLine(chosen?chosen->name:"Boat requested");
                    logRequest("accepted",owner,selection);
                    if(marinaHome()) dismissAt=now+250;
                }
            }
            // Let the stock home screen handle one Cancel. Never force-end a ped task.
            if(dismissAt && now>=dismissAt) {
                const bool timely=now-dismissAt<150;
                dismissAt=0;
                if(timely && phoneCallUntil && phoneCaller==player && driverModifier(player)==phoneOwner &&
                   !STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() && PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player,FALSE) &&
                   nativeExists(0x045C4FA1175DA798ull)) {
                    const bool sent=vh::invoke<BOOL>(0x045C4FA1175DA798ull,2,cancelAction,1.0f);
                    logRequest(sent?"home cancel sent":"home cancel declined",phoneOwner,selectedSlot);
                }
            }
            if (phoneCallUntil && (now>=phoneCallUntil || phoneCaller!=player ||
                (ready && driverModifier(player)!=phoneOwner))) {
                if(now>=phoneCallUntil && phoneCaller==player) deliveryNotice("Boat request expired.");
                logRequest("cancelled",phoneOwner,selectedSlot);
                phoneCallUntil=0;
            }
            if (phoneCallUntil && requested==Action::Unregister) requested=Action::None;
            if (ready) {
                if (phoneCallUntil && !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player, FALSE)) {
                    logRequest("phone closed",phoneOwner,selectedSlot);
                    requested = Action::Call;
                    phoneCallUntil = 0;
                }
                if (now >= nextCheck) {
                    static int marinaMarker = 0;
                    static ULONGLONG retryMarina = 0;
                    if (now >= retryMarina && (marinaMarker <= 0 || !HUD::DOES_BLIP_EXIST(marinaMarker))) {
                        retryMarina = now + 3000;
                        marinaMarker = MAP::BLIP_ADD_FOR_COORDS(mapLocationStyle, hoist);
                        if (marinaMarker > 0) HUD::SET_BLIP_SPRITE(marinaMarker, dockSprite, TRUE);
                    }
                    if(!marina.requestedShop) saleBank::refreshAfterShop(now);
                    soldHulls.tick(player,now);
                    syncFleetBindings();
                    stockId::observe();
                    for (Vessel& vessel : vessels) {
                        if(!vessel.returning && (vessel.tracked.valid() || now>=observationReadyAt)) vessel.trackBoat(player);
                        vessel.maintainMarker();
                    }

                    if (dockSupported) maintainDockmaster(player, true);
                    nextCheck = now + 400;
                }
                if (requested != Action::Unregister && requested != Action::None) unregisterUntil = 0;
                if (requested == Action::Capture) capture::toggle(player,now);
                if (requested == Action::SaveEquipment) saveCurrentEquipment(player);
                if (requested == Action::InspectAppearance) appearance::snapshot(player);
                if (requested == Action::TrialBerth) berthTrial::place(player);
                if (requested == Action::RemoveTrial) berthTrial::remove(player);
                if (requested >= Action::RestoreCargo && requested <= Action::CombinedCargo)
                    cargo::request(player,requested,now);
                if (requested == Action::ScanProps) scanBoatProps(player);
                if ((paintShop::active() || gearShop::busy()) && (requested==Action::Call || requested==Action::Unregister)) {
                    tell("Wait for the equipment preview to finish before changing boats.");
                    requested=Action::None;
                }
                if (requested == Action::Call && !phoneCallUntil) {
                    delivering=true;
                    vessels[selectedSlot].callBoat(player);
                    delivering=false;
                    vessels[selectedSlot].maintainMarker();
                }
                if (requested == Action::Unregister) {
                    const auto boat = PED::GET_VEHICLE_PED_IS_USING(player, FALSE);
                    for (size_t i=0; i<maxVessels; ++i)
                        if (boat.valid() && vessels[i].tracked == boat) selectedSlot=i;
                    vessels[selectedSlot].unregisterBoat();
                }
                if (requested == Action::PlaceDockmaster || requested == Action::InspectDockmaster ||
                    requested == Action::RemoveDockmaster) {
                    if (!dockSupported) tell("Dockmaster test natives are unavailable on this build.");
                    else if (requested == Action::PlaceDockmaster) placeDockmaster(player);
                    else if (requested == Action::RemoveDockmaster) removeDockSite();
                    else inspectDockmaster(player);
                }
                action = Action::None;  // Discard keys queued while the async spawn yielded.
            } else if (requested != Action::None) {
                for (Vessel& vessel : vessels) vessel.clearSince = 0;
                tell("Use the boat controls in free roam.");
            } else {
                for (Vessel& vessel : vessels) vessel.clearSince = 0;
                if (dockSupported) maintainDockmaster(player, false);
                nextCheck = now + 400;
            }
        }
        WAIT(0);
    }
}

}  // namespace

NMVI_CLIENT_EXPORT const NMVI_Phone* NMVI_GetPhone() { return &vesselPhone; }
NMVI_CLIENT_EXPORT const NMVI_Client* NMVI_GetClient() { return &marinaClient; }
NMVI_CLIENT_EXPORT void NMVI_BindShop(const NMVI_Shop* api) {
    if (api && api->size>=sizeof(NMVI_Shop) && api->abi==NMVI_ABI_VERSION && api!=shopApi) {
        shopApi=api;
        logLine("Marina: NMVI contextual shop bound.");
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        scriptRegister(module, run);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(keyboard);
        scriptUnregister(module);
        if (registryLock != INVALID_HANDLE_VALUE) CloseHandle(registryLock);
    }
    return TRUE;
}

