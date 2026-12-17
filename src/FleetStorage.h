bool validRecord(const Record& entry) {
    if(entry.reserved) return false;
    for(auto item:entry.paint.item) if(item==UINT32_MAX) return false;
    return entry.magic == Record{}.magic && entry.model != 0 && equipment::valid(entry.model,entry.gear) &&
           entry.status <= Status::Missing &&
           std::fabs(entry.lastPosition.x) < 100000.0f && std::fabs(entry.lastPosition.y) < 100000.0f &&
           std::fabs(entry.lastPosition.z) < 10000.0f && std::fabs(entry.heading) <= 360.0f &&
           entry.lastPosition._w == 0 && entry.finish <= 7 && (entry.finish & 3) != 2 &&
           (!entry.hiddenDeck || ((entry.hiddenDeck&0x80000000u) && (entry.hiddenDeck&15u)) || (entry.model == 0x4788466d317ac90cull && entry.hiddenDeck <= 15));
}

bool openRegistry() {
    wchar_t localAppData[32768];
    const DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, ARRAYSIZE(localAppData));
    if (size == 0 || size >= ARRAYSIZE(localAppData)) return false;
    const std::wstring directory = std::wstring(localAppData, size) + L"\\PersonalVessel";
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    legacyPath = directory + L"\\boat.v1";
    dockPath = directory + L"\\dockmaster.ini";
    paymentPath = directory + L"\\dock-payment.pending";
    fleetV2Path = directory + L"\\fleet.v2";
    fleetV3Path = directory + L"\\fleet.v3";
    recordPath = directory + L"\\fleet.v4";
    tempPath = recordPath + L".tmp";
    registryLock = CreateFileW((directory + L"\\registry.lock").c_str(), GENERIC_WRITE, 0, nullptr,
                              OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    return registryLock != INVALID_HANDLE_VALUE;
}

LoadResult readRegistryFile(const std::wstring& path, void* output, DWORD length) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return GetLastError() == ERROR_FILE_NOT_FOUND ? LoadResult::Empty : LoadResult::Error;
    }
    LARGE_INTEGER size{};
    DWORD bytes = 0;
    const bool ok = GetFileSizeEx(file, &size) && size.QuadPart == length &&
                    ReadFile(file, output, length, &bytes, nullptr) && bytes == length;
    CloseHandle(file);
    return ok ? LoadResult::Loaded : LoadResult::Error;
}

std::wstring liveryPath(size_t slot) {return recordPath+L".livery"+std::to_wstring(slot);}
std::wstring deckPath(size_t slot) {return recordPath+L".deck"+std::to_wstring(slot);}
std::wstring roofPath(size_t slot) {return recordPath+L".roof"+std::to_wstring(slot);}
std::wstring interiorPath(size_t slot) {return recordPath+L".interior"+std::to_wstring(slot);}

bool Vessel::commit(const Record& next) {
    if (next.model && !validRecord(next)) return false;
    Fleet snapshot{};
    for (size_t i = 0; i < vessels.size(); ++i) {
        snapshot.records[i] = &vessels[i] == this ? next : vessels[i].record;
    }
    HANDLE file = CreateFileW(tempPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD bytes = 0;
    const bool written = WriteFile(file, &snapshot, sizeof(snapshot), &bytes, nullptr) &&
                         bytes == sizeof(snapshot) && FlushFileBuffers(file);
    const bool closed = CloseHandle(file);
    if (!written || !closed || !MoveFileExW(tempPath.c_str(), recordPath.c_str(),
                                           MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tempPath.c_str());
        return false;
    }
    if(record.model!=next.model) {
        for(size_t i=0;i<maxVessels;++i) if(this==&vessels[i]) {
            DeleteFileW(deckPath(i).c_str());
            DeleteFileW(liveryPath(i).c_str());
            DeleteFileW(roofPath(i).c_str());
            DeleteFileW(interiorPath(i).c_str());
        }
    }
    record = next;
    return true;
}

bool loadFleet() {
    Fleet snapshot{};
    const LoadResult result = readRegistryFile(recordPath, &snapshot, sizeof(snapshot));
    if (result == LoadResult::Error) return false;
    if (result == LoadResult::Empty) {
        FleetV3 prior{};
        auto v3=readRegistryFile(fleetV3Path,&prior,sizeof(prior));
        if(v3==LoadResult::Error || prior.magic!=FleetV3{}.magic || prior.reserved) return false;
        if(v3==LoadResult::Loaded) {
            for(size_t i=0;i<maxVessels;++i)
                static_cast<RecordV3&>(snapshot.records[i])=prior.records[i];
        } else {
        FleetV2 old{};
        auto previous=readRegistryFile(fleetV2Path,&old,sizeof(old));
        if(previous==LoadResult::Error || old.magic!=FleetV2{}.magic || old.reserved) return false;
        if(previous==LoadResult::Empty) {
            auto legacy=readRegistryFile(legacyPath,&old.records[0],sizeof(RecordV2));
            if(legacy==LoadResult::Empty) return true;
            if(legacy!=LoadResult::Loaded || !old.records[0].model) return false;
        }
        for(size_t i=0;i<maxVessels;++i)
            static_cast<RecordV2&>(snapshot.records[i])=old.records[i];
        }
    }
    if (snapshot.magic != Fleet{}.magic || snapshot.reserved) return false;
    for (const Record& entry : snapshot.records) {
        if (entry.model ? !validRecord(entry) : (entry.gear.recorded() || entry.paint.recorded() || entry.reserved)) return false;
    }
    for (size_t i = 0; i < vessels.size(); ++i) vessels[i].record = snapshot.records[i];
    if(result==LoadResult::Empty) {
        logLine("Personal Vessel: importing legacy registry without guessing equipment.");
        return vessels.front().commit(snapshot.records[0]);
    }
    return true;
}

Vessel* availableSlot() {
    for (auto& v : vessels) if (!v.record.model) return &v;
    return nullptr;
}

