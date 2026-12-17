struct ExitHold {
    ULONGLONG start=0;
    bool held=false;
    bool update(bool down,ULONGLONG now) {
        if(!down) {held=false;return false;}
        if(!held) {held=true;start=now;}
        return now-start>=3000;
    }
};
