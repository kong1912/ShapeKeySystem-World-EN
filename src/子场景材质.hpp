#pragma once
#include <bcrypt.h>
#include <array>
#include <string_view>
#pragma comment(lib,"bcrypt.lib")

// Original D3D11 RenderSubScene programs. No bytecode in the plugin or its package.
// This runs on the mirror's own device. Never submit to the main camera's command list.
namespace sks::mirror::subscene {
using Microsoft::WRL::ComPtr;
struct Digest {unsigned id;uint64_t offset;unsigned bytes;const char* hex;};
inline constexpr Digest catalog[]={
#include "子场景指纹.inc"
};
inline bool authentic(const Bytes& d,const char* expected){
    BCRYPT_ALG_HANDLE provider=nullptr;
    if(BCryptOpenAlgorithmProvider(&provider,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
    uint8_t hash[32]{};
    const auto code=BCryptHash(provider,nullptr,0,const_cast<PUCHAR>(d.data()),ULONG(d.size()),hash,32);
    BCryptCloseAlgorithmProvider(provider,0);
    if(code<0)return false;
    constexpr auto digits="0123456789abcdef";
    for(unsigned i=0;i<32;++i)if(expected[i*2]!=digits[hash[i]>>4]||expected[i*2+1]!=digits[hash[i]&15])return false;
    return true;
}
using Modules=std::array<Bytes,std::size(catalog)>;
inline bool programs(const fs::path& file,Modules& out){
    std::ifstream in(file,std::ios::binary);
    if(!in)return false;
    unsigned header[5]{};
    if(!in.read(reinterpret_cast<char*>(header),sizeof header)||header[0]!=0x20464453||header[1]!=8||
       header[3]!=45887||header[4]!=10425)return false;
    uint64_t table{};
    if(!in.seekg(72).read(reinterpret_cast<char*>(&table),8)||table!=2001488)return false;
    for(unsigned i=0;i<out.size();++i){
        auto& f=catalog[i];auto& bytes=out[i];
        uint64_t offset{};unsigned length{};
        if(!in.seekg(table+f.id*80u+16).read(reinterpret_cast<char*>(&offset),8)||
           !in.read(reinterpret_cast<char*>(&length),4)||offset!=f.offset||length!=f.bytes)return false;
        bytes.resize(length);
        if(!in.seekg(offset).read(reinterpret_cast<char*>(bytes.data()),length)||!authentic(bytes,f.hex))return false;
    }
    return true;
}
struct Material {
    int family=-1;
    unsigned vertex{},priority{};
    bool blend{},cullBack{};
    ComPtr<ID3D11Buffer> local,common;
    std::array<ID3D11ShaderResourceView*,22> resources{};
};
struct Kit {
    ComPtr<ID3D11VertexShader> vs[6];
    ComPtr<ID3D11InputLayout> layout[2];
    ComPtr<ID3D11PixelShader> ps[6];
    ComPtr<ID3D11ShaderResourceView> defaults[5];
    ComPtr<ID3D11RasterizerState> back,both,shadowState;
    ComPtr<ID3D11SamplerState> depthCompare;
    ComPtr<ID3D11PixelShader> shadowPixel;
    ComPtr<ID3D11DepthStencilView> shadowDepth;
    ComPtr<ID3D11ShaderResourceView> shadowMap;
    ComPtr<ID3D11Buffer> joints[slots];
    ComPtr<ID3D11ShaderResourceView> jointViews[slots];
    ComPtr<ID3D11Buffer> view,screen,time,model,rop,global,light,lights,probes,fog;
    bool ready=false;
    unsigned prepared{},submitted{},translucent{},casting{},lamps{};
    static constexpr unsigned cell=768,atlas=cell*2;
    std::string reason;
    static void need(HRESULT result,const char* what){if(FAILED(result))throw std::runtime_error(what);}
    static void input(ID3D11Device* dev,bool eight,const Bytes& binary,ID3D11InputLayout** layout){
        D3D11_INPUT_ELEMENT_DESC elements[11]{};
        UINT n=0;
        auto elem=[&](const char* name,DXGI_FORMAT fmt,unsigned stream,unsigned at,unsigned index=0u){
            elements[n++]={name,index,fmt,stream,at,D3D11_INPUT_PER_VERTEX_DATA,0};
        };
        elem("POSITION",DXGI_FORMAT_R32G32B32_FLOAT,0,0);
        elem("Normal",DXGI_FORMAT_R8G8B8A8_SNORM,1,0);
        elem("Tangent",DXGI_FORMAT_R8G8B8A8_SNORM,1,32);
        elem("UV_Primary",DXGI_FORMAT_R16G16_FLOAT,1,4);
        elem("UV_Secondary",DXGI_FORMAT_R16G16_FLOAT,1,36);
        elem("Weight",DXGI_FORMAT_R10G10B10A2_UNORM,1,44);
        if(eight)elem("Weight",DXGI_FORMAT_R8G8B8A8_UNORM,1,48,1);
        elem("Joint",DXGI_FORMAT_R8G8B8A8_UINT,1,8);
        if(eight)elem("Joint",DXGI_FORMAT_R8G8B8A8_UINT,1,12,1);
        elem("Color",DXGI_FORMAT_R8G8B8A8_UNORM,1,40);
        elem("PositionPF",DXGI_FORMAT_R32G32B32_FLOAT,0,0);
        need(dev->CreateInputLayout(elements,n,binary.data(),binary.size(),layout),"subscene vertex layout");
    }
    void open(ID3D11Device* dev,const fs::path& native){
        Modules code;
        if(!programs(asset(native,"system/shader/ShaderPackage",L".sdf"),code)&&
           !programs(asset(native,"pl/moon/SDF/moon_Shader",L".sdf"),code)){
            reason="no matching 421810 SDF";return;
        }
        for(unsigned i=0;i<6;i++){
            need(dev->CreateVertexShader(code[i].data(),code[i].size(),nullptr,&vs[i]),"subscene VS");
            if(i<2)input(dev,i!=0,code[i],&layout[i]);
        }
        for(unsigned i=0;i<6;i++)
            need(dev->CreatePixelShader(code[i+6].data(),code[i+6].size(),nullptr,&ps[i]),"subscene PS");
        constexpr unsigned fill[]={0,0xffffffff,0xffff8080,0xff808080,0xff0000ff};
        for(unsigned i=0;i<5;++i){
            D3D11_TEXTURE2D_DESC d{};d.Width=d.Height=d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
            d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            D3D11_SUBRESOURCE_DATA init{&fill[i],4,0};
            ComPtr<ID3D11Texture2D> tex;
            need(dev->CreateTexture2D(&d,&init,&tex),"null texture");
            need(dev->CreateShaderResourceView(tex.Get(),nullptr,&defaults[i]),"null view");
        }
        D3D11_RASTERIZER_DESC rs{};rs.CullMode=D3D11_CULL_BACK;rs.FillMode=D3D11_FILL_SOLID;rs.DepthClipEnable=TRUE;
        // The camera looks down -Z. MOD3's geometric normals agree with the
        // counterclockwise order of visible triangles. SubScene uses SV_IsFrontFace.
        rs.FrontCounterClockwise=TRUE;
        need(dev->CreateRasterizerState(&rs,&back),"subscene raster");
        rs.CullMode=D3D11_CULL_NONE;
        need(dev->CreateRasterizerState(&rs,&both),"two sided subscene");
        rs.DepthBias=-850;rs.SlopeScaledDepthBias=-1.8f;rs.DepthBiasClamp=-.0015f;
        need(dev->CreateRasterizerState(&rs,&shadowState),"subscene caster");
        D3D11_SAMPLER_DESC cmp{};
        cmp.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;cmp.ComparisonFunc=D3D11_COMPARISON_GREATER_EQUAL;
        cmp.AddressU=cmp.AddressV=cmp.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;cmp.MaxLOD=D3D11_FLOAT32_MAX;
        need(dev->CreateSamplerState(&cmp,&depthCompare),"subscene shadow sampler");
        need(dev->CreatePixelShader(CasterPS,sizeof CasterPS,nullptr,&shadowPixel),"shadow coverage");
        for(unsigned i=0;i<slots;i++){
            D3D11_BUFFER_DESC d{};d.ByteWidth=boneLimit*48;d.Usage=D3D11_USAGE_DEFAULT;
            d.BindFlags=D3D11_BIND_SHADER_RESOURCE;d.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
            d.StructureByteStride=16;
            need(dev->CreateBuffer(&d,nullptr,&joints[i]),"joint buffer");
            D3D11_SHADER_RESOURCE_VIEW_DESC v{};v.Format=DXGI_FORMAT_UNKNOWN;
            v.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;v.Buffer.NumElements=boneLimit*3;
            need(dev->CreateShaderResourceView(joints[i].Get(),&v,&jointViews[i]),"joint view");
        }
        view=constant(dev,1072);screen=constant(dev,112);time=constant(dev,80);
        model=constant(dev,192);rop=constant(dev,48);global=constant(dev,32);
        light=constant(dev,304);lights=constant(dev,57344);probes=constant(dev,336);fog=constant(dev,160);
        ready=true;
    }
    static ComPtr<ID3D11Buffer> constant(ID3D11Device* dev,unsigned size,const void* data=nullptr){
        D3D11_BUFFER_DESC d{};d.ByteWidth=size;d.Usage=data?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        ComPtr<ID3D11Buffer> buffer;D3D11_SUBRESOURCE_DATA init{data};
        need(dev->CreateBuffer(&d,data?&init:nullptr,&buffer),"subscene constant buffer");
        return buffer;
    }
    template<class Load> void prepare(ID3D11Device* dev,Material& mat,const Layers& l,bool eight,Load load){
        int type=l.shaderIndex();
        if(type<0||!ready)return;
        auto& views=mat.resources;
        auto bind=[&](unsigned slot,unsigned hash,int def=0){
            auto it=l.bindings.find(hash);
            if(it!=l.bindings.end()){
                auto& name=it->second;
                if(name.starts_with("Assets\\default_tex\\")){
                    if(name.ends_with("null_white"))def=1;
                    if(name.ends_with("null_NM"))def=2;
                    if(name.ends_with("null_gray_LIN"))def=3;
                }else if(!name.empty()){
                    views[slot]=load(name);return;
                }
            }
            views[slot]=defaults[def].Get();
        };
        if(type==0){
            bind(11,0x52ad9000,1);bind(12,0xc2545000,2);bind(13,0x76826000);bind(14,0x93fa6000,4);
            bind(15,0xe0cc0000,2);bind(16,0xb8bbd000);bind(17,0xe4238000,3);
            bind(18,0x12d4a000);bind(19,0x4c367000);bind(20,0x435e0000);bind(21,0x6ef0f000,3);
        }else if(type==1){
            bind(9,0x52ad9000,1);bind(10,0xc2545000,2);bind(11,0x76826000);
            bind(12,0x93fa6000,4);bind(13,0x620ab000);
        }else if(type==2){
            bind(9,0x52ad9000,1);bind(10,0x76826000);bind(11,0x90dd9000,2);bind(12,0x55b9a000,1);
        }else{
            bind(11,0x52ad9000,1);bind(12,0xc2545000,2);bind(13,0x76826000);
            bind(14,0x93fa6000,4);bind(15,0xe0cc0000,2);bind(17,0x90dd9000,2);bind(18,0x365d3000,1);
        }
        mat.local=constant(dev,l.block,l.local.data());
        mat.common=constant(dev,32,l.common.data());
        mat.blend=l.translucent();mat.cullBack=l.cullBack();
        mat.priority=l.order&15;
        mat.vertex=(type==0?0u:type==2?4u:2u)+eight;
        mat.family=type;
        ++prepared;
    }
    void vertex(ID3D11DeviceContext* ctx,const Material& m,unsigned slot){
        ctx->IASetInputLayout(layout[m.vertex&1].Get());
        ctx->VSSetShader(vs[m.vertex].Get(),nullptr,0);
        ID3D11ShaderResourceView* srv[]={jointViews[slot].Get(),jointViews[slot].Get()};
        ctx->VSSetShaderResources(0,2,srv);
        if(m.family==2)ctx->VSSetShaderResources(8,1,defaults[0].GetAddressOf());
        ID3D11Buffer* vc[]={view.Get(),screen.Get(),time.Get(),model.Get(),m.family==0?m.local.Get():probes.Get(),
                            light.Get(),m.family==2?m.local.Get():nullptr};
        ctx->VSSetConstantBuffers(0,UINT(std::size(vc)),vc);
    }
    void bind(ID3D11DeviceContext* ctx,const Material& m,unsigned slot,ID3D11ShaderResourceView* depth,ID3D11ShaderResourceView* opaque){
        vertex(ctx,m,slot);
        ctx->PSSetShader(ps[m.family+(!m.blend&&m.family<2?4:0)].Get(),nullptr,0);
        auto resources=m.resources;
        if(casting&&m.family!=2)resources[m.family==1?2:m.family==0?3:4]=shadowMap.Get();
        if(m.blend){
            if(m.family==0||m.family==2)resources[0]=depth;
            if(m.family==3){resources[0]=opaque;resources[1]=depth;}
        }
        ctx->PSSetShaderResources(0,UINT(resources.size()),resources.data());
        ID3D11Buffer* pc[]={view.Get(),screen.Get(),time.Get(),model.Get(),rop.Get(),global.Get(),
                            light.Get(),lights.Get(),fog.Get(),m.common.Get(),m.local.Get()};
        if(m.family)for(unsigned i=5;i<10;i++)pc[i]=pc[i+1];
        ctx->PSSetConstantBuffers(0,UINT(std::size(pc)),pc);
        ++submitted;translucent+=m.blend;
    }
};
} // namespace sks::mirror::subscene
