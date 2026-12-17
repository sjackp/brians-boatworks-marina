// 08d17348:846F1C -> 600E96 uses the F77A5ECE choice band with IB_YES / IB_NO.
namespace saleChoice {
    vise_gameui_api_v1 ui{};
    uint32_t notice=0;
}
bool saleChoiceActive() {
    return saleChoice::notice!=0;
}
void closeSaleChoice() {
    using namespace saleChoice;
    if(notice) {
        DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::saleSelect,FALSE);
        ui.notice_cancel(ui.ctx,notice);
    }
    notice=0;
}
bool openSaleChoice(const char* name,int64_t amount) {
    using namespace saleChoice;
    closeSaleChoice();
    const auto core=GetModuleHandleW(L"vise_core.dll");
    using Get=int(VISE_CALL*)(void*,uint32_t);
    const auto get=core?reinterpret_cast<Get>(GetProcAddress(core,"vise_core_get_gameui_api")):nullptr;
    ui={};
    if(!get || !get(&ui,sizeof(ui)) || ui.version!=VISE_GAMEUI_API_VERSION || !ui.ctx ||
       ui.size<offsetof(vise_gameui_api_v1,notice_cancel)+sizeof(ui.notice_cancel) ||
       !ui.notice_show || !ui.notice_cancel) return false;
    // English text bank data.rpf@1b23010. Vessels have no garage/trunk bag transfer.
    const auto title="Sell for "+dollars(amount)+"?";
    const auto body=std::string(name)+" ~BLIP_BOAT~ can't be recovered after you sell it.";
    if(ui.notice_show(ui.ctx,VISE_GAMEUI_NOTICE_CHOICE,title.c_str(),body.c_str(),0,8.f,
                      nullptr,0,&notice)!=0 || !notice) {notice=0;return false;}
    DATABINDING::_DATABINDING_WRITE_DATA_BOOL(feedback::saleSelect,TRUE);
    logLine("Marina: native sale choice opened.");
    return true;
}

