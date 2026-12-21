#pragma once
#include "表情镜同步.hpp"
#include <d3d11.h>
#include <wrl/client.h>
#include "星盘着色器.inc"
#include "装备模型读取.hpp"
#include "子场景材质.hpp"
#include <deque>
#pragma comment(lib,"d3d11.lib")
namespace sks::mirror {
using Microsoft::WRL::ComPtr;
inline void dxcheck(HRESULT hr,const char* label){
    if(FAILED(hr))throw std::runtime_error(std::string(label)+" HRESULT="+std::to_string(unsigned(hr)));
}
struct Palette {
    float m[boneLimit][3][4];
};
struct Camera {
    int view=0;
    float yaw=0,pitch=0,zoom=1,offsetX=0,offsetY=0;
    void turn(float dx,float dy){
        yaw=std::remainder(yaw+dx,360.f);pitch=std::clamp(pitch+dy,-28.f,28.f);
    }
    void scale(float f){zoom=std::clamp(zoom*f,.6f,3.8f);}
    void shift(float x,float y){
        offsetX=std::clamp(offsetX+x/zoom,-1.4f,1.4f);
        offsetY=std::clamp(offsetY-y/zoom,-1.4f,1.4f);
    }
    void center(){offsetX=offsetY=0;zoom=1;}
    void reset(){yaw=pitch=0;center();}
    // Opening the panel can explicitly reload resources with the very same set of equipped parts.
    // Retain user pan and focal length but never carry over mesh or pose objects.
    void reframe(const Outfit* previous,const Outfit& next){
        bool same=previous!=nullptr;
        for(unsigned i=0;i<slots&&same;i++){
            const auto& a=previous->pieces[i];const auto& b=next.pieces[i];
            same=a.path==b.path&&a.bones==b.bones&&a.rows==b.rows;
        }
        if(!same)center();
    }
};
struct Uniforms {float spin[4],lens[4],frame[4],info[4];};
static_assert(sizeof(Palette)==12288);
struct Bounds {
    unsigned bone{};
    Vec3 lo{1e6f,1e6f,1e6f},hi{-1e6f,-1e6f,-1e6f};
    void add(const Vec3& p){
        for(int i=0;i<3;i++){lo[i]=std::min(lo[i],p[i]);hi[i]=std::max(hi[i],p[i]);}
    }
};
struct Geometry {
    std::vector<Bounds> bounds;
    ComPtr<ID3D11Buffer> positions,appearance,indices;
    unsigned size{},kind{},texture{},classicTexture{},slot{},row{};
    std::array<unsigned,5> layers{};
    subscene::Material material;
    bool eight=false;
    unsigned effects{};
    // Lower five bits identify bound texture layers. Higher bits describe local effect families.
    enum Effect : unsigned { Fin=32, Orbit=64, Skirt=128, Heart=256, Translucent=512, Caustic=1024, Flow=2048, Ice=4096 };
    bool visible=true,fallback=true;
};
struct Pipeline {ComPtr<ID3D11VertexShader> vs;ComPtr<ID3D11PixelShader> ps;};
struct Renderer {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    Pipeline model,sky,depth,quad,luminous,scatter;
    ComPtr<ID3D11RenderTargetView> glowView[2];
    ComPtr<ID3D11ShaderResourceView> glowImage[2];
    ComPtr<ID3D11SamplerState> edge;
    subscene::Kit scene;
    bool preferScene=true,activeScene=false,hdrTarget=false,lightBackdrop=false;
    std::vector<Geometry*> layers;
    ComPtr<ID3D11SamplerState> regular,comparison,anisotropic;
    ComPtr<ID3D11InputLayout> input;
    ComPtr<ID3D11Buffer> constants;
    ComPtr<ID3D11DepthStencilView> depthView,shadowView,depthRead;
    ComPtr<ID3D11ShaderResourceView> volumeDepth,background;
    ComPtr<ID3D11Texture2D> refraction;
    ComPtr<ID3D11DepthStencilState> reverseZ,reverseRead;
    ComPtr<ID3D11ShaderResourceView> shadow,hiImage;
    ComPtr<ID3D11RenderTargetView> hiView,outputView;
    ComPtr<IDXGISurface1> surface;
    std::map<std::string,unsigned> colorTable;
    std::vector<ComPtr<ID3D11ShaderResourceView>> colors,classicColors;
    std::deque<Geometry> meshes;
    std::array<Skeleton,slots> rig;
    std::array<ComPtr<ID3D11Buffer>,slots> palettes;
    std::array<Palette,slots> bones{},sceneBones{};
    Bind poseWorld{};
    bool lit=false;
    unsigned liveCount{},gameClock{},liveFrame{};
    std::array<std::bitset<rowLimit>,slots> visible{};
    ComPtr<ID3D11RasterizerState> front,project;
    ComPtr<ID3D11BlendState> transparent;
    ComPtr<ID3D11DepthStencilState> noWrite;
    unsigned drawn{},missing{},loaded{},textureBytes{},vertices{},triangles{};
    uint64_t change{};
    std::wstring label;
    struct Stream {
        KeyedMesh key;
        Geometry* mesh{};
        std::shared_ptr<const Points> last;
        std::vector<Appearance> dynamicAppearance;
        std::shared_ptr<const std::vector<uint64_t>> lastShading;
    };
    std::vector<Stream> morphs;
    unsigned mappedShapes=0;
    bool software=false;
    unsigned width=0,height=0;

