namespace livery {
struct State {
    uint64_t hull=0;
    Hash stock=0;
    uint32_t bare:1;
    uint32_t registered:1;
    uint32_t reserved:30;
};
static_assert(sizeof(State)==16);
State read(const Vessel& v) {
    State s{};
    if(readRegistryFile(liveryPath(&v-vessels.data()),&s,sizeof(s))==LoadResult::Loaded &&
       s.hull==v.record.model && !s.reserved && s.stock!=UINT32_MAX) return s;
    return {};
}
bool write(const Vessel& v,const State& s) {
    auto path=liveryPath(&v-vessels.data()),tmp=path+L".tmp";
    HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) return false;
    DWORD n=0;
    bool ok=WriteFile(f,&s,sizeof(s),&n,nullptr) && n==sizeof(s) && FlushFileBuffers(f);
    if(CloseHandle(f) && ok && MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileW(tmp.c_str());
    return false;
}
bool commit(Vessel& v,const Record& next,Hash stock) {
    auto old=read(v);
    State update{next.model,stock,next.paint.item[10]?0u:1u,old.registered,0};
    if(!write(v,update)) return false;
    if(v.commit(next)) return true;
    if(old.hull) write(v,old);
    else DeleteFileW(liveryPath(&v-vessels.data()).c_str());
    return false;
}
}
