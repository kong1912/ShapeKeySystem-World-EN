#pragma once
#include "全身镜姿态.hpp"
#include "装备名称.hpp"
#include <DirectXMath.h>
namespace sks::mirror {
namespace fs=std::filesystem;
inline std::wstring suitLabel(const Outfit& suit){
    std::string id;
    for(auto& piece:suit.pieces){
        if(piece.path.empty()||!piece.bones)continue;
        auto part=armorLabel(piece.path);
        if(part.id.empty())return L"当前装备";
        if(!id.empty()&&id!=part.id)return L"混搭";
        id=part.id;
    }
    if(id=="pl106_0000")return L"浴场套";
    if(id=="pl105_0000")return L"冰狼套";
    if(id.size()<=10)return std::wstring(id.begin(),id.end());
    return L"当前装备";
}
struct Slice {
    unsigned file{},row{},kind{},start{},count{},stride{},indices{},size{},sub{},weightOffset{},weights{};
    std::string name;
    bool fallback=true;
};
inline fs::path asset(const fs::path& root,std::string name,const wchar_t* suffix){
    check(name.size()<260&&!name.empty()&&name.find(':')==name.npos&&name.find("..")==name.npos,"unsafe model path");
    std::replace(name.begin(),name.end(),'\\','/');
    auto part=fs::u8path(name);check(!part.has_root_path(),"relative asset required");
    auto file=fs::weakly_canonical(root/(part+=suffix));
    auto rel=file.lexically_relative(fs::weakly_canonical(root));
    check(!rel.empty()&&!rel.has_root_path()&&*rel.begin()!=L"..","external path");
    return file;
}
struct Layers {
    std::string color,normal,rmt,emission,matcap,opacity;
    unsigned shader{};
    uint8_t blend{},order{},zTest{},zWrite{};
    std::array<uint8_t,336> local{};
    std::array<uint8_t,32> common{};
    unsigned block{};
    std::map<unsigned,std::string> bindings;
    bool translucent()const{return (blend&15)==1;}
    // The second MRL3 surfaceCoef byte packs face culling and draw order.
    bool cullBack()const{return (order>>4)!=0&&(order>>4)!=14;}
    int shaderIndex()const{
        switch(shader){
        case 0xa553cd4c:return block==336?0:-1;  // PL
        case 0xe7752012:return block==112?1:-1;  // FakeSphere
        case 0x9eb076ec:return block==256?2:-1;  // VFX_TornadoOp
        case 0x974599c3:return block==176?3:-1;  // SCR_Water
        default:return -1;
        }
    }
};
inline std::map<unsigned,Layers> materials(const fs::path& native,const std::string& name){
    auto d=readModelFile(asset(native,name,L".mrl3"));
    auto n=at<unsigned>(d,16),count=at<unsigned>(d,20);
    auto start=at<uint64_t>(d,24),table=at<uint64_t>(d,32);
    check(at<unsigned>(d,0)==5001805&&at<unsigned>(d,4)==12&&start<=table&&table<=d.size()&&
          n<=4096&&count<=4096&&count<=(table-start)/272&&n<=(d.size()-table)/56,"MRL3 layout");
    std::map<unsigned,Layers> result;
    for(unsigned i=0;i<n;i++){
        auto r=table+i*56;auto key=at<unsigned>(d,r+4);
        auto size=at<unsigned>(d,r+16);auto entries=at<uint16_t>(d,r+22);
        auto p=at<uint64_t>(d,r+48);
        check(p<=d.size()&&size<=d.size()-p&&entries*8u<=size&&!(entries%2),"MRL3 constants");
        auto& m=result[key];
        m.shader=at<unsigned>(d,r+8);m.blend=d[r+20];m.order=d[r+21];
        m.zTest=d[r+26];m.zWrite=d[r+27];
        for(unsigned j=0;j<entries/2;j++){
            auto q=p+j*16;
            auto mode=at<unsigned>(d,q)&15u,hash=at<unsigned>(d,q+4);
            if(!mode){
                const auto off=at<unsigned>(d,q+8);
                unsigned len=hash==0xb2732000?32:hash==0x120b8000?336:hash==0xcdf0e000?112:
                             hash==0x0c0c8000?256:hash==0xd0a7b000?176:0;
                if(len&&off>=entries*8u&&off<=size&&len<=size-off){
                    if(len==32)memcpy(m.common.data(),d.data()+p+off,len);
                    else{m.block=len;memcpy(m.local.data(),d.data()+p+off,len);}
                }
                continue;
            }
            if(mode!=2)continue;
            auto id=at<unsigned>(d,q+8);if(!id||id>count)continue;
            auto s=reinterpret_cast<const char*>(d.data()+start+(id-1)*272+16);
            auto len=strnlen_s(s,256);if(!len||len>=256)continue;
            std::string path(s,len);
            m.bindings[hash]=path;
            switch(at<unsigned>(d,q+4)){
                case 0x52ad9000:m.color=path;break;
                case 0xc2545000:m.normal=path;break;
                case 0x93fa6000:m.rmt=path;break;
                case 0x76826000:m.emission=path;break;
                case 0x620ab000:m.matcap=path;break;
                case 0x55b9a000:m.opacity=path;break;
            }
        }
    }
    return result;
}
// The local EF model stores masks in the albedo slot of effect passes. Prefer its own
// corresponding unanimated colors. Never use a mask as an opaque yellow or red plate.
inline std::string staticColor(const fs::path& native,const std::string& path,const std::string& name){
    if(!name.starts_with("EF_"))return path;
    auto end=name.find('_',3);
    if(end==std::string::npos||end>5||end<4)return path;
    auto number=name.substr(3,end-3);
    if(number.find_first_not_of("0123456789")!=number.npos)return path;
    if(path.find("\\ef5_")==path.npos&&!path.ends_with("\\null_white"))return path;
    if(path.ends_with("VisorClean")||path.ends_with("HeartPixels"))return path;
    auto replacement="pl\\moon\\20261210\\moon_"+number;
    std::error_code ec;
    if(fs::is_regular_file(asset(native,replacement,L".tex"),ec))return replacement;
    return path;
}
using Bind=DirectX::XMFLOAT4X4;
struct Skeleton {
    std::vector<Bind> inverse;
    int head=-1;
    void load(const Outfit::Piece& piece,const Bytes& d){
        check(at<unsigned>(d,0)==0x444f4d&&at<uint16_t>(d,4)==237&&at<uint16_t>(d,6)==piece.bones&&
              piece.bones&&piece.bones<=boneLimit&&piece.rows==at<uint16_t>(d,8)&&piece.rows<=rowLimit,"MOD3 rig identity");
        auto off=at<uint64_t>(d,48);
        check(off<=d.size()&&piece.bones<=(d.size()-off)/152,"MOD3 bind bounds");
        inverse.resize(piece.bones);
        for(unsigned i=0;i<piece.bones;i++){
            auto id=at<uint16_t>(d,off+24*i);
            check(piece.ids[i]==id,"MOD3 joint mismatch");
            if(id==4)head=int(i);
            auto mat=at<Matrix>(d,off+piece.bones*88+64*i);
            check(validMatrix(mat),"MOD3 inverse matrix");
            memcpy(&inverse[i],&mat,64);
        }
    }
};
inline Slice slice(const Outfit::Piece& piece,const Bytes& d,unsigned slot,unsigned index){
    auto t=at<uint64_t>(d,72),vb=at<uint64_t>(d,80),ib=at<uint64_t>(d,88),end=at<uint64_t>(d,96);
    check(t<=vb&&vb<=ib&&ib<=end&&end<=d.size()&&piece.rows<=(vb-t)/80&&index<piece.rows,"MOD3 sections");
    auto r=t+index*80;
    auto mat=at<uint16_t>(d,r+6);
    check(mat==piece.materials[index]&&at<uint16_t>(d,r+8)==piece.lod[index]&&
          piece.groups[index]==at<uint16_t>(d,r+4),"MOD3 row identity");
    Slice s;s.file=slot;s.row=index;s.count=at<uint16_t>(d,r+2);s.stride=d[r+14];
    s.size=at<unsigned>(d,r+32);s.sub=at<unsigned>(d,r+16);
    s.name=meshMaterialName(d,mat);
    if(s.count<4||s.size<6||!(piece.lod[index]&1u)){s.count=0;return s;}
    switch(at<unsigned>(d,r+24)){
    case 0xf637401c:case 0x3c730760:s.weightOffset=24;s.weights=4;break;
    case 0xf471fe45:case 0xb2fc0083:s.weightOffset=28;s.weights=4;break;
    case 0x81f58067:case 0x366995a7:s.weightOffset=24;s.weights=8;break;
    case 0x83b33e3e:case 0xb8e69244:s.weightOffset=28;s.weights=8;break;
    default:throw std::runtime_error("unhandled skin layout");
    }
    auto sub=int64_t(s.sub)+at<int32_t>(d,r+36);
    check(s.stride>=s.weightOffset+s.weights*2&&sub>=0,"MOD3 stride");
    uint64_t start=vb+at<unsigned>(d,r+20)+sub*s.stride,first=ib+at<unsigned>(d,r+28)*2ull;
    check(start<=ib&&s.count<=(ib-start)/s.stride&&first<=end&&s.size<=(end-first)/2&&s.size<=6000000,"MOD3 buffer bounds");
    s.start=unsigned(start);s.indices=unsigned(first);
    auto has=[&](const char* part){return s.name.find(part)!=s.name.npos;};
    s.kind=s.name=="Fox_2_Face"||s.name=="EF_2_Face"?4:has("_Body_")?1:
        has("_Hair_")||s.name.starts_with("EF_3_Hair")||s.name.ends_with("_Ear")?2:
        has("_Headdress_")||has("_HairPin")?3:0;
    s.fallback=!s.name.ends_with("_Flat")&&!s.name.ends_with("_Small");
    return s;
}
struct Appearance {
    int8_t n[4];uint16_t uv[2];
    uint8_t bones[8];uint16_t weights[8];
    int8_t tangent[4];uint16_t uv2[2];uint32_t color=0xffffffff,packed[2]{};
};
static_assert(sizeof(Appearance)==52);
inline void skinVertex(Appearance& a,const uint8_t* v,const Slice& s,unsigned bones){
    memcpy(a.n,v+12,4);memcpy(a.uv,v+20,4);
    memcpy(a.tangent,v+16,4);memcpy(a.uv2,s.weightOffset==28?v+24:v+20,4);
    if(s.stride>=s.weightOffset+2*s.weights+4)memcpy(&a.color,v+s.weightOffset+2*s.weights,4);
    memcpy(a.packed,v+s.weightOffset,s.weights);
    uint64_t packed=0;memcpy(&packed,v+s.weightOffset,s.weights);
    auto ids=v+s.weightOffset+s.weights;
    unsigned sum=0;
    for(unsigned j=0;j<s.weights;j++){
        unsigned w=j==s.weights-1?(sum<1023?1023-sum:0):
            j<3?unsigned((packed>>(10*j))&1023):unsigned((packed>>(8*j+8))&255);
        if(!w)continue;
        check(ids[j]<bones,"weighted bone index");
        a.bones[j]=ids[j];a.weights[j]=uint16_t(w);sum+=w;
    }
    check(sum>0,"empty weights");
}
}
