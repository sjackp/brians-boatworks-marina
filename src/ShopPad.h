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
// ViceHook 0.6.0 and newer keep the pads the layer already read. Calling SDL from the script
// thread takes SDL's joystick lock and can stall the frame, so only older runtimes poll directly.
unsigned pads() {
    struct Pad {WORD buttons; BYTE triggers[2]; SHORT sticks[4];};
    static_assert(sizeof(Pad)==12);
    static const auto hook=GetModuleHandleW(L"ViceHook.dll");
    static const auto get=hook?reinterpret_cast<BOOL(*)(Pad*)>(GetProcAddress(hook,"getPadState")):nullptr;
    if(!get) return sdl()|xbox();
    Pad pad{};
    if(!get(&pad)) return 0;
    constexpr struct {WORD bit; unsigned out;} map[]={{4,left},{8,right},{256,previous},{512,following},
        {1,up},{2,down},{4096,accept},{8192,back}};
    unsigned out=0;
    for(const auto& m:map) if(pad.buttons&m.bit) out|=m.out;
    return out;
}
unsigned sample() {
    auto pressed=[](Hash a,Hash b){
        for(int i:{0,2}) if(PAD::IS_CONTROL_PRESSED(i,a) || PAD::IS_CONTROL_PRESSED(i,b)) return true;
        return false;
    };
    auto key=[](int vk){return (GetAsyncKeyState(vk)&0x8000)!=0;};
    unsigned out=dual::sample()|pads();
    if(pressed(0xa65ebab4,0x3178e7fd) || key(VK_LEFT)) out|=left;
    if(pressed(0xdeb34313,0x6879971c) || key(VK_RIGHT)) out|=right;

    // The native NavigatePage event has no direction. Resolve the stock
    // keyboard keys before consulting the PAD aliases for the same event.
    const bool tab=key(VK_TAB) && !key(VK_MENU) && !key(VK_CONTROL);
    const bool reverse=tab && key(VK_SHIFT);
    const bool prevKey=key('Q') || key(VK_PRIOR) || reverse;
    const bool nextKey=key(VK_NEXT) || (tab && !reverse);
    if(prevKey || nextKey) {
        out&=~(previous|following);
        if(prevKey) out|=previous;
        if(nextKey) out|=following;
    } else {
        if(pressed(0xe885ef16,0xc7f64f50)) out|=previous;
        if(pressed(0x17bec168,0xaa9288fd)) out|=following;
    }

    if(key(VK_UP)) out|=up;
    if(key(VK_DOWN)) out|=down;
    if(key(VK_RETURN)) out|=accept;
    if(key(VK_BACK) || key(VK_ESCAPE)) out|=back;
    return out;
}
}
