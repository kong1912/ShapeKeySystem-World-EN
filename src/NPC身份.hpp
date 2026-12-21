#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace sks::npc {
// 421810. These are game-side objects. No reference to World Makeover's
// private maps, vtables or lock is retained. Only the main module is used.
inline constexpr uintptr_t managerOffset=0x51238c8, actorA=0x34a0d70,actorB=0x34a08f8,
    genericFace=0x3451520, storyFace=0x34a7868, armor=0x349fc20;
// Cinematic actors coexist with ordinary NPCs, sometimes sharing both
// model resources. Their own live body pose is the instance anchor.
inline constexpr uintptr_t sceneActor=0x3495658,sceneFace=0x3494da0;
inline constexpr unsigned actorLine=32,childLine=33,ordinaryPartLine=16;
inline constexpr unsigned capacity=48;
// Hints only. Never restore a binding from these addresses. An unchanged
// head does not imply unchanged membership, so a full scan is still due.
struct SceneHeads {
    uintptr_t units{};unsigned lines{};
    // Heads move as units are sorted, even without a single new character.
    // Occupancy is a trigger only; exact identities still come from collect.
    std::array<bool,4> occupied{};
    bool operator==(const SceneHeads&)const=default;
    template<class S> bool read(const S& s){
        units=s.ptr(s.base+managerOffset);
        if(units<65536||units>=0x7ffffffeffffull)return false;
        lines=s.word(units+0x3e38);
        if(lines<=ordinaryPartLine||lines>64)return false;
        constexpr unsigned watch[]={12,ordinaryPartLine,actorLine,childLine};
        for(unsigned i=0;i<occupied.size();i++)
            occupied[i]=lines>watch[i]&&s.ptr(units+0x80+watch[i]*0xf8)!=0;
        return units==s.ptr(s.base+managerOffset)&&lines==s.word(units+0x3e38);
    }
};
struct Recovery {
    SceneHeads previous{};
    uint64_t burstUntil{},nextProbe{},nextBurst{};
    void wake(uint64_t now){burstUntil=now+256;}
    bool observe(const SceneHeads& sample,uint64_t now){
        nextProbe=now+16;
        if(sample==previous)return false;
        bool replaced=sample.units!=previous.units;
        previous=sample;
        if(!replaced&&now<nextBurst)return false;
        nextBurst=now+750;wake(now);return true;
    }
    unsigned interval(uint64_t now)const{return now<burstUntil?16:100;}
};
inline bool actorTag(uintptr_t tag){return tag==actorA||tag==actorB||tag==sceneActor;}
inline bool faceTag(uintptr_t tag){return tag==genericFace||tag==storyFace||tag==sceneFace;}
inline constexpr uintptr_t faceOwnerOffset(uintptr_t tag){return tag==sceneFace?0xb70:0x998;}

// Only an NPC's own body stem can identify an actor. The optional numeric
// costume suffix may have a matching subdirectory. Reject extras and props.
inline unsigned sceneNumber(std::string_view path){
    if(!path.starts_with("npc\\npc")||path.size()<21||path.substr(10,5)!="\\mod\\")return 0;
    unsigned id=0;
    for(char c:path.substr(7,3)){
        if(c<'0'||c>'9')return 0;
        id=10*id+unsigned(c-'0');
    }
    auto name=path.substr(15);
    if(auto slash=name.find('\\');slash!=name.npos){
        if(name.substr(0,slash)!=name.substr(slash+1))return 0;
        name=name.substr(0,slash);
    }
    if(!name.starts_with(path.substr(4,6)))return 0;
    if(name.size()==6)return id;
    if(name.size()<8||name.size()>11||name[6]!='_')return 0;
    for(char c:name.substr(7))if(c<'0'||c>'9')return 0;
    return id;
}
struct Identity {
    uintptr_t units{},data{},body{},actorTag{},face{},faceModel{},faceTag{};
    unsigned number{};
    uintptr_t bodyRig{};
    unsigned bodyCount{};
    std::array<char,40> bodyName{};
    bool cinematic()const{return actorTag==sceneActor;}
    bool operator==(const Identity&)const=default;
};
struct Attachment {
    uintptr_t part{},model{};
    // May be a cache alias instead of a hunter path. Logical is only for
    // looking up saved bindings, never used as proof of ownership.
    std::array<char,64> render{},logical{};
    // Only private files have this proof. It travels with the resource
    // and is rechecked against the bytes actually passed to the decoder.
    uint64_t digest{};
    bool operator==(const Attachment&)const=default;
};
template<class S> inline bool current(const S& s,uintptr_t who,const Identity& id) {
    if(!id.units||!id.body||!id.data||id.number<1||id.number>999||
       !actorTag(id.actorTag)||s.ptr(s.base+managerOffset)!=id.units||
       !s.is(who,id.actorTag)||!(s.word(who+12)&14)||s.ptr(who+0x2a0)!=id.body)return false;
    if(id.cinematic()){
        // No uNpc data record or numeric field exists in this layout.
        if(!id.bodyRig||!id.bodyCount||id.bodyCount>1024||!id.bodyName[0]||
           s.ptr(who+0x4a8)!=id.data||s.word(who+0x4a0)!=id.bodyCount||
           s.ptr(id.body+0xa8)!=id.bodyRig||s.word(id.body+0xb0)!=id.bodyCount||
           std::strncmp(reinterpret_cast<const char*>(id.body+12),id.bodyName.data(),id.bodyName.size()))return false;
    }else if(s.ptr(who+0x13c88)!=id.data||(s.word(who+0x12608)&65535)!=id.number)return false;
    if(!id.face)return true; // Body identity only. Equipment still needs its own live attachment.
    if(id.face==who)return !id.cinematic()&&id.faceTag==id.actorTag&&id.faceModel==id.body;
    if((id.faceTag==sceneFace)!=id.cinematic())return false;
    return faceTag(id.faceTag)&&id.faceModel&&s.is(id.face,id.faceTag)&&
           (s.word(id.face+12)&14)&&s.ptr(id.face+faceOwnerOffset(id.faceTag))==who&&s.ptr(id.face+0x2a0)==id.faceModel;
}
template<class S> inline bool attached(const S& s,uintptr_t who,const Attachment& e){
    return e.model&&s.is(e.part,armor)&&(s.word(e.part+12)&14)&&
        s.ptr(e.part+0x548)==who&&s.ptr(e.part+0x2a0)==e.model&&
        !std::strncmp(reinterpret_cast<const char*>(e.model+12),e.render.data(),e.render.size());
}
}
