namespace deckMix {
struct Mount {
    uint64_t hull,model,conflicts;
    Hash bone;
    unsigned index,group,number;
    Vector3 pos,angles;
    uint64_t bit() const {return 1ull<<index;}
};
struct Block {uint64_t hull; Hash item; uint64_t mask;};
#include "DeckMounts.inc"
uint64_t occupied(uint64_t hull,const equipment::Snapshot& gear) {
    uint64_t bits=0;
    for(const auto& b:blocks) if(b.hull==hull)
        for(auto item:gear.item) if(item==b.item) bits|=b.mask;
    return bits;
}
bool valid(uint64_t hull,uint64_t bits) {
    uint64_t seen=0;
    for(const auto& p:mounts) if(p.hull==hull && (bits&p.bit())) {
        if(seen&p.conflicts) return false;
        seen|=p.bit();
    }
    return seen==bits;
}
struct Saved {uint64_t stamp,hull,bits;};
uint64_t load(size_t slot,uint64_t hull) {
    Saved s{};
    if(readRegistryFile(deckPath(slot),&s,sizeof(s))==LoadResult::Loaded &&
       s.stamp==version && s.hull==hull && valid(hull,s.bits)) return s.bits;
    return 0;
}
bool store(size_t slot,uint64_t hull,uint64_t bits) {
    if(!hull || !valid(hull,bits)) return false;
    const Saved data{version,hull,bits};
    const auto path=deckPath(slot),tmp=path+L".tmp";
    HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) return false;
    DWORD n=0;
    bool ok=WriteFile(f,&data,sizeof(data),&n,nullptr) && n==sizeof(data) && FlushFileBuffers(f);
    if(CloseHandle(f) && ok && MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileW(tmp.c_str());
    return false;
}
}
