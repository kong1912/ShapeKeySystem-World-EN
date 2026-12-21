#pragma once
#include "角色场景.hpp"
#include "NPC差分.hpp"
#include "NPC表情.hpp"
#include <memory>

namespace sks::npc {
struct Found {
    ActorRef owner{};
    std::array<Attachment,5> wear{};
    unsigned collision{};
    bool waiting{},missing{};
};
struct RawScene {
    struct Child {uintptr_t parent{},unit{},tag{};unsigned line{};};
    struct Body {uintptr_t unit{},tag{};};
    std::array<Body,256> actors;
    std::array<Child,384> faces;
    std::array<Child,768> parts;
    unsigned bodies{},faceCount{},partCount{};
    uintptr_t units{};
    // Read a bounded list of live units, never the DLL's private Outfit objects.
    // A partial traversal cannot prove exclusivity. Treat it as invalid.
    bool collect(const Scenes<>& s)noexcept{
        bodies=faceCount=partCount=0;
        __try{
            units=s.ptr(s.base+managerOffset);if(!units)return false;
            auto lines=s.word(units+0x3e38);if(lines<=16||lines>64)return false;
            unsigned remaining=32768;
            for(unsigned line=0;line<lines;line++){
                uintptr_t unit=s.ptr(units+0x80+line*0xf8);
                for(unsigned i=0;unit;i++,unit=s.ptr(unit+0x30)){
                    if(i>=4096||!remaining--||unit<65536||unit>=0x7ffffffeffffull)return false;
                    const auto tag=s.ptr(unit)-s.base;
                    if(actorTag(tag)&&(tag!=sceneActor||(line==actorLine&&lines>childLine))){
                        if(bodies==actors.size())return false;
                        actors[bodies++]={unit,tag};
                    }else if(faceTag(tag)&&(tag!=sceneFace||line==childLine)){
                        if(faceCount==faces.size())return false;
                        faces[faceCount++]={s.ptr(unit+faceOwnerOffset(tag)),unit,tag,line};
                    }else if((line==ordinaryPartLine||line==childLine)&&tag==armor){
                        if(partCount==parts.size())return false;
                        parts[partCount++]={s.ptr(unit+0x548),unit,tag,line};
                    }
                }
            }
            return s.ptr(s.base+managerOffset)==units&&s.word(units+0x3e38)==lines;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    static bool dataName(uintptr_t data,unsigned number){
        if(!data||!number||number>999)return false;
        char key[]="npc\\npc000\\data\\npc000";
        for(unsigned i=0;i<3;++i){
            key[9-i]=key[21-i]=char('0'+number%10);number/=10;
        }
        return !std::memcmp(reinterpret_cast<const void*>(data+12),key,sizeof key);
    }
    // Integrated faces are opt-in. A passing body, a missing human head
    // during loading or a partial overlap must not provide a surrogate face.
    static bool otomoBody(const Scenes<>& s,uintptr_t unit,uintptr_t model){
        if(!model)return false;
        auto n=s.word(unit+0x4a0);
        auto bones=s.ptr(model+0xa8);
        if(n<69||n>255||n!=s.word(model+0xb0)||!bones)return false;
        FaceLayout::Ids map{},parent{};map.fill(-1);parent.fill(-1);
        unsigned heads=0;
        for(unsigned i=0;i<n;++i){
            auto row=s.word(bones+24*i);int k=int(row&65535);
            if(k==4)++heads;
            if(k<300||k>418)continue;
            unsigned p=(row>>16)&255;
            if(p>=n||map[k-300]!=-1)return false;
            map[k-300]=int(i);parent[k-300]=int(s.word(bones+24*p)&65535);
        }
        FaceLayout layout;layout.check(map,parent,heads==1);
        return layout.feline&&s.ptr(unit+0x2a0)==model&&s.ptr(model+0xa8)==bones;
    }
    bool identify(const Scenes<>& s,const Body& row,ActorRef& a)const noexcept{
        __try{
            a.kind=ActorKind::Npc;a.actor=row.unit;
            auto& id=a.character;
            id={};id.units=units;id.actorTag=row.tag;id.body=s.ptr(row.unit+0x2a0);
            if(!id.body)return false;
            if(id.cinematic()){
                const auto path=reinterpret_cast<const char*>(id.body+12);
                auto n=strnlen_s(path,id.bodyName.size());
                if(n==id.bodyName.size())return false;
                memcpy(id.bodyName.data(),path,n+1);
                id.number=sceneNumber({id.bodyName.data(),n});
                if(!id.number)return false;
                id.data=s.ptr(row.unit+0x4a8);
                id.bodyRig=s.ptr(id.body+0xa8);id.bodyCount=s.word(row.unit+0x4a0);
            }else{
                id.number=s.word(row.unit+0x12608)&65535;
                id.data=s.ptr(row.unit+0x13c88);
                if(!dataName(id.data,id.number))return false;
            }
            for(unsigned j=0;j<faceCount;j++){
                auto& f=faces[j];
                if(f.parent!=row.unit||(f.tag==sceneFace)!=id.cinematic()||!(s.word(f.unit+12)&14))continue;
                if(id.face)return false; // two active originals during a transition
                id.face=f.unit;id.faceTag=f.tag;id.faceModel=s.ptr(f.unit+0x2a0);
            }
            if(!id.cinematic()&&!id.face&&otomoBody(s,row.unit,id.body)){
                id.face=row.unit;id.faceTag=row.tag;id.faceModel=id.body;
            }
            return s.current(a)&&(id.cinematic()||dataName(id.data,id.number));
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    static bool readPart(const Scenes<>& s,const Child& c,Attachment& out)noexcept{
        __try{
            out.part=c.unit;out.model=s.ptr(c.unit+0x2a0);if(!out.model)return false;
            auto path=reinterpret_cast<const char*>(out.model+12);
            auto n=strnlen_s(path,out.render.size());if(!n||n>=out.render.size())return false;
            memcpy(out.render.data(),path,n+1);
            return attached(s,c.parent,out);
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
};
struct Watch {
    std::unique_ptr<RawScene> raw;
    Aliases aliases;
    std::vector<Found> scene;
    uint64_t due{},checkPlugin{},scans{},scanUs{},maxUs{},misses{},overflow{};
    bool installed{};
    Recovery recovery;
    uint64_t triggered{};
    static bool heads(const Scenes<>& s,SceneHeads& out)noexcept{
        __try{return out.read(s);}
        __except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
    void wake(uint64_t now){recovery.wake(now);due=0;}
    void clear(){scene.clear();aliases.reset();due=0;recovery={};}
    void review(){aliases.review();due=0;}
    bool protects(const ActorRef& actor)const{return installed&&actor.kind==ActorKind::Local;}
    void poll(const ActorRef& local,const fs::path& root,uint64_t now){
        if(local.kind!=ActorKind::Local){if(!scene.empty())clear();return;}
        if(!installed&&now>=checkPlugin){
            checkPlugin=now+1000;
            installed=GetModuleHandleW(L"WorldMakeover.dll")!=nullptr;
        }
        if(!installed)return;
        auto s=worldScene();
        if(now>=recovery.nextProbe){
            SceneHeads sample{};
            if(heads(s,sample)){
                if(recovery.observe(sample,now)){++triggered;due=0;}
            }else{
                recovery.nextProbe=now+32;
                if(!scene.empty())due=0;
            }
        }
        if(now<due)return;
        due=now+recovery.interval(now);
        auto start=std::chrono::steady_clock::now();
        if(!raw)raw=std::make_unique<RawScene>();
        scene.clear();aliases.poll(now);
        if(!raw->collect(s)){++misses;due=now+32;return;}
        auto native=root/L"nativePC";
        for(unsigned i=0;i<raw->bodies;i++){
            const auto& body=raw->actors[i];
            Found found;bool any=false;
            // Ignore natural NPC hair and props in the same unit line.
            for(unsigned j=0;j<raw->partCount;j++){
                const auto& c=raw->parts[j];
                if(c.parent!=body.unit||c.line!=(body.tag==sceneActor?childLine:ordinaryPartLine))continue;
                Attachment att{};
                if(!RawScene::readPart(s,c,att))continue;
                View actual=att.render.data();
                if(privatePath(actual)){
                    any=true;
                    auto f=aliases.find(native,actual,now);
                    if(!f){
                        found.waiting=true;
                        auto pending=aliases.verified.find(actual);
                        found.missing|=pending!=aliases.verified.end()&&pending->second.retry>now;
                        if(!found.missing)due=now+32;
                        continue;
                    }
                    if(f->path.size()>=att.logical.size())continue;
                    att.digest=f->digest;
                    memcpy(att.logical.data(),f->path.c_str(),f->path.size()+1);
                }else att.logical=att.render;
                int slot=piece(att.logical.data());if(slot<0)continue;
                any=true;
                auto& dest=found.wear[slot];
                if(dest.part||found.collision&(1u<<slot)){
                    dest={};found.collision|=1u<<slot;due=now+32;
                }else dest=att;
            }
            if(!any)continue;
            found.owner=local;
            if(!raw->identify(s,body,found.owner))continue;
            if(scene.size()==capacity){++overflow;break;}
            scene.push_back(found);
        }
        if(now<recovery.burstUntil)due=std::min<uint64_t>(due,now+16);
        ++scans;
        auto us=uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count());
        scanUs+=us;maxUs=std::max(maxUs,us);
    }
};
}
