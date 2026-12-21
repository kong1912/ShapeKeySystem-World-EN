#pragma once
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include "NPC身份.hpp"

namespace sks {
// Steam 421810. A title character is retained after the selection screen closes.
// A pointer to it alone never authorizes a read for the UI or a buffer update.
enum class ActorKind : unsigned char { None, Local, Preview, Peer, Npc };
struct ActorRef {
    uintptr_t actor{},manager{},local{};
    uintptr_t players{},record{},token{},anchor{},anchorToken{};
    uintptr_t gui{},table{},window{},armor{},controller{};
    unsigned index{};
    ActorKind kind=ActorKind::None;
    npc::Identity character{};
    bool nonPlayer()const{return kind==ActorKind::Npc;}
    bool remote()const{return peer()||nonPlayer();}
    bool operator==(const ActorRef&)const=default;
    bool peer()const{return kind==ActorKind::Peer;}
    bool preview()const{return kind==ActorKind::Preview;}
    bool samePreview(const ActorRef& other)const{
        if(!preview()||!other.preview())return false;
        auto copy=*this;copy.index=other.index;copy.window=other.window;
        return copy==other;
    }
};
struct Roster {
    ActorRef primary;
    std::array<ActorRef,15> others{};
    unsigned count{};
    bool uncertain{},unanchored{},assembling{};
    uintptr_t selfRow{},selfToken{};unsigned homeSlot{};
};
struct GameReader {
    template<class T> T get(uintptr_t a)const {
        T v;std::memcpy(&v,reinterpret_cast<const void*>(a),sizeof v);return v;
    }
};
// A GUI registration can outlive its window during scene teardown. A failed
// read must not look like a legitimate null manager, token or controller.
// Use this reader for discovery and preview revalidation only, never per
// ordinary NPC or hunter draw. All reads are local to this process.
struct SceneSnapshotReader {
    mutable bool failed{};
    template<class T> static bool copy(uintptr_t address,T& value) noexcept {
        if(address<0x10000||address>0x7ffffffeffffull-sizeof(T))return false;
        const auto* source=reinterpret_cast<const void*>(address);
        MEMORY_BASIC_INFORMATION page{};
        if(!VirtualQuery(source,&page,sizeof(page))||page.State!=MEM_COMMIT||
           (page.Protect&(PAGE_NOACCESS|PAGE_GUARD))||
           address+sizeof(T)>reinterpret_cast<uintptr_t>(page.BaseAddress)+page.RegionSize)return false;
        // VirtualQuery alone cannot cover a concurrent release.
        SIZE_T copied{};
        return ReadProcessMemory(GetCurrentProcess(),source,&value,sizeof(T),&copied)&&copied==sizeof(T);
    }
    template<class T> T get(uintptr_t address)const noexcept {
        T v{};
        if(!failed&&copy(address,v))return v;
        failed=true;return {};
    }
    static bool windowVisible(uintptr_t window,uintptr_t expected) noexcept {
        // A stale unrelated entry may coexist with a live second registration.
        struct Header {uintptr_t type;uint32_t padding[3],flags;} h{};
        static_assert(offsetof(Header,flags)==0x14);
        return copy(window,h)&&h.type==expected&&(h.flags&16)!=0;
    }
};
template<class Reader=GameReader> struct Scenes {
    uintptr_t base;
    Reader read{};
    uintptr_t ptr(uintptr_t a)const{return read.template get<uintptr_t>(a);}
    uint32_t word(uintptr_t a)const{return read.template get<uint32_t>(a);}
    bool is(uintptr_t object,uintptr_t type)const{
        return object>=0x10000&&object<0x7ffffffeffffull&&ptr(object)==base+type;
    }
    static constexpr uintptr_t hunter=0x34a6d18, container=0x33fe5b0, entry=0x33fe588, select=0x3487740;
    bool suit(uintptr_t a)const{
        auto armor=ptr(a+0xc928);return armor&&ptr(armor)==a;
    }
    bool visible(uintptr_t window)const{
        if constexpr(requires{Reader::windowVisible(window,base+select);})
            return Reader::windowVisible(window,base+select);
        else return is(window,select)&&(word(window+0x14)&16)!=0;
    }
    bool recordCurrent(const ActorRef& a,uintptr_t row,uintptr_t token,uintptr_t hunterId)const{
        return row>=a.players+0x40&&row<a.players+0x40+16*0x740&&
            (row-a.players-0x40)%0x740==0&&is(row,entry)&&ptr(row+8)==token&&ptr(row+0x18)==hunterId;
    }
    bool current(const ActorRef& a)const{
        if(!a.actor||ptr(base+0x50139a0)!=a.manager||(a.manager?ptr(a.manager+0x50):0)!=a.local)return false;
        if(a.kind==ActorKind::Local)return a.actor==a.local&&is(a.actor,hunter);
        if(a.nonPlayer())
            return a.actor!=a.local&&is(a.local,hunter)&&npc::current(*this,a.actor,a.character);
        if(ptr(base+0x500eca0)!=a.players||!is(a.players,container))return false;
        if(a.peer()){
            return a.actor!=a.local&&is(a.local,hunter)&&is(a.actor,hunter)&&suit(a.actor)&&
                recordCurrent(a,a.anchor,a.anchorToken,a.local)&&recordCurrent(a,a.record,a.token,a.actor);
        }
        if(!a.preview()||a.local||!a.gui||!a.table||ptr(base+0x51c4640)!=a.gui||
           ptr(a.gui+0x278)!=a.table||ptr(a.players+0x58)!=a.actor||!is(a.actor,hunter)||!suit(a.actor))return false;
        // The two empty save rows retain the previous, fully rigged avatar. In
        // paired 421810 captures its uModel flags are 0x11 hidden / 0x13 shown.
        if((word(a.actor+0x14)&0x12)!=0x12||ptr(a.actor+0xc928)!=a.armor||
            ptr(a.actor+0x126c8)!=a.controller||!recordCurrent(a,a.record,a.token,a.actor))return false;
        auto n=word(a.gui+0x268),cap=word(a.gui+0x26c);
        return a.index<n&&n<=cap&&cap<=4096&&ptr(a.table+8*a.index)==a.window&&visible(a.window);
    }
    ActorRef foreground(const ActorRef& hint,bool scan)const{
        ActorRef a;
        a.manager=ptr(base+0x50139a0);
        a.local=a.manager?ptr(a.manager+0x50):0;
        if(a.local){
            a.kind=ActorKind::Local;a.actor=a.local;
            return current(a)?a:ActorRef{};
        }
        if(hint.preview()&&current(hint))return hint;
        // In 421810 a second registration remains visible on the gathering
        // hall page. Re-evaluate immediately when the first one disappears.
        if(!scan&&!hint.preview())return {};
        a.kind=ActorKind::Preview;
        a.gui=ptr(base+0x51c4640);
        if(!a.gui||!(a.table=ptr(a.gui+0x278)))return {};
        auto n=word(a.gui+0x268),cap=word(a.gui+0x26c);
        if(!n||n>cap||cap>4096)return {};
        // Reject an empty/hidden slot or a torn-down roster before walking
        // unrelated GUI objects. Recheck the same row and window at commit.
        a.players=ptr(base+0x500eca0);
        if(!is(a.players,container))return {};
        a.record=a.players+0x40;
        if(!is(a.record,entry))return {};
        a.token=ptr(a.record+8);a.actor=ptr(a.players+0x58);
        if(!is(a.actor,hunter)||(word(a.actor+0x14)&0x12)!=0x12||!suit(a.actor))return {};
        a.armor=ptr(a.actor+0xc928);a.controller=ptr(a.actor+0x126c8);
        for(unsigned reverse=n;reverse;--reverse){
            const unsigned i=reverse-1;
            auto candidate=ptr(a.table+i*8);
            if(!visible(candidate))continue;
            a.window=candidate;a.index=i;
            if(current(a)&&word(a.gui+0x268)==n&&word(a.gui+0x26c)==cap)return a;
            return {};
        }
        return {};
    }
    void peers(Roster& roster)const{
        roster.count=0;roster.uncertain=false;roster.unanchored=false;roster.assembling=false;
        roster.selfRow=roster.selfToken=0;roster.homeSlot=0;
        const auto& main=roster.primary;
        if(main.kind==ActorKind::Local)roster.uncertain=true;
        if(main.kind!=ActorKind::Local||!current(main)||!suit(main.actor))return;
        auto p=ptr(base+0x500eca0);
        if(!is(p,container))return;
        uintptr_t own{},ownToken{};
        unsigned n=0;bool building=false;
        for(unsigned i=0;i<16;++i){
            const auto rec=p+0x40+i*0x740;
            if(!is(rec,entry))continue;
            auto token=ptr(rec+8),actor=ptr(rec+0x18);
            if(!is(actor,hunter))continue;
            if(!suit(actor)){building=true;continue;}
            if(main.actor==actor){if(!own){own=rec;ownToken=token;}continue;}
            bool duplicate=false;
            for(unsigned j=0;j<n;j++)if(roster.others[j].actor==actor)duplicate=true;
            if(duplicate||n==roster.others.size())continue;
            auto& a=roster.others[n++];
            a=main;a.actor=actor;a.kind=ActorKind::Peer;
            a.players=p;a.record=rec;a.token=token;
        }
        // A list can lose its local anchor ahead of a scene transition. It
        // cannot authorize a peer pose, or prove that a shared source is alone.
        roster.assembling=building;
        if(!own){roster.unanchored=n!=0||building;return;}
        for(unsigned i=0;i<n;i++){
            auto a=roster.others[i];a.anchor=own;a.anchorToken=ownToken;
            if(current(a))roster.others[roster.count++]=a;
        }
        auto anchor=main;anchor.players=p;
        if(!current(main)||ptr(base+0x500eca0)!=p||!recordCurrent(anchor,own,ownToken,main.actor)){
            roster.count=0;roster.unanchored=true;return;
        }
        roster.selfRow=own;roster.selfToken=ownToken;roster.homeSlot=unsigned((own-p-0x40)/0x740)+1;
        roster.uncertain=building||roster.count!=n;
    }
};
inline Scenes<> worldScene(){return {reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))};}
// The local hunter pointer can stay constant across a lobby change. If a
// roster mark was present when this frame was sampled, it must still match
// at submit and at draw time. The title preview has its own identity checks.
struct LocalSeat {
    uintptr_t row{},token{};
    bool operator==(const LocalSeat&)const=default;
    bool current(const ActorRef& actor)const{
        if(!row)return true;
        if(actor.kind!=ActorKind::Local)return false;
        __try{
            auto scene=worldScene();
            auto ref=actor;ref.players=scene.ptr(scene.base+0x500eca0);
            return scene.is(ref.players,scene.container)&&scene.recordCurrent(ref,row,token,actor.actor)&&
                   scene.ptr(scene.base+0x500eca0)==ref.players;
        }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    }
};
inline ActorRef discoverActor(uintptr_t base,const ActorRef& last,bool scan){
    Scenes<SceneSnapshotReader> scene{base};
    auto result=scene.foreground(last,scan);
    return scene.read.failed?ActorRef{}:result;
}
inline bool previewCurrent(uintptr_t base,const ActorRef& ref){
    Scenes<SceneSnapshotReader> scene{base};
    return ref.preview()&&scene.current(ref)&&!scene.read.failed;
}
inline bool presentActor(const ActorRef& ref){
    __try{
        auto scene=worldScene();
        if(ref.preview())return previewCurrent(scene.base,ref);
        return scene.current(ref);
    }
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline ActorRef primaryActor(const ActorRef& last,bool scan){
    __try{return discoverActor(worldScene().base,last,scan);}
    __except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
inline void readPeers(Roster& roster){
    __try{worldScene().peers(roster);}
    __except(EXCEPTION_EXECUTE_HANDLER){roster.count=0;roster.uncertain=true;roster.unanchored=true;}
}
}
