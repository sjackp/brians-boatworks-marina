// Daylight sweep of every catalogue hull, 17 Dec 2026, build 1794606036. Only areas seen
// changing are listed. paint: bit 0 is channel 2, bit 1 is channel 3.
// part: item slot behind Seats, Floor, Trim and Grips, or -1.
constexpr int rows=4;
struct Hull {uint64_t model;unsigned char paint;signed char part[rows];};
constexpr Hull hulls[]={
    {0x10880fec5b245c35ull,1,{0,-1,2,-1}},  // Airboat 09: rudders
    {0x56a1339ab42cc155ull,1,{0,-1,-1,1}},  // Azure: lower hull
    {0x0af5430c4343839eull,1,{0,1,2,-1}},   // Blade 500: lower hull, cockpit rim
    {0xc82c4abaac7897a2ull,0,{0,-1,2,-1}},  // S23 CCS
    {0x7929be798b1d0469ull,1,{2,-1,-1,-1}}, // CB69: superstructure
    {0xe8c66ff6f335d9c2ull,1,{0,1,2,-1}},   // Clarion: cabin steps
    {0xeb823ea1daee0460ull,1,{-1,-1,-1,-1}},// Cretacean: rails and masts
    {0x253f459366e7dc59ull,1,{2,-1,-1,-1}}, // Dibnah: mast and bow panels
    {0xca0d7cd291657c2aull,1,{2,-1,-1,-1}}, // Como: tubes and console
    {0xc5bd523449a93c6full,1,{-1,-1,-1,-1}},// Flatdeck: stern fittings
    {0x14b868d41cbf2b96ull,3,{-1,-1,-1,-1}},// Fortune: roof, lower hull
    {0x743d62fabe07d567ull,3,{-1,-1,-1,-1}},// Hemming: deck and cabin, mast
    {0x590417b30b283c70ull,0,{-1,-1,-1,-1}},// Kayak
    {0x4788466d317ac90cull,1,{0,-1,2,-1}},  // L35P: lower hull
    {0xbacefd457e065833ull,1,{0,-1,2,-1}},  // Marquis: hull sides
    {0x32c29d59d28acf7aull,1,{0,-1,2,-1}},  // Nepa: tubes
    {0x786497c08fd081f8ull,3,{-1,-1,-1,-1}},// Pontoon: cabin top, hull
    {0x9b5ffa9d722ef2d7ull,3,{0,-1,2,-1}},  // Rhode: lower hull, bow deck
    {0x1d607a69053f1e1dull,1,{2,-1,-1,-1}}, // Sea Enchantress: swim platform
    {0x22e9ae3cd4dc5effull,0,{0,-1,2,1}},   // Hydroblast
    {0x5c11a6e01395a464ull,0,{0,-1,2,1}},   // Sedna
    {0x59428f74a4ff74e6ull,0,{2,-1,-1,-1}}, // Shasa
    {0xaf87f68524660d3cull,3,{2,-1,-1,-1}}, // L20S: lower hull, deck
    {0xeed924e131e0f119ull,3,{0,-1,2,-1}},  // Speeder 700 GT: bow stripe, dash
    {0x1894b0c683e7e218ull,0,{0,-1,2,-1}},  // Squalo
    {0xfa7e8f53297907dcull,1,{2,-1,1,-1}},  // Tao: lower hull
    {0x132aa45ae110fedbull,1,{2,-1,1,-1}},  // Torlan: superstructure
    {0x13be53d008ce965full,1,{0,-1,2,-1}},  // Yakuruna: hull sides
};
const Hull* hull(uint64_t model) {
    for(const auto& h:hulls) if(h.model==model) return &h;
    return nullptr;
}
int partFor(uint64_t model,int row) {
    const auto* h=hull(model);
    return h && row>=0 && row<rows ? h->part[row] : -1;
}
int rowFor(uint64_t model,int part) {
    for(int row=0;row<rows;++row) if(partFor(model,row)==part) return row;
    return -1;
}
bool offered(uint64_t model) {
    for(int row=0;row<rows;++row) if(partFor(model,row)>=0) return true;
    return false;
}
bool paintShown(uint64_t model,int channel) {
    const auto* h=hull(model);
    return !h || channel<2 || channel>3 || (h->paint&(channel==2?1:2));
}