    template<class V,class P> void program(Pipeline& x,const V& v,const P& p){
        dxcheck(device->CreateVertexShader(v,sizeof(v),nullptr,&x.vs),"VS");
        dxcheck(device->CreatePixelShader(p,sizeof(p),nullptr,&x.ps),"PS");
    }
    void pipeline(const Pipeline& x){
        ctx->VSSetShader(x.vs.Get(),nullptr,0);ctx->PSSetShader(x.ps.Get(),nullptr,0);
    }
    ComPtr<ID3D11Buffer> buffer(const void* data,UINT bytes,UINT bind,bool dynamic=false){
        ComPtr<ID3D11Buffer> ptr;
        D3D11_BUFFER_DESC d{};d.BindFlags=bind;d.ByteWidth=bytes;
        d.Usage=dynamic?D3D11_USAGE_DYNAMIC:data?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DEFAULT;
        if(dynamic)d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        D3D11_SUBRESOURCE_DATA initial{data};
        dxcheck(device->CreateBuffer(&d,data?&initial:nullptr,&ptr),"buffer");return ptr;
    }
    ComPtr<ID3D11Texture2D> target(unsigned w,unsigned h,DXGI_FORMAT fmt,UINT flags,UINT misc=0){
        D3D11_TEXTURE2D_DESC d{};d.Width=w;d.Height=h;d.Format=fmt;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
        d.BindFlags=flags;d.MiscFlags=misc;
        ComPtr<ID3D11Texture2D> p;
        dxcheck(device->CreateTexture2D(&d,nullptr,&p),"target");return p;
    }
    unsigned albedo(const fs::path& native,const std::string& path,bool auxiliary=false,bool keyed=false){
        if(auto p=colorTable.find(path);p!=colorTable.end())return p->second;
        check(colors.size()<112,"texture count");
        auto file=asset(native,path,L".tex");
        auto bytes=readModelFile(file);
        auto levels=at<unsigned>(bytes,20),w=at<unsigned>(bytes,24),h=at<unsigned>(bytes,28);
        auto fmt=at<unsigned>(bytes,36);
        check(at<unsigned>(bytes,0)==5784916&&at<unsigned>(bytes,4)==16&&at<unsigned>(bytes,16)==2&&at<unsigned>(bytes,32)==1&&
              w&&h&&w<=16384&&h<=16384&&levels>0&&levels<=16,"unsupported TEX");
        DXGI_FORMAT linear=DXGI_FORMAT_UNKNOWN,srgb=DXGI_FORMAT_UNKNOWN,shared=DXGI_FORMAT_UNKNOWN;
        unsigned unit=16,block=4;
        switch(fmt){
        case 1:linear=DXGI_FORMAT_R32G32B32A32_FLOAT;block=1;break;
        case 2:linear=DXGI_FORMAT_R16G16B16A16_FLOAT;block=1;unit=8;break;
        case 9:srgb=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;shared=DXGI_FORMAT_R8G8B8A8_TYPELESS;[[fallthrough]];
        case 7:linear=DXGI_FORMAT_R8G8B8A8_UNORM;block=1;unit=4;break;
        case 19:linear=DXGI_FORMAT_R8G8_UNORM;block=1;unit=2;break;
        case 23:srgb=DXGI_FORMAT_BC1_UNORM_SRGB;shared=DXGI_FORMAT_BC1_TYPELESS;[[fallthrough]];
        case 22:linear=DXGI_FORMAT_BC1_UNORM;unit=8;break;
        case 24:linear=DXGI_FORMAT_BC4_UNORM;unit=8;break;
        case 26:linear=DXGI_FORMAT_BC5_UNORM;break;
        case 28:linear=DXGI_FORMAT_BC6H_UF16;break;
        case 29:linear=DXGI_FORMAT_BC6H_SF16;break;
        case 31:srgb=DXGI_FORMAT_BC7_UNORM_SRGB;shared=DXGI_FORMAT_BC7_TYPELESS;[[fallthrough]];
        case 30:linear=DXGI_FORMAT_BC7_UNORM;break;
        default:throw std::runtime_error("unsupported TEX format");
        }
        // Prioritise the actual morph stream, independent of mod names. Keep
        // headroom for effects even on outfits with many different base maps.
        unsigned maxDim=auxiliary?(fmt==2?512:1024):keyed?4096:1024;
        if(!auxiliary&&!keyed&&textureBytes<(32u<<20)&&srgb)maxDim=2048;
        unsigned first=0;while(first+1<levels&&std::max(w,h)>>first>maxDim)first++;
        D3D11_TEXTURE2D_DESC d{};d.Width=std::max(1u,w>>first);d.Height=std::max(1u,h>>first);
        d.MipLevels=levels-first;d.ArraySize=d.SampleDesc.Count=1;
        d.Format=srgb?(software?srgb:shared):linear;
        d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        d.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA mip[16]{};unsigned total=0;
        for(unsigned i=0;i<d.MipLevels;i++){
            auto off=at<uint64_t>(bytes,184+8*(first+i));
            unsigned x=std::max(1u,d.Width>>i),y=std::max(1u,d.Height>>i);
            unsigned pitch=unit*((x+block-1)/block);
            uint64_t length=uint64_t(pitch)*((y+block-1)/block);
            check(length<=(240u<<20),"TEX mip limit");
            unsigned size=unsigned(length);
            check(off<=bytes.size()&&size<=bytes.size()-off&&size<=(240u<<20)-textureBytes-total,"TEX bounds");
            mip[i]={bytes.data()+off,pitch,size};total+=size;
        }
        ComPtr<ID3D11Texture2D> texture;
        dxcheck(device->CreateTexture2D(&d,mip,&texture),"gear texture");
        // One allocation, two interpretations. In 0.8.5 the shader consumes encoded
        // sRGB colour directly, and only samples float auxiliaries up to 256px.
        D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
        sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
        sd.Format=srgb?srgb:linear;
        sd.Texture2D.MipLevels=d.MipLevels;
        ComPtr<ID3D11ShaderResourceView> view,classic;
        dxcheck(device->CreateShaderResourceView(texture.Get(),&sd,&view),"gear view");
        if(srgb||(fmt==2&&std::max(d.Width,d.Height)>256&&d.MipLevels>1)){
            if(srgb)sd.Format=linear;
            else{++sd.Texture2D.MostDetailedMip;--sd.Texture2D.MipLevels;}
            // In the software driver a second view can fault inside D3D10Warp.
            // Keep the same sampling range using a separate typed allocation there.
            if(software){
                auto start=sd.Texture2D.MostDetailedMip;
                auto alt=d;alt.Format=sd.Format;alt.MipLevels=sd.Texture2D.MipLevels;
                alt.Width=std::max(1u,d.Width>>start);alt.Height=std::max(1u,d.Height>>start);
                for(unsigned i=start;i<d.MipLevels;++i){
                    check(mip[i].SysMemSlicePitch<=(240u<<20)-textureBytes-total,"TEX budget");
                    total+=mip[i].SysMemSlicePitch;
                }
                ComPtr<ID3D11Texture2D> duplicate;
                dxcheck(device->CreateTexture2D(&alt,mip+start,&duplicate),"software classic texture");
                dxcheck(device->CreateShaderResourceView(duplicate.Get(),nullptr,&classic),"software classic view");
            }else dxcheck(device->CreateShaderResourceView(texture.Get(),&sd,&classic),"classic view");
        }else classic=view;
        classicColors.push_back(classic);
        auto index=unsigned(colors.size());colors.push_back(view);colorTable.emplace(path,index);textureBytes+=total;return index;
    }
    unsigned plainTexture(){
        constexpr auto name="";
        if(auto p=colorTable.find(name);p!=colorTable.end())return p->second;
        check(scene.defaults[1].Get()!=nullptr,"no neutral texture");
        auto index=unsigned(colors.size());
        colors.push_back(scene.defaults[1]);classicColors.push_back(scene.defaults[1]);
        colorTable.emplace(name,index);
        return index;
    }
    // TEX v16 stores a slice/face count at +32 and the *volume depth* at +40.
    // Table order is layer-major, mip-minor. Each 3D mip contains all its slices.
    std::map<std::pair<std::string,unsigned>,ComPtr<ID3D11ShaderResourceView>> layered;
    ID3D11ShaderResourceView* layeredView(const fs::path& native,const std::string& path,unsigned type){
        auto key=std::make_pair(path,type);
        if(auto it=layered.find(key);it!=layered.end())return it->second.Get();
        check(layered.size()<64,"layered texture count");
        auto bytes=readModelFile(asset(native,path,L".tex"));
        auto levels=at<unsigned>(bytes,20),w=at<unsigned>(bytes,24),h=at<unsigned>(bytes,28);
        auto layers=at<unsigned>(bytes,32),fmt=at<unsigned>(bytes,36),depth=at<unsigned>(bytes,40);
        check(at<unsigned>(bytes,0)==5784916&&at<unsigned>(bytes,4)==16&&
            (at<unsigned>(bytes,16)==type||(type==5&&at<unsigned>(bytes,16)==2&&layers==1))&&
            w&&h&&w<=16384&&h<=16384&&levels&&levels<=15&&
            ((type==3&&layers==1&&depth&&depth<=512&&w<=2048&&h<=2048)||
             (type==5&&depth==1&&layers&&layers<=256)||(type==6&&depth==1&&layers==6&&w==h))&&
            (std::max({w,h,depth})>>(levels-1)),"layered TEX header");
        unsigned unit=16,block=4;
        DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
        switch(fmt){
        case 1:format=DXGI_FORMAT_R32G32B32A32_FLOAT;block=1;break;
        case 2:format=DXGI_FORMAT_R16G16B16A16_FLOAT;block=1;unit=8;break;
        case 7:case 9:format=fmt==9?DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:DXGI_FORMAT_R8G8B8A8_UNORM;block=1;unit=4;break;
        case 19:format=DXGI_FORMAT_R8G8_UNORM;block=1;unit=2;break;
        case 22:case 23:format=fmt==23?DXGI_FORMAT_BC1_UNORM_SRGB:DXGI_FORMAT_BC1_UNORM;unit=8;break;
        case 24:format=DXGI_FORMAT_BC4_UNORM;unit=8;break;
        case 26:format=DXGI_FORMAT_BC5_UNORM;break;
        case 28:case 29:format=fmt==28?DXGI_FORMAT_BC6H_UF16:DXGI_FORMAT_BC6H_SF16;break;
        case 30:case 31:format=fmt==31?DXGI_FORMAT_BC7_UNORM_SRGB:DXGI_FORMAT_BC7_UNORM;break;
        default:throw std::runtime_error("layered TEX format");
        }
        unsigned first=0;
        while(first+1<levels&&(std::max(w,h)>>first)>1024)++first;
        unsigned total=0;
        uint64_t end=184+8*layers*levels;
        std::vector<D3D11_SUBRESOURCE_DATA> init;
        for(unsigned layer=0;layer<layers;++layer)for(unsigned i=0;i<levels;++i){
            auto off=at<uint64_t>(bytes,184+8*(layer*levels+i));
            unsigned x=std::max(1u,w>>i),y=std::max(1u,h>>i),z=std::max(1u,depth>>i);
            unsigned pitch=unit*((x+block-1)/block);
            uint64_t slice=uint64_t(pitch)*((y+block-1)/block),size=slice*z;
            check(off>=end&&off<=bytes.size()&&size<=bytes.size()-off,"layered TEX mip range");
            end=off+size;
            if(i<first)continue;
            check(size<=(240u<<20)-textureBytes-total,"layered TEX budget");
            total+=unsigned(size);
            init.push_back({bytes.data()+off,pitch,unsigned(slice)});
        }
        ComPtr<ID3D11ShaderResourceView> view;
        if(type==3){
            D3D11_TEXTURE3D_DESC d{};
            d.Width=std::max(1u,w>>first);d.Height=std::max(1u,h>>first);d.Depth=std::max(1u,depth>>first);
            d.MipLevels=levels-first;d.Format=format;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;d.Usage=D3D11_USAGE_IMMUTABLE;
            ComPtr<ID3D11Texture3D> obj;
            dxcheck(device->CreateTexture3D(&d,init.data(),&obj),"volume texture");
            dxcheck(device->CreateShaderResourceView(obj.Get(),nullptr,&view),"volume view");
        }else{
            D3D11_TEXTURE2D_DESC d{};
            d.Width=std::max(1u,w>>first);d.Height=std::max(1u,h>>first);d.MipLevels=levels-first;
            d.ArraySize=layers;d.Format=format;d.SampleDesc.Count=1;
            d.BindFlags=D3D11_BIND_SHADER_RESOURCE;d.Usage=D3D11_USAGE_IMMUTABLE;
            if(type==6)d.MiscFlags=D3D11_RESOURCE_MISC_TEXTURECUBE;
            ComPtr<ID3D11Texture2D> obj;
            dxcheck(device->CreateTexture2D(&d,init.data(),&obj),"array/cube texture");
            D3D11_SHADER_RESOURCE_VIEW_DESC desc{};
            desc.Format=format;
            if(type==6){desc.ViewDimension=D3D11_SRV_DIMENSION_TEXTURECUBE;desc.TextureCube.MipLevels=d.MipLevels;}
            else {desc.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY;desc.Texture2DArray.ArraySize=layers;desc.Texture2DArray.MipLevels=d.MipLevels;}
            dxcheck(device->CreateShaderResourceView(obj.Get(),&desc,&view),"array/cube view");
        }
        layered.emplace(key,view);textureBytes+=total;return view.Get();
    }
    void geometry(const Slice& s,const Bytes& bytes,unsigned texture,Stream* stream){
        check(vertices+s.count<1800000&&triangles+s.size/3<3800000,"mirror geometry budget");
        std::vector<Vec3> p(s.count);
        std::vector<Appearance> a(s.count);
        std::array<Bounds,boneLimit> bounds{};
        std::vector<uint16_t> ids(s.size);
        for(unsigned i=0;i<s.size;i++){
            unsigned id=at<uint16_t>(bytes,s.indices+2*i);
            check(id>=s.sub&&id-s.sub<s.count,"mesh index");ids[i]=uint16_t(id-s.sub);
        }
        for(unsigned i=0;i<s.count;i++){
            auto v=bytes.data()+s.start+i*s.stride;
            memcpy(p[i].data(),v,12);
            for(auto x:p[i])check(std::isfinite(x)&&std::abs(x)<=10000,"vertex coordinate");
            skinVertex(a[i],v,s,unsigned(rig[s.file].inverse.size()));
            for(unsigned k=0;k<s.weights;k++)if(a[i].weights[k])bounds[a[i].bones[k]].add(p[i]);
        }
        Geometry mesh;
        for(unsigned k=0;k<boneLimit;k++)if(bounds[k].lo[0]<=bounds[k].hi[0]){
            bounds[k].bone=k;mesh.bounds.push_back(bounds[k]);
        }
        mesh.size=s.size;mesh.kind=s.kind;mesh.texture=mesh.classicTexture=texture;mesh.eight=s.weights==8;
        mesh.slot=s.file;mesh.row=s.row;mesh.fallback=s.fallback;
        mesh.positions=buffer(p.data(),UINT(s.count*sizeof(Vec3)),D3D11_BIND_VERTEX_BUFFER,stream!=nullptr);
        const bool dynamicNormals=stream&&stream->key.dynamicNormals;
        mesh.appearance=buffer(a.data(),UINT(s.count*sizeof(Appearance)),D3D11_BIND_VERTEX_BUFFER,dynamicNormals);
        if(dynamicNormals)stream->dynamicAppearance=std::move(a);
        mesh.indices=buffer(ids.data(),s.size*2,D3D11_BIND_INDEX_BUFFER);
        if(stream)check(!stream->mesh&&s.file==stream->key.slot&&s.row==stream->key.row&&
            s.count==stream->key.vertices&&s.stride==stream->key.stride&&
            crc32({bytes.data()+s.start,size_t(s.count)*s.stride})==stream->key.basis,"live shape mismatch");
        vertices+=s.count;triangles+=s.size/3;
        meshes.push_back(std::move(mesh));if(stream){stream->mesh=&meshes.back();++mappedShapes;}
    }
    void detail(const fs::path& native,Geometry& m,const std::string& name,const Layers& layer){
        // Optional maps never replace a working base texture or suppress geometry.
        bool ef=name.starts_with("EF_"),fox=name.starts_with("Fox_");
        if(!ef&&!fox)return;
        auto use=[&](int i,const std::string& path){
            if(path.empty()||path.find("\\null_")!=path.npos)return;
            try{
                m.layers[i]=albedo(native,path,true);
                m.effects|=1u<<i;
            }catch(const std::exception&){}
        };
        use(0,layer.normal);use(1,layer.rmt);
        if(ef){
            if(layer.emission!=layer.color)use(2,layer.emission);
            use(3,layer.matcap);use(4,layer.opacity);
            m.effects|=Geometry::Ice;
            if(layer.emission.ends_with("FinEmission"))m.effects|=Geometry::Fin;
            if(layer.emission.ends_with("LightMotion")||layer.emission.ends_with("LightOrbit"))m.effects|=Geometry::Orbit;
            if(layer.opacity.ends_with("SkirtGradation"))m.effects|=Geometry::Skirt;
            if(layer.emission.ends_with("HeartPixels"))m.effects|=Geometry::Heart;
            if((m.effects&16)||((m.effects&Geometry::Orbit)&&(m.effects&4)))m.effects|=Geometry::Translucent;
            if(layer.emission.ends_with("HeadCaustics")||layer.emission.ends_with("HeadDissolve"))m.effects|=Geometry::Caustic;
            if(layer.emission.ends_with("UnderwearFlow"))m.effects|=Geometry::Flow;
        }
    }
    void loadGear(const fs::path& native,const Outfit& suit,const std::atomic<bool>& stop){
        change=suit.change;label=suitLabel(suit);
        struct Extra { Geometry* mesh;std::string name;Layers maps; };
        std::vector<Extra> optional;
        std::array<std::array<Stream*,rowLimit>,slots> bindings{};
        morphs.reserve(suit.keyed.size());
        for(auto& k:suit.keyed){
            check(k.slot<slots&&k.row<rowLimit&&!bindings[k.slot][k.row],"duplicate shape binding");
            morphs.push_back({k});
            bindings[k.slot][k.row]=&morphs.back();
        }
        for(unsigned i=0;i<slots;i++){
            check(!stop.load(),"closed");
            const auto& piece=suit.pieces[i];
            if(piece.path.empty()||!piece.bones)continue;
            try{
                auto bytes=readModelFile(asset(native,piece.path,L".mod3"));
                if(piece.rows==1&&slice(piece,bytes,i,0).count==0)continue;
                rig[i].load(piece,bytes);
                std::map<unsigned,Layers> maps;
                try{maps=materials(native,piece.path);}
                catch(const std::exception& e){if(scene.reason.empty())scene.reason=e.what();}
                palettes[i]=buffer(nullptr,sizeof(Palette),D3D11_BIND_CONSTANT_BUFFER,true);
                for(unsigned j=0;j<piece.rows;j++){
                    check(!stop.load(),"closed");
                    try{
                        auto s=slice(piece,bytes,i,j);if(!s.count)continue;
                        unsigned key=~crc32({reinterpret_cast<const uint8_t*>(s.name.data()),s.name.size()});
                        auto& mapsForRow=maps[key];
                        unsigned tex;
                        try{
                            const auto& color=mapsForRow.color;
                            tex=color.empty()||color.starts_with("Assets\\default_tex\\")?plainTexture():
                                albedo(native,color,false,bindings[i][j]!=nullptr);
                        }
                        catch(const std::exception&){tex=plainTexture();}
                        geometry(s,bytes,tex,bindings[i][j]);
                        optional.push_back({&meshes.back(),s.name,mapsForRow});
                    }catch(const std::exception&){++missing;}
                }
            }catch(const std::exception&){++missing;}
        }
        check(!stop.load()&&!meshes.empty(),"no compatible equipped model");
        loaded=unsigned(meshes.size());
        if(scene.ready){
            for(auto& entry:optional){
                check(!stop.load(),"closed");
                auto& m=*entry.mesh;
                scene.prepare(device.Get(),m.material,entry.maps,m.eight,[&](const std::string& path,unsigned type){
                    if(type!=2)return layeredView(native,path,type);
                    return colors.at(albedo(native,path,true)).Get();
                });
                if(m.material.blend)layers.push_back(&m);
            }
            std::stable_sort(layers.begin(),layers.end(),[](auto* x,auto* y){return x->material.priority<y->material.priority;});
        }
        // Old effect names and replacement textures belong to classic mode only.
        for(auto& layer:optional){
            check(!stop.load(),"closed");
            auto& m=*layer.mesh;
            try{
                auto path=staticColor(native,layer.maps.color,layer.name);
                if(path!=layer.maps.color)m.classicTexture=albedo(native,path);
            }catch(const std::exception&){}
            detail(native,m,layer.name,layer.maps);
        }
    }
    void viewport(unsigned w,unsigned h){
        D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};ctx->RSSetViewports(1,&vp);
    }
    void draw(const Geometry& m){
        ID3D11Buffer* streams[]={m.positions.Get(),m.appearance.Get()};UINT strides[]={12,sizeof(Appearance)},offsets[]={0,0};
        ctx->IASetVertexBuffers(0,2,streams,strides,offsets);
        ctx->IASetIndexBuffer(m.indices.Get(),DXGI_FORMAT_R16_UINT,0);
        ctx->VSSetConstantBuffers(1,1,palettes[m.slot].GetAddressOf());
        ctx->PSSetShaderResources(0,1,classicColors[m.classicTexture].GetAddressOf());
        ID3D11ShaderResourceView* extra[5]{};
        for(unsigned i=0;i<5;i++)if(m.effects&(1u<<i))extra[i]=classicColors[m.layers[i]].Get();
        ctx->PSSetShaderResources(2,5,extra);
        ctx->DrawIndexed(m.size,0,0);
    }
    void shadows(){
        if(!shadowView){
            auto atlas=target(1024,1024,DXGI_FORMAT_R32_TYPELESS,D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE);
            D3D11_DEPTH_STENCIL_VIEW_DESC d{};d.Format=DXGI_FORMAT_D32_FLOAT;d.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
            dxcheck(device->CreateDepthStencilView(atlas.Get(),&d,&shadowView),"shadow depth");
            D3D11_SHADER_RESOURCE_VIEW_DESC t{};t.Format=DXGI_FORMAT_R32_FLOAT;
            t.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;t.Texture2D.MipLevels=1;
            dxcheck(device->CreateShaderResourceView(atlas.Get(),&t,&shadow),"shadow map");
        }
        ID3D11ShaderResourceView* nil=nullptr;ctx->PSSetShaderResources(1,1,&nil);
        ctx->RSSetState(project.Get());
        pipeline(depth);viewport(1024,1024);
        ctx->OMSetRenderTargets(0,nullptr,shadowView.Get());
        ctx->ClearDepthStencilView(shadowView.Get(),D3D11_CLEAR_DEPTH,1,0);
        for(auto& m:meshes)if(m.visible&&m.kind!=4&&!(m.effects&Geometry::Translucent))draw(m);
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        ctx->PSSetShaderResources(1,1,shadow.GetAddressOf());
        ctx->RSSetState(front.Get());
    }
    void animate(const Camera& camera,const Body& body){
        using namespace DirectX;
        check(body.outfit&&body.outfit->change==change,"outfit changed");
        auto world=[&](unsigned i,unsigned j){
            Bind m;memcpy(&m,&body.pose[i].at(j),64);return XMLoadFloat4x4(&m);
        };
        XMMATRIX anchor=XMMatrixIdentity();
        // Keep the expression close-up head-locked. Wider cameras use the hunter's own orientation.
        auto source=palettes[faceSlot]&&rig[faceSlot].head>=0?faceSlot:rig[2].head>=0?2u:1u;
        if(camera.view==0&&rig[source].head>=0){
            unsigned h=unsigned(rig[source].head);
            auto head=XMLoadFloat4x4(&rig[source].inverse[h])*world(source,h);
            if(std::abs(XMVectorGetX(XMMatrixDeterminant(head)))>.02f)anchor=XMMatrixInverse(nullptr,head);
        }
        auto& lens=body.lens;
        lit=activeScene&&(lens.ready||body.heldLight)&&body.lighting&&body.lighting->valid();
        liveCount=lit?body.lighting->data.count:0;gameClock=lit?body.lighting->timing[2]:0;
        liveFrame=lit?body.lighting->timing[0]:0;
        auto root=lit?XMMATRIX(lens.cosine,0,lens.sine,0, 0,1,0,0, -lens.sine,0,lens.cosine,0,
                              lens.position[0],lens.position[1]+100,lens.position[2],1):XMMatrixIdentity();
        XMStoreFloat4x4(&poseWorld,XMMatrixInverse(nullptr,anchor)*root);
        for(unsigned i=0;i<slots;i++)if(palettes[i]){
            auto& inv=rig[i].inverse;
            check(inv.size()==body.pose[i].size()&&inv.size()<=boneLimit,"rig size");
            for(unsigned j=0;j<inv.size();j++){
                auto live=world(i,j)*anchor;
                auto x=XMLoadFloat4x4(&inv[j])*live;
                XMFLOAT3X4 matrix;XMStoreFloat3x4(&matrix,x);
                memcpy(bones[i].m[j],&matrix,sizeof(matrix));
                if(activeScene){
                    if(lit)XMStoreFloat3x4(&matrix,XMLoadFloat4x4(&inv[j])*world(i,j)*root);
                    memcpy(sceneBones[i].m[j],&matrix,sizeof(matrix));
                }
            }
            if(activeScene)continue;
            D3D11_MAPPED_SUBRESOURCE data{};
            dxcheck(ctx->Map(palettes[i].Get(),0,D3D11_MAP_WRITE_DISCARD,0,&data),"pose upload");
            memcpy(data.pData,&bones[i],inv.size()*sizeof(bones[i].m[0]));
            ctx->Unmap(palettes[i].Get(),0);
        }
        drawn=0;visible={};
        for(auto& m:meshes){
            m.visible=body.mask[m.slot].show(m.row,m.fallback);
            visible[m.slot].set(m.row,m.visible);
            drawn+=m.visible;
        }
    }
    void open(const std::filesystem::path& native,const Outfit& suit,const std::atomic<bool>& stop,bool warp=false,bool debugDevice=false){
        software=warp;
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        dxcheck(D3D11CreateDevice(nullptr,warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE,nullptr,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT|D3D11_CREATE_DEVICE_SINGLETHREADED|(debugDevice?D3D11_CREATE_DEVICE_DEBUG:0),&level,1,D3D11_SDK_VERSION,&device,nullptr,&ctx),"mirror device");
        program(model,ModelVS,ModelPS);program(sky,SkyVS,SkyPS);program(depth,DepthVS,DepthPS);program(quad,SkyVS,QuadPS);
        D3D11_BLEND_DESC blend{};auto& blendTarget=blend.RenderTarget[0];
        blendTarget.BlendEnable=TRUE;blendTarget.SrcBlend=D3D11_BLEND_SRC_ALPHA;
        blendTarget.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;blendTarget.BlendOp=D3D11_BLEND_OP_ADD;
        blendTarget.SrcBlendAlpha=D3D11_BLEND_ONE;blendTarget.DestBlendAlpha=D3D11_BLEND_ZERO;
        blendTarget.BlendOpAlpha=D3D11_BLEND_OP_ADD;blendTarget.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        dxcheck(device->CreateBlendState(&blend,&transparent),"layer blend");
        D3D11_DEPTH_STENCIL_DESC test{};test.DepthEnable=TRUE;test.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        test.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        dxcheck(device->CreateDepthStencilState(&test,&noWrite),"layer depth");
        test.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;
        dxcheck(device->CreateDepthStencilState(&test,&reverseRead),"transparent reversed depth");
        test.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
        dxcheck(device->CreateDepthStencilState(&test,&reverseZ),"reversed depth");
        D3D11_INPUT_ELEMENT_DESC elements[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R8G8B8A8_SNORM,1,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R16G16_FLOAT,1,4,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",0,DXGI_FORMAT_R8G8B8A8_UINT,1,8,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",1,DXGI_FORMAT_R8G8B8A8_UINT,1,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",0,DXGI_FORMAT_R16G16B16A16_UINT,1,16,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",1,DXGI_FORMAT_R16G16B16A16_UINT,1,24,D3D11_INPUT_PER_VERTEX_DATA,0}};
        dxcheck(device->CreateInputLayout(elements,UINT(std::size(elements)),ModelVS,sizeof(ModelVS),&input),"layout");
        ctx->IASetInputLayout(input.Get());ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        constants=buffer(nullptr,sizeof(Uniforms),D3D11_BIND_CONSTANT_BUFFER);
        ctx->VSSetConstantBuffers(0,1,constants.GetAddressOf());ctx->PSSetConstantBuffers(0,1,constants.GetAddressOf());
        D3D11_SAMPLER_DESC sampler{};sampler.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
        sampler.MaxLOD=D3D11_FLOAT32_MAX;sampler.ComparisonFunc=D3D11_COMPARISON_NEVER;
        ComPtr<ID3D11SamplerState> diffuse,cmp;
        dxcheck(device->CreateSamplerState(&sampler,&diffuse),"sampler");
        regular=diffuse;ctx->PSSetSamplers(0,1,diffuse.GetAddressOf());
        sampler.Filter=D3D11_FILTER_ANISOTROPIC;sampler.MaxAnisotropy=4;
        dxcheck(device->CreateSamplerState(&sampler,&anisotropic),"anisotropic");
        sampler.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
        sampler.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
        sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        dxcheck(device->CreateSamplerState(&sampler,&cmp),"comparison sampler");ctx->PSSetSamplers(1,1,cmp.GetAddressOf());
        comparison=cmp;
        program(luminous,SkyVS,LuminousPS);program(scatter,SkyVS,ScatterPS);
        sampler.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sampler.ComparisonFunc=D3D11_COMPARISON_NEVER;
        dxcheck(device->CreateSamplerState(&sampler,&edge),"post sampler");
        try{scene.open(device.Get(),native,input.Get());}catch(const std::exception& e){scene.reason=e.what();}
        loadGear(native,suit,stop);
        D3D11_RASTERIZER_DESC raster{};raster.CullMode=D3D11_CULL_NONE;raster.FillMode=D3D11_FILL_SOLID;
        raster.DepthClipEnable=TRUE;raster.DepthBias=4;raster.SlopeScaledDepthBias=1.65f;
        dxcheck(device->CreateRasterizerState(&raster,&project),"shadow raster");
        raster.DepthBias=0;raster.SlopeScaledDepthBias=0;
        dxcheck(device->CreateRasterizerState(&raster,&front),"raster");ctx->RSSetState(front.Get());
    }
    void resize(unsigned w,unsigned h){
        const bool hdr=preferScene&&available();
        if(width==w&&height==h&&hdrTarget==hdr)return;
        check(w&&h&&w<=2048&&h<=2048,"invalid size");
        // Do not retain a second full-size render target when switching pipelines.
        hiView.Reset();depthView.Reset();hiImage.Reset();
        refraction.Reset();background.Reset();volumeDepth.Reset();depthRead.Reset();
        for(int i=0;i<2;i++){glowView[i].Reset();glowImage[i].Reset();}
        if(w!=width||h!=height||!surface){
            surface.Reset();outputView.Reset();
            auto screen=target(w,h,DXGI_FORMAT_B8G8R8A8_UNORM,D3D11_BIND_RENDER_TARGET,D3D11_RESOURCE_MISC_GDI_COMPATIBLE);
            dxcheck(device->CreateRenderTargetView(screen.Get(),nullptr,&outputView),"frame color");
            dxcheck(screen.As(&surface),"frame surface");
        }
        width=height=0;
        auto hi=target(2*w,2*h,hdr?DXGI_FORMAT_R16G16B16A16_FLOAT:DXGI_FORMAT_B8G8R8A8_UNORM,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE);
        dxcheck(device->CreateRenderTargetView(hi.Get(),nullptr,&hiView),"hi color");
        dxcheck(device->CreateShaderResourceView(hi.Get(),nullptr,&hiImage),"hi sampler");
        if(hdr){
            auto z=target(2*w,2*h,DXGI_FORMAT_R32_TYPELESS,D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE);
            D3D11_DEPTH_STENCIL_VIEW_DESC zd{};zd.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;zd.Format=DXGI_FORMAT_D32_FLOAT;
            dxcheck(device->CreateDepthStencilView(z.Get(),&zd,&depthView),"hi depth");
            zd.Flags=D3D11_DSV_READ_ONLY_DEPTH;
            dxcheck(device->CreateDepthStencilView(z.Get(),&zd,&depthRead),"hi depth read");
            D3D11_SHADER_RESOURCE_VIEW_DESC zs{};zs.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
            zs.Format=DXGI_FORMAT_R32_FLOAT;zs.Texture2D.MipLevels=1;
            dxcheck(device->CreateShaderResourceView(z.Get(),&zs,&volumeDepth),"volume blend depth");
            for(int i=0;i<2;i++){
                auto tex=target((w+3)/4,(h+3)/4,DXGI_FORMAT_R16G16B16A16_FLOAT,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE);
                dxcheck(device->CreateRenderTargetView(tex.Get(),nullptr,&glowView[i]),"glow target");
                dxcheck(device->CreateShaderResourceView(tex.Get(),nullptr,&glowImage[i]),"glow sampler");
            }
        }else{
            auto z=target(2*w,2*h,DXGI_FORMAT_D24_UNORM_S8_UINT,D3D11_BIND_DEPTH_STENCIL);
            dxcheck(device->CreateDepthStencilView(z.Get(),nullptr,&depthView),"classic depth");
        }
        width=w;height=h;hdrTarget=hdr;
    }
    // Include the per-bone bind-space extents of visible geometry. With normalized
    // nonnegative weights the skinned positions stay inside the projected hull
    // whenever the corners are in front of the lens.
    template<class Visit> void visibleCorners(Visit visit)const{
        for(const auto& m:meshes)if(m.visible)for(const auto& b:m.bounds){
            const auto& skin=bones[m.slot].m[b.bone];
            for(int k=0;k<8;k++){
                float p=(k&1?b.hi:b.lo)[0],q=(k&2?b.hi:b.lo)[1],r=(k&4?b.hi:b.lo)[2];
                auto coord=[&](unsigned i){return skin[i][0]*p+skin[i][1]*q+skin[i][2]*r+skin[i][3];};
                visit(coord(0),coord(1),coord(2));
            }
        }
    }
    Uniforms setup(const Camera& camera){
        const auto view=camera.view;const auto yaw=camera.yaw,pitch=camera.pitch,zoom=camera.zoom;
        constexpr float rad=.01745329252f;
        float cy=std::cos(yaw*rad),sy=std::sin(yaw*rad),cx=std::cos(pitch*rad),sx=std::sin(pitch*rad);
        float adjust=std::clamp((zoom-1)/.72f,0.f,1.f);
        float pivot=view==0?63-9*adjust:view==1?36+12*adjust:-11+21*adjust;
        float aspect=float(width)/height,span=std::max(view==0?56.f:view==1?114.f:219.f,(view==0?45.f:view==1?78.f:90.f)/aspect);
        float panX=0,panY=0;
        if(view==2){
            float x0=999,x1=-999,y0=999,y1=-999;
            visibleCorners([&](float x,float y,float z){
                y-=pivot;
                float a=-sy*x+cy*z, w=1-(sx*y+cx*a)/1150;
                if(w<.1f)return;
                float u=(cy*x+sy*z)/w,v=(cx*y-sx*a)/w;
                x0=std::min(x0,u);x1=std::max(x1,u);y0=std::min(y0,v);y1=std::max(y1,v);
            });
            if(x1<x0||y1<y0)x0=x1=y0=y1=0;
            span=std::max({span,(x1-x0)/(.93f*aspect),(y1-y0)/.93f});
            panX=std::max(x1-.465f*span*aspect,std::min(0.f,x0+.465f*span*aspect));
            panY=std::max(y1-.465f*span,std::min(0.f,y0+.465f*span));
        }
        float scale=2*zoom/span;
        return {{cy,sy,cx,sx},{scale/aspect,scale,1.f/(view==0?245:view==1?450:1150),pivot},
                {-panX*scale/aspect+camera.offsetX*zoom,-panY*scale+camera.offsetY*zoom,view==0?1.5f:0.f,0},{aspect,float(view),1.f/height,0}};
    }
