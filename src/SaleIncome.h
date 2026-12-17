// One income transaction built from the game's own steps. No part of it repeats a payment.
enum class CreditResult { Refused, Unplaced, Submitted, Applied };

struct Place {                       // where a share of the amount goes
    uint64_t parent[2];
    uint64_t item[2];
    int64_t amount;
    uint64_t reserved;
    uint32_t slot, pad;
};
static_assert(sizeof(Place)==0x38, "place layout");
struct alignas(16) Places {          // the game's small vector, four entries inline
    uint32_t capacity=4, count=0;
    Place* data;
    Place local[4]{};
    Places():data(local) {}
};
static_assert(offsetof(Places,local)==0x10, "places layout");

template<class Game> CreditResult payIncome(Game& game,int64_t amount,uint32_t& id) {
    if(amount<=0) return CreditResult::Refused;
    Places places;
    struct Cleanup {
        Game& g; Places& p;
        ~Cleanup() {if(p.data && p.data!=p.local) g.release(p.data);}
    } cleanup{game,places};
    if(!game.place(amount,places) || !places.data || !places.count || places.count>16) return CreditResult::Unplaced;
    // Checking is several tiers. The game lists every tier it knows and leaves the ones it did not use at zero,
    // so stock 2EC37D0 and 2EC47E0 skip those entries.
    const auto unused=[](const Place& p){return p.amount==0;};
    int64_t total=0;
    for(uint32_t i=0;i<places.count;++i) {
        const auto& p=places.data[i];
        if(unused(p)) continue;
        if(!p.parent[0] || !p.parent[1] || !p.slot || p.amount<=0 || p.amount>amount-total) return CreditResult::Unplaced;
        total+=p.amount;
    }
    if(total!=amount) return CreditResult::Unplaced;
    void* tx=game.begin();
    if(!tx) return CreditResult::Unplaced;
    for(uint32_t i=0;i<places.count;++i) if(!unused(places.data[i]) && !game.append(tx,places.data[i])) {
        game.discard(tx);
        return CreditResult::Refused;
    }
    id=game.submit(tx);
    return id==game.none?CreditResult::Refused:CreditResult::Submitted;
}
