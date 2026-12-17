// Read direction separately from the native UI's directionless NavigatePage event.
// Stash Bag already owns the GameInput reader. Never install another reader hook.
namespace shopPad {
constexpr unsigned left=1,right=2,previous=4,following=8,up=16,down=32,accept=64,back=128;
#include "DualSense.h"
struct Edges {
    unsigned down=0;
    unsigned update(unsigned now) {
        const unsigned pressed=now & ~down;
        down=now;
        return pressed;
    }
};
unsigned sdl() {
    static auto dll=GetModuleHandleW(L"SDL3.dll");
    if(!dll) return 0;
    static auto list=reinterpret_cast<unsigned*(*)(int*)>(GetProcAddress(dll,"SDL_GetGamepads"));
    static auto get=reinterpret_cast<void*(*)(unsigned)>(GetProcAddress(dll,"SDL_GetGamepadFromID"));
    static auto button=reinterpret_cast<bool(*)(void*,int)>(GetProcAddress(dll,"SDL_GetGamepadButton"));
    static auto release=reinterpret_cast<void(*)(void*)>(GetProcAddress(dll,"SDL_free"));
    if(!list || !get || !button || !release) return 0;
    unsigned out=0;
    int count=0;
    auto ids=list(&count);
    if(!ids) return 0;
    for(int i=0;i<count && i<8;++i) {
        auto pad=get(ids[i]);
        if(!pad) continue;
        if(button(pad,13)) out|=left;
        if(button(pad,14)) out|=right;
        if(button(pad,9)) out|=previous;
        if(button(pad,10)) out|=following;
        if(button(pad,11)) out|=up;
        if(button(pad,12)) out|=down;
        if(button(pad,0)) out|=accept;
        if(button(pad,1)) out|=back;
    }
    release(ids);
    return out;
}
unsigned xbox() {
    struct State {DWORD packet; WORD buttons; BYTE triggers[2]; SHORT sticks[4];};
    static_assert(sizeof(State)==16);
    static auto dll=GetModuleHandleW(L"xinput1_4.dll");
    if(!dll) return 0;
    static auto get=reinterpret_cast<DWORD(WINAPI*)(DWORD,State*)>(GetProcAddress(dll,"XInputGetState"));
    if(!get) return 0;
    static ULONGLONG retry[4]{};
    const auto now=GetTickCount64();
    unsigned out=0;
    for(DWORD i=0;i<4;++i) {
        if(now<retry[i]) continue;
        State state{};
        if(get(i,&state)!=0) {retry[i]=now+2500;continue;}
        if(state.buttons&4) out|=left;
        if(state.buttons&8) out|=right;
        if(state.buttons&256) out|=previous;
        if(state.buttons&512) out|=following;
        if(state.buttons&1) out|=up;
        if(state.buttons&2) out|=down;
        if(state.buttons&4096) out|=accept;
        if(state.buttons&8192) out|=back;
    }
    return out;
}
unsigned sample() {
    auto pressed=[](Hash a,Hash b){
        for(int i:{0,2}) if(PAD::IS_CONTROL_PRESSED(i,a) || PAD::IS_CONTROL_PRESSED(i,b)) return true;
        return false;
    };
    unsigned out=dual::sample()|sdl()|xbox();
    if(pressed(0xa65ebab4,0x3178e7fd) || (GetAsyncKeyState(VK_LEFT)&0x8000)) out|=left;
    if(pressed(0xdeb34313,0x6879971c) || (GetAsyncKeyState(VK_RIGHT)&0x8000)) out|=right;
    if(pressed(0xe885ef16,0xc7f64f50) || (GetAsyncKeyState(VK_PRIOR)&0x8000)) out|=previous;
    if(pressed(0x17bec168,0xaa9288fd) || (GetAsyncKeyState(VK_NEXT)&0x8000)) out|=following;
    if(GetAsyncKeyState(VK_UP)&0x8000) out|=up;
    if(GetAsyncKeyState(VK_DOWN)&0x8000) out|=down;
    if(GetAsyncKeyState(VK_RETURN)&0x8000) out|=accept;
    if(GetAsyncKeyState(VK_BACK)&0x8000) out|=back;
    return out;
}
}
