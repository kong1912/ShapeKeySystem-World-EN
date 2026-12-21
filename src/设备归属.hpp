#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include <memory>
#include <cstring>

namespace sks {
// GetDevice on a queue and on a buffer it allocates may expose different
// objects. Only use the live queue and the child we made through its device.
// A name, an adapter LUID or a GPU virtual address is not a device identity.
struct DeviceOwners {
    using Device=Microsoft::WRL::ComPtr<ID3D12Device>;
    enum class Match { None, Queue, Child };
    Device queueDevice,childDevice;
    // Diagnostic only. Neither a module test nor a vendor-specific interface
    // participates in the ownership decision.
    HMODULE mhwss{};
    static bool same(ID3D12Device* a,ID3D12Device* b) noexcept {
        if(!a||!b)return false;
        if(a==b)return true;
        Microsoft::WRL::ComPtr<IUnknown> x,y;
        return SUCCEEDED(a->QueryInterface(IID_PPV_ARGS(&x)))&&x&&
               SUCCEEDED(b->QueryInterface(IID_PPV_ARGS(&y)))&&y&&x.Get()==y.Get();
    }
    static Device owner(ID3D12DeviceChild* child) noexcept {
        Device d;
        if(!child||FAILED(child->GetDevice(IID_PPV_ARGS(&d))))return {};
        return d;
    }
    Match match(ID3D12DeviceChild* child) const noexcept {
        auto d=owner(child);
        if(!d)return Match::None;
        if(d.Get()==queueDevice.Get())return Match::Queue;
        if(d.Get()==childDevice.Get())return Match::Child;
        if(same(d.Get(),queueDevice.Get()))return Match::Queue;
        if(childDevice.Get()!=queueDevice.Get()&&same(d.Get(),childDevice.Get()))return Match::Child;
        return Match::None;
    }
    bool wrapped(IUnknown* object) const noexcept {
        if(!mhwss||!object)return false;
        const void* table=nullptr;
        std::memcpy(&table,object,sizeof(table));
        MEMORY_BASIC_INFORMATION info{};
        return VirtualQuery(table,&info,sizeof(info))&&info.AllocationBase==mhwss;
    }
};
}