#include "子场景镜头.inc"
    bool available()const{return scene.ready&&scene.prepared==loaded&&loaded;}
    void uploadShading(Stream& target,const ShapePose& shape){
        auto& a=target.dynamicAppearance;
        const auto& packed=shape.shading;
        check(packed&&packed->size()==a.size()&&a.size()==target.key.vertices,"stale normal stream");
        for(size_t j=0;j<a.size();++j){
            auto p=reinterpret_cast<const uint8_t*>(&(*packed)[j]);
            memcpy(a[j].n,p,4);memcpy(a[j].tangent,p+4,4);
        }
        auto appearance=target.mesh->appearance.Get();
        D3D11_MAPPED_SUBRESOURCE mapped{};
        dxcheck(ctx->Map(appearance,0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"shape normal upload");
        memcpy(mapped.pData,a.data(),a.size()*sizeof(Appearance));
        ctx->Unmap(appearance,0);
        target.lastShading=packed;
    }
    void render(const Camera& camera,const Frame& frame){
        resize(width,height);
        activeScene=hdrTarget;
        animate(camera,frame.body);
        check(frame.body.outfit&&frame.body.outfit->change==change&&
              frame.shapes.size()==morphs.size()&&frame.body.outfit->keyed.size()==morphs.size(),"stale shape layout");
        for(size_t i=0;i<morphs.size();++i){
            auto& target=morphs[i];const auto& values=frame.shapes[i].points;
            check(target.key==frame.body.outfit->keyed[i]&&values&&values->size()==target.key.vertices,"stale shape stream");
            if(!target.mesh)continue;
            // A v2 key can change only the normal on a stationary vertex.
            if(target.key.dynamicNormals&&frame.shapes[i].shading!=target.lastShading)
                uploadShading(target,frame.shapes[i]);
            if(values==target.last)continue;
            auto dest=target.mesh->positions.Get();
            D3D11_MAPPED_SUBRESOURCE mapped{};
            dxcheck(ctx->Map(dest,0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"shape upload");
            memcpy(mapped.pData,values->data(),values->size()*sizeof(Vec3));
            ctx->Unmap(dest,0);
            target.last=values;
        }
        scene.visiblePartial=scene.visibleApprox=scene.submitted=scene.translucent=scene.casting=scene.lamps=0;
        if(!activeScene)shadows();
        auto state=setup(camera);
        if(activeScene)state.frame[3]=-1.f;
        // The sky draw alone uses a negative clock as its palette selector.
        // Keep actual material time, exposure and light sources independent.
        auto skyState=state;skyState.info[3]=lightBackdrop?-1.f:0.f;
        ctx->UpdateSubresource(constants.Get(),0,nullptr,&skyState,0,0);
        viewport(2*width,2*height);
        ctx->OMSetRenderTargets(1,hiView.GetAddressOf(),nullptr);
        pipeline(sky);ctx->Draw(3,0);
        ctx->OMSetRenderTargets(1,hiView.GetAddressOf(),depthView.Get());
        ctx->ClearDepthStencilView(depthView.Get(),D3D11_CLEAR_DEPTH,activeScene?0.f:1.f,0);
        if(activeScene)subscenePass(state,frame);else{
        pipeline(model);
        state.info[3]=float(frame.created%60000)*.001f;
        int prev=-1;
        for(unsigned pass=0;pass<2;++pass){
            if(pass){
                ctx->OMSetBlendState(transparent.Get(),nullptr,0xffffffff);
                ctx->OMSetDepthStencilState(noWrite.Get(),0);
            }
            for(auto& m:meshes){
                if(!m.visible||unsigned(bool(m.effects&Geometry::Translucent))!=pass)continue;
                int key=int(m.kind+(m.effects<<3));
                if(prev!=key){
                    state.frame[3]=float(prev=key);ctx->UpdateSubresource(constants.Get(),0,nullptr,&state,0,0);
                }
                draw(m);
            }
        }
        ctx->RSSetState(front.Get());
        }
        ctx->OMSetBlendState(nullptr,nullptr,0xffffffff);
        ctx->OMSetDepthStencilState(nullptr,0);
        if(activeScene){
            unsigned w=(width+3)/4,h=(height+3)/4;
            viewport(w,h);ctx->PSSetSamplers(0,1,edge.GetAddressOf());
            auto pass=[&](Pipeline& shader,ID3D11ShaderResourceView* image,int to){
                pipeline(shader);ctx->OMSetRenderTargets(1,glowView[to].GetAddressOf(),nullptr);
                ctx->PSSetShaderResources(0,1,&image);ctx->Draw(3,0);
                ID3D11ShaderResourceView* nil=nullptr;ctx->PSSetShaderResources(0,1,&nil);
            };
            pass(luminous,hiImage.Get(),0);
            state.frame[0]=1.f/w;state.frame[1]=0;
            ctx->UpdateSubresource(constants.Get(),0,nullptr,&state,0,0);pass(scatter,glowImage[0].Get(),1);
            state.frame[0]=0;state.frame[1]=1.f/h;
            ctx->UpdateSubresource(constants.Get(),0,nullptr,&state,0,0);pass(scatter,glowImage[1].Get(),0);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
            ctx->PSSetShaderResources(2,1,glowImage[0].GetAddressOf());
        }
        // Resolve to a private GDI surface without a swap chain, Present hook or access to the game's DX12 device.
        viewport(width,height);pipeline(quad);
        ctx->OMSetRenderTargets(1,outputView.GetAddressOf(),nullptr);
        ctx->PSSetShaderResources(0,1,hiImage.GetAddressOf());ctx->Draw(3,0);
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        ID3D11ShaderResourceView* blank[3]{};ctx->PSSetShaderResources(0,3,blank);
        ctx->PSSetSamplers(0,1,regular.GetAddressOf());
    }
    bool paint(HDC dest,int x,int y){
        HDC src=nullptr;
        if(!surface||FAILED(surface->GetDC(FALSE,&src)))return false;
        bool ok=BitBlt(dest,x,y,width,height,src,0,0,SRCCOPY)!=FALSE;
        RECT empty{};
        return SUCCEEDED(surface->ReleaseDC(&empty))&&ok;
    }
};
}
