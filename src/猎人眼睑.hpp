#pragma once
#include "眼睑变换.hpp"
#include "../sdk/EffectiveFaceV1.h"
#include <windows.h>
#include <cstring>
#include <algorithm>

namespace sks::eyelids {
// 421810. These stamps belong to one FacePose. The stable configuration
// intentionally excludes the animation publication and rotating pose address.
enum class Path : uint8_t { original, native, snapshot, oldPlugin, unsupported, unknown, dedicated };
struct Settings {
    Path path{};
    uint64_t module{},instance{},source{},revision{},tracks{},scaleTable{},restTable{},table{};
    uint32_t mode{},sex{};
    std::array<uint8_t,12> selectors{};
    std::array<uintptr_t,4> columns{};
    Transform actual{},reference{};
    bool operator==(const Settings&) const=default;
    bool enabled()const{return path==Path::native||path==Path::snapshot||path==Path::dedicated;}
};
// Unedited hunter faces have different lid spacing even with the same joint IDs.
// Scale *both* lids about their shared bind midpoint. Contact stays contact, and
// each eye keeps its own motion. Same open reference as the human NPC mapping.
inline Settings dedicatedSettings(const Four& bind){
    Settings out{};
    for(unsigned i=0;i<4;i+=2){
        const float gap=bind[i]-bind[i+1];
        if(!(std::abs(bind[i])<8.f&&std::abs(bind[i+1])<8.f&&gap>=.5f&&gap<=2.5f))return {};
        const float gain=std::clamp((i?1.40f:1.43f)/gap,.75f,2.1f);
        for(unsigned j=i;j<i+2;++j){
            out.actual.rest[j]=out.reference.rest[j]=(bind[i]+bind[i+1])*.5f;
            out.actual.scale[j]=1.f;out.reference.scale[j]=gain;
        }
    }
    out.path=Path::dedicated;
    return out;
}
struct Stamp {
    Settings config{};
    uint64_t publication{};
    Four y{};
    bool updating{};
    // On UPDATING only the local target was read. Never consume the reply
    // or compare the hunter's own selectors to a donor's effective ones.
    bool updatingTarget(const Settings& last)const{
        return updating&&last.path==Path::snapshot&&config.module==last.module&&
            config.tracks==last.tracks&&config.scaleTable==last.scaleTable&&
            config.restTable==last.restTable&&config.sex==last.sex&&
            (last.mode==WMP_FACE_DONOR_V1||config.selectors==last.selectors);
    }
    bool matches(const Stamp& other,const Four& sample)const{
        return config==other.config&&publication==other.publication&&
            (!publication||(y==other.y&&y==sample));
    }
};

using Request=WmpFaceRequestV1;
using Reply=WmpEffectiveFaceV1;
inline bool take(const Request& req,const Reply& out,Stamp& stamp){
    if(out.bytes!=sizeof(out)||out.abi!=WMP_FACE_ABI_V1||out.reserved||
       std::memcmp(&req,&out.target,sizeof(req))||!out.instance||!out.source||
       !out.revision||!out.publication||out.sex>1||!out.tracks||!out.scaleTable||!out.restTable)return false;
    if(out.mode==WMP_FACE_NATIVE_V1){if(out.source!=req.owner)return false;}
    else if(out.mode!=WMP_FACE_DONOR_V1||out.source==req.owner)return false;
    for(unsigned j=0;j<4;++j){
        if(!(std::abs(out.finalY[j])<40.f))return false;
        stamp.y[j]=out.finalY[j];
    }
    auto& s=stamp.config;
    if(out.tracks!=s.tracks||out.scaleTable!=s.scaleTable||out.restTable!=s.restTable||out.sex!=s.sex)return false;
    s.source=out.source;s.revision=out.revision;s.instance=out.instance;s.mode=out.mode;
    memcpy(s.selectors.data(),out.edit10c,2);
    memcpy(s.selectors.data()+2,out.edit112,2);
    memcpy(s.selectors.data()+4,out.edit118,8);
    s.path=Path::snapshot;stamp.publication=out.publication;
    return true;
}
template<class T> inline T read(uintptr_t p,size_t offset){
    T result;memcpy(&result,reinterpret_cast<const void*>(p+offset),sizeof(result));return result;
}
// WMP 1.1.0's Binding::valid excludes the registered local donor.
// This exception is limited to the inspected build and that live owner.
inline bool nativeDonor(HMODULE module,const Request& req,bool preview){
    auto image=uintptr_t(module);
    auto nt=image+read<unsigned>(image,0x3c);
    if(read<unsigned>(nt,0)!=IMAGE_NT_SIGNATURE||read<unsigned>(nt,8)!=0x5bf6c099||
       read<unsigned>(nt,24+56)!=0x1d9000)return false;
    auto base=uintptr_t(GetModuleHandleW(nullptr));
    auto player=read<uintptr_t>(base,0x50139a0);
    // A validated save preview has no active local donor at all.
    auto local=player?read<uintptr_t>(player,0x50):0;
    if((preview?local!=0:local!=req.owner)||read<uintptr_t>(req.owner,0)!=base+0x34a6d18)return false;
    auto ctrl=read<uintptr_t>(req.owner,0x126c8);
    return ctrl&&read<uintptr_t>(ctrl,0x60)==req.owner&&read<uintptr_t>(ctrl,0x3f0)==req.unit;
}
#if defined(SKS_INJECT_TEST)||defined(SKS_EYE_TEST)
inline WmpQueryEffectiveFaceV1 testProvider{};
#endif
inline bool select(const Request& req,Stamp& stamp,bool preview){
    // No stored function pointer or borrowed memory. Only the worker calls
    // the read-only export. Never call it from the renderer's draw hook.
    HMODULE module{};
    WmpQueryEffectiveFaceV1 query{};
#if defined(SKS_INJECT_TEST)||defined(SKS_EYE_TEST)
    query=testProvider;
    if(!query)return true;
#else
    if(!GetModuleHandleExW(0,L"WorldMakeover.dll",&module))return true;
    stamp.config.module=uintptr_t(module);
    query=reinterpret_cast<WmpQueryEffectiveFaceV1>(GetProcAddress(module,WMP_FACE_EXPORT_V1));
#endif
    Reply out{};out.bytes=sizeof(out);out.abi=WMP_FACE_ABI_V1;
    int result=WMP_FACE_INCOMPATIBLE;
    __try{
        if(query)result=query(&req,&out,sizeof(out));
        else if(nativeDonor(module,req,preview))return true;
    }__finally{if(module)FreeLibrary(module);}
    if(result==WMP_FACE_OK)return take(req,out,stamp);
    if(result==WMP_FACE_UPDATING){stamp.updating=true;return false;}
    if(result==WMP_FACE_UNCERTAIN)return false;
    stamp.config.path=query?Path::unknown:Path::oldPlugin;
    return true;
}
// The source and reference are loaded from this face's own tables. Change
// only the eye selector. Every other contributor to the local offset stays.
inline bool transforms(Settings& s){
    const auto* type=s.selectors.data()+4;
    if(s.sex>1||type[2]>=34)return false;
    for(unsigned q=0;q<5;++q)if(type[q]>=100)return false;
    auto table=read<uintptr_t>(s.tracks,0xa8);
    if(!table||read<uint16_t>(table,6)!=393)return false;
    s.table=table;
    constexpr unsigned rows[]={76,88,115,127};
    for(unsigned j=0;j<4;++j){
        auto row=rows[j];
        auto d=table+24+32*row;
        const auto keys=read<uintptr_t>(d,0);
        if(!keys||read<unsigned>(d,12)!=501*12||read<unsigned>(d,16)!=1||
           read<unsigned>(d,20)!=1||read<int>(d,28)!=int(bones[j]))return false;
        s.columns[j]=keys;
        const float rest=read<float>(s.restTable,16*row+4);
        if(!(std::abs(rest-(j%2?-.808655f:.356329f))<.0001f))return false;
        // Female reference 4, male 1 (unit scale). Never reuse the
        // other rig's rates or bake a particular user's edit settings.
        for(auto* tr:{&s.actual,&s.reference}){
            unsigned eye=tr==&s.actual?type[2]:(s.sex?3:0);
            const auto scale=11+200*(1+j%2)+100*s.sex+eye;
            tr->rest[j]=rest;tr->scale[j]=read<float>(s.scaleTable,16*scale+4);
            float offset=0;
            for(unsigned q=0;q<5;++q){
                unsigned key=q*100+(q==2?eye:type[q])+1;
                offset+=read<float>(keys,12*key+4)-rest;
            }
            tr->offset[j]=offset;
            if(!(std::abs(offset)<8.f&&tr->scale[j]>.01f&&tr->scale[j]<10.f))return false;
        }
        if(!(std::abs(s.reference.scale[j]-(s.sex?1.2f:1.f))<.0001f))return false;
    }
    return true;
}
inline bool resolve(const Request& req,Stamp& stamp,bool preview){
    stamp={};
    if(req.count!=132||!req.unit||!req.model||!req.owner||!req.skeleton)return true;
    const auto base=uintptr_t(GetModuleHandleW(nullptr));
    const auto edit=req.unit+0xf40;
    const auto type=read<uintptr_t>(req.unit,0)-base;
    if(type!=0x3451520&&type!=0x34a7868)return true;
    constexpr auto female=R"(pl\f_face\face000\mod\f_face000)";
    constexpr auto male=R"(pl\m_face\face000\mod\m_face000)";
    auto path=reinterpret_cast<const char*>(req.model+12);
    if(_strnicmp(path,female,strlen(female)+1)&&_strnicmp(path,male,strlen(male)+1))return true;
    if(read<uintptr_t>(req.unit,0x998)!=req.owner||read<uintptr_t>(edit,0)!=base+0x34514a0||
       read<unsigned>(edit,0x38)!=393||read<unsigned>(req.model,0xb0)!=req.count)return true;
    auto& s=stamp.config;
    s.tracks=read<uintptr_t>(edit,8);s.scaleTable=read<uintptr_t>(edit,0x10);
    s.restTable=read<uintptr_t>(edit,0x30);s.sex=read<unsigned>(edit,0x114);
    if(s.sex>1||_strnicmp(path,s.sex?female:male,strlen(female)+1))return true;
    s.source=req.owner;s.mode=WMP_FACE_NATIVE_V1;s.path=Path::native;
    memcpy(s.selectors.data(),reinterpret_cast<const void*>(edit+0x10c),2);
    memcpy(s.selectors.data()+2,reinterpret_cast<const void*>(edit+0x112),2);
    memcpy(s.selectors.data()+4,reinterpret_cast<const void*>(edit+0x118),8);
    if(!select(req,stamp,preview))return false;
    if(!s.enabled())return true;
    if(!s.tracks||!s.scaleTable||!s.restTable||!transforms(s)){
        s.path=Path::unsupported;
        s.actual={};s.reference={};
    }
    return true;
}
inline bool capture(const Request& req,Stamp& stamp,bool preview=false)noexcept{
    __try{return resolve(req,stamp,preview);}
    __except(EXCEPTION_EXECUTE_HANDLER){stamp={};return false;}
}
}
