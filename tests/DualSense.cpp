#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <initializer_list>
#include <utility>
#include <cstdio>
void logLine(const char*){}
namespace PAD {
unsigned control=0;
bool IS_CONTROL_PRESSED(int,unsigned hash){return hash==control;}
}
bool keys[256]{};
SHORT testKey(int key){return keys[key]?SHORT(-32768):0;}
#define GetAsyncKeyState testKey
using Hash=unsigned;
#include "../src/ShopPad.h"
#undef GetAsyncKeyState
#include <cstring>
int main(int argc,char** argv){
    using namespace shopPad;
    BYTE b[64]={1};
    b[8]=8;
    Edges e;
    for(auto flag:{previous,following,left,right,up,down,shopPad::accept,back}){
        b[8]=flag==left?6:flag==right?2:flag==up?0:flag==down?4:flag==shopPad::accept?40:flag==back?72:8;
        b[9]=flag==previous?1:flag==following?2:0;
        assert(e.update(dual::decode(b,64))==flag);
        assert(!e.update(dual::decode(b,64)));
        assert(!e.update(0));
    }
    assert(!dual::decode(b,2));
    puts("USB button mapping and held edges passed.");
    if(argc==1) {
        for(auto mapping:{std::pair<int,unsigned>{'Q',previous},{VK_TAB,following},
                          {VK_PRIOR,previous},{VK_NEXT,following},{VK_UP,up},{VK_DOWN,down},
                          {VK_LEFT,left},{VK_RIGHT,right},{VK_RETURN,shopPad::accept},
                          {VK_ESCAPE,back},{VK_BACK,back}}) {
            keys[mapping.first]=true;
            assert(e.update(sample())==mapping.second);
            assert(e.update(sample())==0);
            keys[mapping.first]=false;
            assert(e.update(sample())==0);
        }
        keys[VK_TAB]=keys[VK_SHIFT]=true;
        PAD::control=0x17bec168; // Native alias sees forward for the same key press.
        assert(e.update(sample())==previous);
        keys[VK_TAB]=keys[VK_SHIFT]=false;
        assert(e.update(sample())==following);
        puts("Keyboard navigation, held edges and PAD direction precedence passed.");
    }
    static_assert(sizeof(dual::report)==64,"Request exactly one USB report per read");
    if(argc==2 && std::strcmp(argv[1],"--usb")==0) {
        // Leave frames between reads so multiple reports queue as they do in the game.
        for(int i=0;i<90;++i) {
            dual::sample();
            assert(dual::file!=INVALID_HANDLE_VALUE);
            if(i) assert(dual::report[0]==1);
            Sleep(i%3==0?33:16);
        }
        dual::close();
        assert(!dual::pending && dual::file==INVALID_HANDLE_VALUE);
        puts("USB reader stayed open across 90 frames and closed cleanly.");
    }
}
