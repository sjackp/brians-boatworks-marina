// USB DualSense input only. Share the device with the game, never write reports.
namespace dual {
unsigned decode(const BYTE* b,DWORD n) {
    if(n!=64 || b[0]!=1) return 0;
    const unsigned hat=b[8]&15;
    unsigned out=0;
    if(hat==7 || hat<=1) out|=up;
    if(hat>=1 && hat<=3) out|=right;
    if(hat>=3 && hat<=5) out|=down;
    if(hat>=5 && hat<=7) out|=left;
    if(b[8]&32) out|=accept;
    if(b[8]&64) out|=back;
    if(b[9]&1) out|=previous;
    if(b[9]&2) out|=following;
    return out;
}
HANDLE file=INVALID_HANDLE_VALUE;
OVERLAPPED io{};
// Windows can batch multiple reports when the buffer is larger than one packet.
constexpr DWORD packetSize=64;
BYTE report[packetSize]{};
bool pending=false;
unsigned held=0;
ULONGLONG retry=0;
void close() {
    if(file==INVALID_HANDLE_VALUE) return;
    if(pending) {
        CancelIoEx(file,&io);
        DWORD bytes=0;
        GetOverlappedResult(file,&io,&bytes,TRUE);
    }
    CloseHandle(file);
    file=INVALID_HANDLE_VALUE;
    pending=false;
    held=0;
}
void connect() {
    RAWINPUTDEVICELIST devices[128]{};
    UINT count=128;
    UINT n=GetRawInputDeviceList(devices,&count,sizeof(devices[0]));
    if(n>128) return;
    for(UINT i=0;i<n;++i) {
        if(devices[i].dwType!=RIM_TYPEHID) continue;
        RID_DEVICE_INFO info{};
        UINT bytes=info.cbSize=sizeof(info);
        auto h=devices[i].hDevice;
        if(GetRawInputDeviceInfoW(h,RIDI_DEVICEINFO,&info,&bytes)==UINT_MAX ||
           info.hid.dwVendorId!=0x054c || info.hid.dwProductId!=0x0ce6 ||
           info.hid.usUsagePage!=1 || info.hid.usUsage!=5) continue;
        wchar_t path[1024]{};
        UINT len=1024;
        if(GetRawInputDeviceInfoW(h,RIDI_DEVICENAME,path,&len)==UINT_MAX) continue;
        file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,
                         OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
        if(file!=INVALID_HANDLE_VALUE) {logLine("Marina: DualSense reader opened.");return;}
    }
}
unsigned sample() {
    if(file==INVALID_HANDLE_VALUE) {
        auto now=GetTickCount64();
        if(now<retry) return 0;
        retry=now+2000;
        connect();
        if(file==INVALID_HANDLE_VALUE) return 0;
    }
    unsigned taps=0;
    for(int i=0;i<64;++i) {
        DWORD n=0;
        if(!pending) {
            io={};
            if(!ReadFile(file,report,sizeof(report),&n,&io)) {
                if(GetLastError()==ERROR_IO_PENDING) {pending=true;break;}
                close();return 0;
            }
        } else {
            if(!GetOverlappedResult(file,&io,&n,FALSE)) {
                if(GetLastError()==ERROR_IO_INCOMPLETE) break;
                close();return 0;
            }
            pending=false;
        }
        if(n!=packetSize || report[0]!=1) {
            logLine("Marina: unexpected DualSense USB report.");
            close();return 0;
        }
        unsigned next=decode(report,n);
        taps|=next&~held;
        held=next;
    }
    DWORD pid=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    return pid==GetCurrentProcessId()?held|taps:0;
}
}
