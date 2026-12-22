// SPDX-License-Identifier: GPL-3.0-only
void vertexPolicyTest(){
    using enum VertexAccess;
    D3D12_RESOURCE_DESC d{};
    d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    d.Width=4096;d.Height=d.DepthOrArraySize=d.MipLevels=d.SampleDesc.Count=1;
    D3D12_HEAP_PROPERTIES h{};h.CreationNodeMask=h.VisibleNodeMask=1;
    auto expect=[&](unsigned type,VertexAccess access,UINT node=0,D3D12_HEAP_FLAGS flags=D3D12_HEAP_FLAG_NONE){
        h.Type=D3D12_HEAP_TYPE(type);
        const auto result=vertexPolicy(h,flags,d,node);
        check(result.access==access&&bool(result.reason)==(access==Reject),"vertex access or rejection reason");
    };
    expect(D3D12_HEAP_TYPE_DEFAULT,Default);
    expect(D3D12_HEAP_TYPE_UPLOAD,SourceOnly);
    expect(gpuUploadType,SourceOnly);
    expect(D3D12_HEAP_TYPE_READBACK,Reject);
    expect(39,Reject);
    expect(D3D12_HEAP_TYPE_CUSTOM,Reject);
    // Observed on UMA. Device vendor and outfit are deliberately not inputs.
    h.CPUPageProperty=D3D12_CPU_PAGE_PROPERTY_WRITE_COMBINE;h.MemoryPoolPreference=D3D12_MEMORY_POOL_L0;
    expect(D3D12_HEAP_TYPE_CUSTOM,SourceOnly);
    expect(D3D12_HEAP_TYPE_CUSTOM,Reject,2);
    expect(D3D12_HEAP_TYPE_CUSTOM,Reject,1,D3D12_HEAP_FLAG_HARDWARE_PROTECTED);
    expect(D3D12_HEAP_TYPE_CUSTOM,Reject,1,D3D12_HEAP_FLAG_SHARED_CROSS_ADAPTER);
    h.VisibleNodeMask=2;expect(D3D12_HEAP_TYPE_CUSTOM,Reject);
    h.VisibleNodeMask=1;h.CPUPageProperty=D3D12_CPU_PAGE_PROPERTY_WRITE_BACK;
    expect(D3D12_HEAP_TYPE_CUSTOM,SourceOnly,1);
    h.CPUPageProperty=D3D12_CPU_PAGE_PROPERTY_NOT_AVAILABLE;h.MemoryPoolPreference=D3D12_MEMORY_POOL_L1;
    expect(D3D12_HEAP_TYPE_CUSTOM,SourceOnly);
    h.MemoryPoolPreference=D3D12_MEMORY_POOL_UNKNOWN;expect(D3D12_HEAP_TYPE_CUSTOM,Reject);
    d.Width=0;expect(D3D12_HEAP_TYPE_DEFAULT,Reject);
    d.Width=4096;d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;expect(D3D12_HEAP_TYPE_UPLOAD,Reject);
}
