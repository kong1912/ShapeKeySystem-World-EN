#pragma once
#include <algorithm>
namespace sks::mirror::layout {
// Initial placement is relative to the game client, including border/title bar
// offsets. An explicitly dragged window may still be placed outside that client.
inline RECT client(HWND game){
    RECT r{};POINT origin{};
    if(GetClientRect(game,&r)&&r.right>0&&r.bottom>0&&ClientToScreen(game,&origin)){
        OffsetRect(&r,origin.x,origin.y);return r;
    }
    GetWindowRect(game,&r);return r;
}
inline int initialDpi(int requested,RECT g,RECT monitor,int panelWidth,int advancedHeight){
    int w=g.right-g.left,h=g.bottom-g.top;
    if(w<880||h<490||(w>=monitor.right-monitor.left-8&&h>=monitor.bottom-monitor.top-8))return requested;
    // A windowed game shares the monitor. Keep room for both panes and the
    // expanded controls. Leave fullscreen and very small launch splash screens alone.
    return std::min({requested,std::max(72,(w-8)*96/(panelWidth+418+56)),
                     std::max(72,(h-12)*96/advancedHeight)});
}
inline int topWithin(RECT g,RECT work,int y,int h){
    const int low=std::max(g.top,work.top),high=std::min(g.bottom,work.bottom)-h;
    if(high>=low)return std::clamp(y,low,high);
    return std::max<int>(work.top,std::min<int>(y,work.bottom-h));
}
}
