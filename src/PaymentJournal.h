template<class T> struct PaymentJournal {
    T boat;
    uint32_t slot;
    uint32_t wallet;
    int64_t before;
};
using PendingDockPayment=PaymentJournal<Record>;
using OldPayment=PaymentJournal<RecordV2>;
static_assert(sizeof(OldPayment)==96 && sizeof(PendingDockPayment)==160 && sizeof(PaymentJournal<RecordV3>)==112);

bool savePendingPayment(const PendingDockPayment& pending) {
    HANDLE file = CreateFileW(paymentPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD bytes = 0;
    const bool written = WriteFile(file, &pending, sizeof(pending), &bytes, nullptr) &&
                         bytes == sizeof(pending) && FlushFileBuffers(file);
    const bool closed = CloseHandle(file);
    if (written && closed) return true;
    DeleteFileW(paymentPath.c_str());
    return false;
}

// An operator-confirmed debit is a byte-for-byte copy of the reviewed journal.
// Never infer success from a pending request alone or replay a stock payment.
enum class Recovery { None, Restored, Review };
Recovery recoverReviewedPayment() {
    const auto confirmation = paymentPath + L".confirmed";
    PendingDockPayment approved{}, pending{};
    const auto result = readRegistryFile(confirmation, &approved, sizeof(approved));
    if (result == LoadResult::Empty) return Recovery::None;
    if(result==LoadResult::Loaded) {
        if(readRegistryFile(paymentPath,&pending,sizeof(pending))!=LoadResult::Loaded ||
           std::memcmp(&approved,&pending,sizeof(pending))) return Recovery::Review;
    } else {
        PaymentJournal<RecordV3> prior{},copy{};
        if(readRegistryFile(confirmation,&copy,sizeof(copy))==LoadResult::Loaded) {
            if(readRegistryFile(paymentPath,&prior,sizeof(prior))!=LoadResult::Loaded ||
               std::memcmp(&prior,&copy,sizeof(copy))) return Recovery::Review;
            static_cast<RecordV3&>(pending.boat)=prior.boat;
            pending.slot=prior.slot;pending.wallet=prior.wallet;pending.before=prior.before;
        } else {
        OldPayment legacy{},reviewed{};
        if(readRegistryFile(confirmation,&reviewed,sizeof(reviewed))!=LoadResult::Loaded ||
           readRegistryFile(paymentPath,&legacy,sizeof(legacy))!=LoadResult::Loaded ||
           std::memcmp(&legacy,&reviewed,sizeof(legacy))) return Recovery::Review;
        static_cast<RecordV2&>(pending.boat)=legacy.boat;
        pending.slot=legacy.slot;pending.wallet=legacy.wallet;pending.before=legacy.before;
        }
    }
    if (pending.slot >= vessels.size() ||
        pending.before <= 0 || !validRecord(pending.boat) ||
        pending.boat.status != Status::LastSeen) return Recovery::Review;
    auto& slot = vessels[pending.slot];
    if (slot.record.model) {
        if (std::memcmp(&slot.record, &pending.boat, sizeof(Record))) return Recovery::Review;
    } else if (!slot.commit(pending.boat)) return Recovery::Review;
    if (!DeleteFileW(confirmation.c_str()) || !DeleteFileW(paymentPath.c_str())) return Recovery::Review;
    return Recovery::Restored;
}

