#pragma once
#include "版本.hpp"
#include "../third_party/WorldPluginHub/WorldPluginHub.h"
#include <atomic>
#include <cstdint>

namespace sks::platform {
#define SKS_UI_WIDE_INNER(s) L##s
#define SKS_UI_WIDE(s) SKS_UI_WIDE_INNER(s)
inline constexpr wchar_t version[]=SKS_UI_WIDE(SKS_VERSION);
#undef SKS_UI_WIDE
#undef SKS_UI_WIDE_INNER
inline constexpr char identity[]="world.shapekeys";
// The Hub owns its shortcuts. Only the standalone worker uses this binding.
inline constexpr int popupKeyId=1;
inline constexpr UINT popupKey=VK_NEXT; // Page Down
inline constexpr wchar_t popupKeyName[]=L"PgDn";
inline bool popupKeyMessage(const MSG& msg) noexcept {
    return !msg.hwnd&&msg.message==WM_HOTKEY&&msg.wParam==popupKeyId&&HIWORD(msg.lParam)==popupKey;
}
inline constexpr wchar_t displayName[]=L"形态键系统";
inline constexpr wchar_t rootClass[]=L"WorldShapeKeys.HubPage.v1";
inline constexpr wchar_t panelClass[]=L"WorldShapeKeysPanel";
inline constexpr int pending=100, native=101, fallback=102, pageFailed=103, retired=104, classFailed=105;
static_assert(sizeof(void*)==8&&sizeof(WphPluginV1)==64&&sizeof(WphApiV1)==24);

// The plugin is pinned for the life of the game. Registration belongs to the
// existing panel worker. The Hub calls back only on its UI thread. In particular
// neither the driver nor a game/render callback ever waits on a Hub request.
struct Registration {
    WphHandle handle{};
    uint64_t due{};
    int status=pending;
    bool final{};
    enum class Exit {none,returnToPopup,shutdown};
    std::atomic<bool> accepting{};
    std::atomic<Exit> exitReason{};
    bool leavingHub() const noexcept {return exitReason.load()!=Exit::none;}
    void stop() noexcept {accepting.store(false);exitReason.store(Exit::shutdown);}
    void recover() noexcept {
        accepting.store(false);
        // A pending process shutdown always wins over page failure.
        auto running=Exit::none;
        exitReason.compare_exchange_strong(running,Exit::returnToPopup);
    }
    bool allowShortcut() const noexcept {return standalone()&&exitReason.load()!=Exit::shutdown;}
    bool standalone() const noexcept {return !handle&&!accepting.load();}
    bool needsPoll(uint64_t now) const noexcept {
        return !final&&now>=due&&(!handle||leavingHub());
    }
    void poll(uint64_t now,const WphApiV1* api,WphCreatePage create,void* context) noexcept {
        if(!needsPoll(now))return;
        due=now+900;
        if(leavingHub()&&!handle){final=true;status=retired;return;}
        if(!api||api->abi!=WPH_ABI_V1||api->size<sizeof(WphApiV1)||
           !api->register_plugin||!api->unregister_plugin){
            if(!handle)status=fallback;
            return;
        }
        if(leavingHub()){
            auto result=api->unregister_plugin(handle);
            if(result==WPH_OK){handle=0;final=true;status=retired;}
            else{status=200+result;due=now+300;}
            return;
        }
        WphPluginV1 entry{};
        entry.size=sizeof(entry);entry.id=identity;entry.name=displayName;entry.version=version;
        entry.description=L"浏览装备形态键，预览表情、绑定原生动作或打开独立表情镜。";
        entry.context=context;entry.create_page=create;
        // Publish the prepared UI resources before the synchronous RPC.
        // Do not hold a model lock while the Hub services the request.
        WphHandle candidate{};
        accepting.store(true);
        auto result=api->register_plugin(&entry,&candidate);
        if(result==WPH_OK&&candidate){
            handle=candidate;status=native;due=now;
        }else{
            accepting.store(false);status=result==WPH_OK?WPH_ERROR:result;
            if(status!=WPH_NOT_READY&&status!=WPH_BUSY)final=true;
        }
    }
};
}
