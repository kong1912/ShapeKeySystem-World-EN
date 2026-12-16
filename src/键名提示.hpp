#pragma once
#include <commctrl.h>
namespace sks::labels {
// Only the two key lists opt into row tracking. Keep the string alive until
// the next TTN_GETDISPINFO; the owner may be embedded in another window.
struct Tooltip {
    HWND window{};
    int last=-1;
    W content;
    static int row(HWND list){
        POINT pt{};GetCursorPos(&pt);ScreenToClient(list,&pt);
        auto pos=SendMessageW(list,LB_ITEMFROMPOINT,0,MAKELPARAM(pt.x,pt.y));
        RECT bounds{};
        return !HIWORD(pos)&&SendMessageW(list,LB_GETITEMRECT,LOWORD(pos),LPARAM(&bounds))!=LB_ERR&&
            PtInRect(&bounds,pt)?int(LOWORD(pos)):-1;
    }
    static LRESULT CALLBACK track(HWND h,UINT m,WPARAM a,LPARAM b,UINT_PTR id,DWORD_PTR ref){
        auto& self=*reinterpret_cast<Tooltip*>(ref);
        if(m==WM_MOUSEMOVE||m==WM_MOUSEWHEEL||m==LB_RESETCONTENT){
            int next=m==WM_MOUSEMOVE?row(h):-1;
            if(self.last!=next){self.last=next;SendMessageW(self.window,TTM_POP,0,0);}
        }
        if(m==WM_NCDESTROY)RemoveWindowSubclass(h,track,id);
        return DefSubclassProc(h,m,a,b);
    }
    void attach(HWND owner,HWND list,HWND existing=nullptr){
        window=existing?existing:CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
            CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,owner,nullptr,nullptr,nullptr);
        if(!window)return;
        TOOLINFOW ti{sizeof(ti)};ti.hwnd=owner;ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS|TTF_TRANSPARENT;
        ti.uId=reinterpret_cast<UINT_PTR>(list);ti.lpszText=LPSTR_TEXTCALLBACKW;
        SendMessageW(window,TTM_ADDTOOLW,0,LPARAM(&ti));
        SendMessageW(window,TTM_SETMAXTIPWIDTH,0,540);
        SetWindowSubclass(list,track,718,DWORD_PTR(this));
    }
    template<class Text> bool notify(LPARAM param,HWND list,Text make){
        auto info=reinterpret_cast<NMTTDISPINFOW*>(param);
        if(info->hdr.code!=TTN_GETDISPINFOW||info->hdr.idFrom!=UINT_PTR(list))return false;
        auto i=row(list);content=i<0?W{}:make(size_t(i));
        info->lpszText=content.data();return true;
    }
};
}
