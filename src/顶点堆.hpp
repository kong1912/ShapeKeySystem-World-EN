// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <d3d12.h>
#include <string>
#include <dxgi1_4.h>
#include <wrl/client.h>
#pragma comment(lib,"dxgi.lib")

namespace sks {
// Only legacy DEFAULT buffers may ever be a game-owned copy destination.
// On a DIRECT queue a vertex buffer is a copy source via GENERIC_READ or
// buffer decay/promotion between ExecuteCommandLists. No Map or barriers
// on game memory. This classification never grants access to a different device.
enum class VertexAccess { Reject, Default, SourceOnly };
// Diagnostics only. Resolve the adapter by the queue device's LUID, never by
// enumeration order. A missing feature query must not affect access policy.
inline std::string vertexArchitecture(ID3D12Device* device){
    using Microsoft::WRL::ComPtr;
    D3D12_FEATURE_DATA_ARCHITECTURE a{};
    const auto result=device->CheckFeatureSupport(D3D12_FEATURE_ARCHITECTURE,&a,sizeof(a));
    std::string text="vertex-adapter node=0 UMA=";
    text+=SUCCEEDED(result)?(a.UMA?"1":"0"):"unknown";
    text+=" CacheCoherentUMA=";
    text+=SUCCEEDED(result)?(a.CacheCoherentUMA?"1":"0"):"unknown";
    ComPtr<IDXGIFactory4> f;ComPtr<IDXGIAdapter1> adapter;DXGI_ADAPTER_DESC1 data{};
    char name[512]{};
    if(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&f)))&&f&&
       SUCCEEDED(f->EnumAdapterByLuid(device->GetAdapterLuid(),IID_PPV_ARGS(&adapter)))&&adapter&&
       SUCCEEDED(adapter->GetDesc1(&data))){
        data.Description[127]=0;
        WideCharToMultiByte(CP_UTF8,0,data.Description,-1,name,sizeof(name),nullptr,nullptr);
    }
    return text+" adapter="+(name[0]?name:"unknown");
}
inline constexpr unsigned gpuUploadType=5; // Also build with older Windows SDKs.
inline const char* heapLabel(unsigned t){
    switch(t){
    case D3D12_HEAP_TYPE_DEFAULT:return "DEFAULT";
    case D3D12_HEAP_TYPE_UPLOAD:return "UPLOAD";
    case D3D12_HEAP_TYPE_READBACK:return "READBACK";
    case D3D12_HEAP_TYPE_CUSTOM:return "CUSTOM";
    case gpuUploadType:return "GPU_UPLOAD";
    default:return "UNKNOWN";
    }
}
struct VertexPolicy {
    VertexAccess access=VertexAccess::Reject;
    const char* reason="unsupported vertex heap type";
};
inline VertexPolicy vertexPolicy(const D3D12_HEAP_PROPERTIES& h,D3D12_HEAP_FLAGS flags,
                                 const D3D12_RESOURCE_DESC& d,UINT queueNode){
    using enum VertexAccess;
    if(d.Dimension!=D3D12_RESOURCE_DIMENSION_BUFFER||!d.Width||d.Layout!=D3D12_TEXTURE_LAYOUT_ROW_MAJOR||
       d.Format!=DXGI_FORMAT_UNKNOWN||d.Height!=1||d.DepthOrArraySize!=1||d.MipLevels!=1||d.SampleDesc.Count!=1)
        return {Reject,"invalid vertex description"};
    if((flags&(D3D12_HEAP_FLAG_DENY_BUFFERS|D3D12_HEAP_FLAG_HARDWARE_PROTECTED|D3D12_HEAP_FLAG_SHARED_CROSS_ADAPTER))||
       (d.Flags&(D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER|D3D12_RESOURCE_FLAG_RAYTRACING_ACCELERATION_STRUCTURE)))
        return {Reject,"incompatible vertex heap flags"};
    // Transfer staging and instance buffers are created on node zero.
    if((queueNode&&queueNode!=1)||(h.VisibleNodeMask&&!(h.VisibleNodeMask&1)))
        return {Reject,"vertex heap node mismatch"};
    switch(unsigned(h.Type)){
    case D3D12_HEAP_TYPE_DEFAULT:return {Default,nullptr};
    case D3D12_HEAP_TYPE_UPLOAD:
    case gpuUploadType:return {SourceOnly,nullptr};
    case D3D12_HEAP_TYPE_READBACK:return {Reject,"readback heap cannot be a vertex source"};
    case D3D12_HEAP_TYPE_CUSTOM:
        if((h.MemoryPoolPreference==D3D12_MEMORY_POOL_L0||h.MemoryPoolPreference==D3D12_MEMORY_POOL_L1)&&
           (h.CPUPageProperty==D3D12_CPU_PAGE_PROPERTY_NOT_AVAILABLE||
            h.CPUPageProperty==D3D12_CPU_PAGE_PROPERTY_WRITE_COMBINE||
            h.CPUPageProperty==D3D12_CPU_PAGE_PROPERTY_WRITE_BACK))
            return {SourceOnly,nullptr};
        return {Reject,"unsupported custom vertex heap"};
    default:return {};
    }
}
}
