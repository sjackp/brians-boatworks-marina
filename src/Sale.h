#include "SaleBank.h"

#include "Resale.h"
struct SaleQuote {
    Vessel* slot=nullptr;
    DockWallet wallet{};
    int index=0;
    ULONGLONG started=0;
    bool released=false;
    ULONGLONG lastEvent=0;
    int64_t bank=0,pocket=0;
};
#include "SoldHulls.h"
bool saleReview=false;
std::wstring saleFile() {return paymentPath+L".sale";}
bool absentFile(const std::wstring& path) {
    return GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND;
}
struct SaleJournal {
    uint64_t magic=0x31454c41535650ull;
    Record record{};
    uint32_t slot=0,wallet=0;
    int64_t before=0,payout=0;
};
bool journalSale(const SaleJournal& j) {
    const auto path=saleFile();
    HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) return false;
    DWORD n=0;
    bool ok=WriteFile(f,&j,sizeof(j),&n,nullptr) && n==sizeof(j) && FlushFileBuffers(f);
    if(CloseHandle(f) && ok) return true;
    DeleteFileW(path.c_str());
    return false;
}

// Retain the original record and expected payment for reload diagnosis.
// A pending journal is never treated as an instruction to credit again.
std::wstring receiptFile() {return recordPath+L".last-sale";}
bool archiveSale() {
    return MoveFileExW(saleFile().c_str(),receiptFile().c_str(),
                       MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
}
void auditLastSale(DockWallet wallet) {
    SaleJournal j{};
    if(readRegistryFile(receiptFile(),&j,sizeof(j))!=LoadResult::Loaded ||
       j.magic!=SaleJournal{}.magic || j.slot>=maxVessels || !validRecord(j.record) ||
       j.before<0 || j.before>999999999 || j.payout<=0 || j.payout>999999999) return;
    char msg[220];
    std::snprintf(msg,sizeof(msg),"Marina last sale (audit only) slot=%u wallet=%08x before=%lld payout=%lld expected=%lld loaded wallet=%08x checking=%lld",
        j.slot+1,j.wallet,j.before,j.payout,j.before+j.payout,wallet.id,registrationCash(wallet));
    logLine(msg);
}
