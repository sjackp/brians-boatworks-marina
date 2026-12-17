// Preserve the original 80-byte prefix, including bounds and deck visibility.
struct RecordV2 {
    uint32_t magic = 0x31565350;  // PSV1
    Status status = Status::LastSeen;
    uint64_t model = 0;
    Vector3 lastPosition{};
    float heading = 0;
    uint32_t preset = 0; // Formerly reserved, zero on all original fleet.v2 records.
    uint32_t finish = 0; // Cabin override, cabin on, wash on delivery.
    uint32_t hiddenDeck = 0; // Deck signature and four hidden bits. Legacy L35P masks use fixed keys.
    Bounds bounds{};  // Older builds recorded the same bytes under the label "paint".
};
static_assert(sizeof(RecordV2) == 80);
struct RecordV3 : RecordV2 {
    equipment::Snapshot gear{};
};
static_assert(sizeof(RecordV3)==96);
struct Paint {
    uint32_t item[11]{}; // Five colour/finish pairs then livery. Zero leaves an unknown untouched.
    bool recorded() const {for(auto v:item) if(v) return true;return false;}
};
struct Record : RecordV3 {
    Paint paint{};
    uint32_t reserved=0;
};
static_assert(sizeof(Record)==144);

constexpr size_t maxVessels = 5;
struct FleetV2 {
    uint64_t magic = 0x32565350;  // PSV2
    uint64_t reserved = 0;
    std::array<RecordV2, maxVessels> records{};
};
static_assert(sizeof(FleetV2)==416);
struct FleetV3 {
    uint64_t magic = 0x33565350;  // PSV3
    uint64_t reserved = 0;
    std::array<RecordV3, maxVessels> records{};
};
static_assert(sizeof(FleetV3)==496);
struct Fleet {
    uint64_t magic=0x34565350;
    uint64_t reserved=0;
    std::array<Record,maxVessels> records{};
};
static_assert(sizeof(Fleet)==736);

