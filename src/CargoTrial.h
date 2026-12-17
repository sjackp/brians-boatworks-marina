// Story 08d17348, 19aebf..19af0e. Only replace the one selected Cargo item.
// Never replay a whole mod collection or write a trial to the fleet.
namespace cargo {
constexpr uint64_t hull=0x4788466d317ac90cull;
constexpr uint64_t yakuruna=0x13be53d008ce965full, squalo=0x1894b0c683e7e218ull;
constexpr Hash slot=0xf225a922u;
constexpr uint64_t get=0x5F92584040AFFA8Bull, category=0xAC7E989CA0303B7Aull,
                   removeItem=0xBAF45734DD937C4Eull, fit=0xF8D9720AB9633C40ull;
constexpr Hash rods=0x00d40efa, diving=0xf6fc814a, bag=0xf971f8c6;
constexpr Hash yachtA=0xe06ba8e3, yachtB=0x2d626c35, yachtC=0x4b907b2d, rodsDive=0x663a971a;
bool known(uint64_t model,Hash item) {
    // Only restore IDs present in the matching vehicleinfo Cargo list.
    if(model==yakuruna) {
        for(Hash h:{yachtA,yachtB,yachtC,0x51bcfc90u,0x5093cb0eu,0x59657f05u,0x7b5658f4u,0xf06090c5u})
            if(item==h) return true;
        return false;
    }
    if(model==squalo) {
        for(Hash h:{rodsDive,0x7efdfcbeu,0x1ee93aaau,0x173b4716u,0x27c16f4au,0x5c060183u,
                    0xcd976498u,0xde4d0b83u,0xafeab9f3u,0xce37b9acu})
            if(item==h) return true;
        return false;
    }
    if(model!=hull) return false;
    // lurepredator/vehicleinfo.zmt, Cargo entries only.
    for(Hash h:{rods,diving,bag,0xf2a5e90au,0x4744374du,0x297ecffdu,0x4acd2b80u,0x6d08e7fcu,0xd3377816u})
        if(item==h) return true;
    return false;
}
struct Trial {
    Vehicle boat{};
    Ped actor{};
    Hash original=0, expected=0;
    ULONGLONG checkAt=0;
    bool retry=false;
    Hash previous=0;
    uint64_t model=0;
} trial;
Hash current(Vehicle boat) {return vh::invoke<Hash>(get,boat,slot);}
bool valid(Vehicle boat) {
    if(!exists(boat) || ENTITY::IS_ENTITY_DEAD(boat)) return false;
    auto m=modelOf(boat);
    return (m==hull || m==yakuruna || m==squalo) && (!trial.original || m==trial.model);
}
bool helm(Ped actor,Vehicle boat) {
    return gameplayReady() && actor==PLAYER::PLAYER_PED_ID() && exists(actor) && !ENTITY::IS_ENTITY_DEAD(actor)
        && valid(boat) && PED::GET_VEHICLE_PED_IS_USING(actor,FALSE)==boat
        && VEHICLE::GET_DRIVER_OF_VEHICLE(boat)==actor && ENTITY::GET_ENTITY_SPEED(boat)<=maxRegistrationSpeed
        && !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(actor,FALSE) && !marina.camera && !marina.requestedShop;
}
void report(const char* stage,Hash item) {
    char line[150];
    std::snprintf(line,sizeof(line),"CargoTrial: %s original=%08x expected=%08x observed=%08x",
                  stage,trial.original,trial.expected,item);
    logLine(line);
}
void replace(Hash old,Hash target,ULONGLONG now) {
    deckAttachments::sweep={};
    trial.previous=old;
    trial.expected=target;
    report("request",old);
    capture::parts(trial.boat);
    if(old) vh::invoke<void>(removeItem,trial.boat,old);
    vh::invoke<void>(fit,trial.boat,target);
    trial.checkAt=now+2000;
    report("immediate",current(trial.boat));
}
void request(Ped actor,Action key,ULONGLONG now) {
    auto boat=PED::GET_VEHICLE_PED_IS_USING(actor,FALSE);
    if(trial.original && (boat!=trial.boat || actor!=trial.actor))
        return tell("Restore Cargo on the original boat first.");
    if(!helm(actor,boat)) return tell("Stop at the helm of an L35P, Yakuruna or Squalo in free roam.");
    auto model=modelOf(boat);
    if(key==Action::CombinedCargo && model==hull)
        return tell("Combined Cargo requires a Yakuruna or Squalo.");
    if(key!=Action::RestoreCargo && key!=Action::CombinedCargo &&
       model!=hull)
        return tell("Use Ctrl+Shift+4 for combined Cargo on this boat.");
    for(auto id:{get,category,removeItem,fit})
        if(!nativeExists(id)) return tell("Cargo natives unavailable.");
    if(!capture::imageOK()) return tell("Cargo capture unavailable on this build.");
    if(trial.checkAt) return tell("Wait for the Cargo check.");
    Hash old=current(boat);
    Hash target=key==Action::Rods?rods:key==Action::Diving?diving:key==Action::Swimwear?bag:trial.original;
    if(key==Action::CombinedCargo)
        target=model==squalo?rodsDive:old==yachtA?yachtB:old==yachtB?yachtC:yachtA;
    if(!target) return tell("No original Cargo to restore.");
    if((!old && (!trial.original || key!=Action::RestoreCargo)) ||
       (old && (!known(model,old) || vh::invoke<Hash>(category,old)!=slot)) ||
       !known(model,target) || vh::invoke<Hash>(category,target)!=slot) {
        report("unverified slot",old);
        return tell("Cargo item unavailable or unverified. No change.");
    }
    if(trial.original && old && old!=trial.expected && old!=trial.original) {
        report("external change",old);
        trial={};
        return tell("Cargo changed externally. Trial ended without overwriting it.");
    }
    auto& s=capture::session;
    if(s.model && (s.boat!=boat || s.actor!=actor)) return tell("Stop the other capture with Ctrl+Shift+K.");
    if(!s.model) capture::toggle(actor,now);
    if(!s.model) return;
    if(old==target) {
        if(old==trial.original) trial={};
        return tell("Cargo already fitted. Gear capture running.");
    }
    if(!trial.original) {
        trial={boat,actor,old};
        trial.model=model;
    }
    trial.retry=target==trial.original;
    replace(old,target,now);
    tell("Checking Cargo. Stay at the helm for two seconds.");
}
void tick(ULONGLONG now) {
    if(!trial.original || !freeRoamScene()) return;
    if(!valid(trial.boat)) {
        logLine("CargoTrial: original hull lost. No changes to replacement.");
        trial={};
        return;
    }
    if(!trial.checkAt || now<trial.checkAt || !helm(trial.actor,trial.boat)) return;
    trial.checkAt=0;
    Hash got=current(trial.boat);
    report("delayed",got);
    capture::parts(trial.boat);
    if(got==trial.original) {
        tell(got==trial.expected?"Original Cargo fitted. Check the deck.":"Cargo unchanged. See ViceHook.log.");
        trial={};
    } else if(got==trial.expected) {
        if(got==rodsDive) tell("Squalo Cargo fitted. Check rods and scuba.");
        else if(got==yachtA) tell("Yakuruna A fitted. Check clothing and scuba.");
        else if(got==yachtB) tell("Yakuruna B fitted. Check clothing and scuba.");
        else if(got==yachtC) tell("Yakuruna C fitted. Check clothing and scuba.");
        else tell(got==rods?"Rods fitted. Check the deck.":got==diving?"Scuba fitted. Check the deck.":"Clothing bag fitted. Check the deck.");
    } else if(got && got==trial.previous) {
        trial.expected=got;
        tell("Swap rejected. Ctrl+Shift+0 retries the original Cargo.");
    } else if(!got && !trial.retry) {
        trial.retry=true;
        replace(0,trial.original,now);
        tell("Cargo empty. Checking original item recovery.");
    } else {
        // Allow an explicit retry only for a known item that was already ours.
        tell("Cargo mismatch. Check ViceHook.log before continuing.");
    }
}
}
