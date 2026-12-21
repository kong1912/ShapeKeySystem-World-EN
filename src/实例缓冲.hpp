#pragma once
#include "模型部位.hpp"
#include "顶点缓冲.hpp"
#include "角色场景.hpp"
#include "绘制寿命.hpp"
#include <atomic>

namespace sks::instance {
// COM ownership follows the source allocation. Only the shape worker can loan
// a retired entry. A live route, saved draw callback, or uncertain GPU use wins
// over memory pressure. Never redirect a different actor into an active buffer.
class __declspec(uuid("8e6f9a21-5571-40eb-a8b7-13fc028dda86")) Views final : public IUnknown {
    struct Entry {
        ActorRef ref;unsigned slot;size_t bytes;
        std::shared_ptr<DrawUse> use;
        uint64_t assigned{};
    };
    std::atomic<ULONG> refs{1};
    std::vector<Entry> views;
    std::shared_ptr<StampPage> page;
    uint64_t turn{};
    bool attempted{},churn{};
    void tryPage(Transfer& gpu){
        if(attempted)return;
        attempted=true;
        D3D12_FEATURE_DATA_D3D12_OPTIONS3 feature{};
        if(FAILED(gpu.device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS3,&feature,sizeof(feature)))||
            !(feature.WriteBufferImmediateSupportFlags&D3D12_COMMAND_LIST_SUPPORT_FLAG_DIRECT))return;
        try{
            auto p=std::make_shared<StampPage>();
            auto readback=gpu.buffer(StampPage::bytes,D3D12_HEAP_TYPE_READBACK);
            if(p->open(gpu.device.Get(),readback.Get()))page=std::move(p);
        }catch(const std::exception&){/* conservative source lifetime without tracking */}
    }
    ~Views()=default;
public:
    static constexpr size_t limit=128ull<<20;
    static inline auto& allocated=DrawUse::reserved;
    static inline std::atomic<size_t> high{};
    static inline std::atomic<uint64_t> recycled{},denied{},loans{};
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override{
        auto n=--refs;if(!n)delete this;return n;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{
        if(!out)return E_POINTER;*out=nullptr;
        if(id!=__uuidof(IUnknown)&&id!=__uuidof(Views))return E_NOINTERFACE;
        *out=static_cast<IUnknown*>(this);AddRef();return S_OK;
    }
    static ComPtr<ID3D12Resource> acquire(Transfer& gpu,ID3D12Resource* source,const ActorRef& actor,unsigned slot,
                                         size_t bytes,uint64_t generation,std::shared_ptr<DrawUse>& use){
        check(source&&actor.actor&&slot<modelSlots&&bytes&&bytes<=limit,"invalid instance view");
        ComPtr<Views> set;ComPtr<IUnknown> saved;
        UINT n=sizeof(IUnknown*);
        auto status=source->GetPrivateData(__uuidof(Views),&n,saved.GetAddressOf());
        if(status==DXGI_ERROR_NOT_FOUND){
            set.Attach(new Views());
            dx(source->SetPrivateDataInterface(__uuidof(Views),set.Get()),"retain private vertex buffers");
        }else{
            dx(status,"instance views");
            check(n==sizeof(IUnknown*)&&saved,"instance view tag");
            dx(saved.As(&set),"instance view interface");
        }
        const size_t aligned=(bytes+65535)&~size_t(65535);
        const auto t=++set->turn;
        Entry* best=nullptr;
        for(auto& v:set->views){
            if(v.slot!=slot||v.bytes!=aligned||v.use.use_count()!=1)continue;
            // Never reuse based on slot/actor equality alone, even on re-entry.
            if(!v.use->complete(gpu.queue.Get(),generation)){
                if(v.use->pinned.load())set->churn=true;
                continue;
            }
            if(v.ref==actor){best=&v;continue;}
            if(!best&&t-v.assigned>1)best=&v;
        }
        if(best){
            ++recycled;use=best->use;use->assign();best->ref=actor;best->assigned=t;
            return use->vertex;
        }
        if(allocated.load()>limit-aligned){++denied;throw std::runtime_error("instance memory limit");}
        auto view=gpu.buffer(aligned,D3D12_HEAP_TYPE_DEFAULT);
        use=std::make_shared<DrawUse>();use->queueId=uintptr_t(gpu.queue.Get());use->deviceEpoch=generation;
        // Keep the common two-player case free of extra native commands.
        auto index=set->views.size();
        // A full but stable lobby doesn't need per-draw markers. Start only
        // once a drawn owner has actually retired from this source.
        if(set->churn&&index>=3&&index<StampPage::lanes){
            set->tryPage(gpu);use->page=set->page;use->offset=static_cast<UINT>(index)*StampPage::ring;
        }
        use->vertex=view; // keep the VA valid for a callback holding a retired binding
        set->views.push_back({actor,slot,aligned,use,t});use->charged=aligned;++loans;
        auto total=allocated.fetch_add(aligned)+aligned;
        if(total>high.load())high=total;
        return view;
    }
};
}
