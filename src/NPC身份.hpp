#pragma once
#include <array>
#include <cstdint>
#include <cstring>

namespace sks::npc {
// 421810. These are game-side objects. No reference to World Makeover's
// private maps, vtables or lock is retained. Only the main module is used.
inline constexpr uintptr_t managerOffset=0x51238c8, actorA=0x34a0d70,actorB=0x34a08f8,
    genericFace=0x3451520, storyFace=0x34a7868, armor=0x349fc20;
inline constexpr unsigned capacity=48;
inline bool actorTag(uintptr_t tag){return tag==actorA||tag==actorB;}
inline bool faceTag(uintptr_t tag){return tag==genericFace||tag==storyFace;}
struct Identity {
    uintptr_t units{},data{},body{},actorTag{},face{},faceModel{},faceTag{};
    unsigned number{};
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
       !s.is(who,id.actorTag)||!(s.word(who+12)&14)||s.ptr(who+0x2a0)!=id.body||
       s.ptr(who+0x13c88)!=id.data||(s.word(who+0x12608)&65535)!=id.number)return false;
    if(!id.face)return true; // diagnostics only, never a substitute face
    if(id.face==who)return id.faceTag==id.actorTag&&id.faceModel==id.body;
    return faceTag(id.faceTag)&&id.faceModel&&s.is(id.face,id.faceTag)&&
           (s.word(id.face+12)&14)&&s.ptr(id.face+0x998)==who&&s.ptr(id.face+0x2a0)==id.faceModel;
}
template<class S> inline bool attached(const S& s,uintptr_t who,const Attachment& e){
    return e.model&&s.is(e.part,armor)&&(s.word(e.part+12)&14)&&
        s.ptr(e.part+0x548)==who&&s.ptr(e.part+0x2a0)==e.model&&
        !std::strncmp(reinterpret_cast<const char*>(e.model+12),e.render.data(),e.render.size());
}
}
