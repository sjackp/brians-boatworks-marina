#pragma once
#include <array>
#include <cstdint>
// Stock vehicle IDs whose hull the mod removed. Each is reported once, after the hull is gone.
template<class Hull,size_t N>
struct RetiredIds {
    struct Entry {Hull hull{};uint32_t id=0;};
    std::array<Entry,N> list{};
    bool add(const Hull& hull,uint32_t id) {
        if(!id) return false;
        for(auto& e:list) if(e.id==id) {e.hull=hull;return true;}
        for(auto& e:list) if(!e.id) {e={hull,id};return true;}
        return false;
    }
    template<class Exists,class Send>
    void poll(Exists&& exists,Send&& send) {
        for(auto& e:list) {
            if(!e.id || exists(e.hull)) continue;
            const Entry gone=e;
            e={}; // Clear first. A failed send is not repeated.
            send(gone.hull,gone.id);
        }
    }
};
// Script event 67F396F2 as 0e8e47d1 publishes it: hull, vehicle ID, distance flag, spare.
struct alignas(16) VehicleGoneEvent {
    uint64_t hull[2];
    uint32_t id,flag,spare,pad;
};
static_assert(sizeof(VehicleGoneEvent)==32);
