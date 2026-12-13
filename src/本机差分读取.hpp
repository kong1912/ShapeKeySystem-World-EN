#pragma once
#include "全身镜姿态.hpp"
namespace sks::mirror {
// Optional read-only consumer of the local WorldDiff104 telemetry. It has no actor column.
// A model/query can have multiple rows, so never pick "the last one" on a collision.
struct DiffView {
    struct Row {
        LONG ready; char path[256];
        unsigned index,material,group;
        uint64_t resource,query;
        char name[128]; unsigned hash,meshCount,materialCount,lod;
        LONG hide,hits,hiddenHits,tick,original;
    };
    struct Table {
        unsigned magic,version,pid,capacity;
        LONG ready,enabled,count,overflow,heartbeat,error;
        char message[256]; Row rows[8192];
    };
    static_assert(sizeof(Row)==456 && offsetof(Table,rows)==296 && offsetof(Row,hide)==432);
    struct Binding {uintptr_t model{},queries{};bool owner{};};
    using Bindings=std::array<Binding,slots>;
    HANDLE file{};
    const volatile Table* table{};
    uint64_t lastTry{},lastSample{},lastOutfit{};
    std::array<Masks,slots> cached{};
    std::array<DWORD,slots> recent{};
    ~DiffView(){close();}
    void close(){
        if(table)UnmapViewOfFile(const_cast<const Table*>(table));
        if(file)CloseHandle(file);
        table=nullptr;file=nullptr;lastSample=lastOutfit=lastTry=0;recent={};cached={};
    }
    void connect(uint64_t now){
        if(table||now-lastTry<1500)return;
        lastTry=now;
        wchar_t name[72];swprintf_s(name,L"Local\\WorldDiff104_%lu",GetCurrentProcessId());
        file=OpenFileMappingW(FILE_MAP_READ,FALSE,name);
        if(file)table=static_cast<const volatile Table*>(MapViewOfFile(file,FILE_MAP_READ,0,0,sizeof(Table)));
        if(file&&!table){CloseHandle(file);file=nullptr;}
    }
    static bool matches(const Row& r,const Outfit::Piece& p,const Binding& b,DWORD time){
        unsigned i=r.index;
        return b.owner&&b.model&&b.queries&&r.ready==1&&r.hits>0&&time-DWORD(r.tick)<350&&
            r.resource==b.model&&r.query==b.queries+80ull*i&&r.meshCount==p.rows&&i<p.rows&&i<rowLimit&&
            r.material==p.materials[i]&&r.group==p.groups[i]&&r.lod==p.lod[i]&&
            !_strnicmp(r.path,p.path.c_str(),sizeof(r.path))&&
            (r.hide==0||r.hide==1)&&(r.original==0||r.original==1);
    }
    void sample(Body& body,const Bindings& ids,uint64_t now){
        connect(now);
        const auto& suit=*body.outfit;
        if(lastOutfit!=suit.change){
            recent={};cached={};lastSample=0;lastOutfit=suit.change;
        }
        const DWORD t=DWORD(now);
        if(!table||table->magic!=0x34304457||table->version!=104||table->pid!=GetCurrentProcessId()||
           table->capacity!=8192||table->ready!=1||!table->enabled||t-DWORD(table->heartbeat)>=5000){
            recent={};cached={};return;
        }
        if(now-lastSample>=25){
            lastSample=now;
            std::array<Masks,slots> next{};
            std::array<bool,slots> conflict{};
            LONG n=std::clamp<LONG>(LONG(table->count),0,8192);
            for(int j=0;j<n;j++){
                const auto& v=table->rows[j];
                if(v.ready!=1||t-DWORD(v.tick)>=350)continue;
                auto key=v.resource;
                for(unsigned s=0;s<slots;s++){
                    if(!key||ids[s].model!=key||!ids[s].owner)continue;
                    LONG stamp=v.tick,hits=v.hits;
                    Row r;memcpy(&r,const_cast<const Row*>(&v),sizeof(r));
                    MemoryBarrier();
                    if(v.ready!=1||stamp!=v.tick||hits!=v.hits||!matches(r,suit.pieces[s],ids[s],t))continue;
                    auto& mask=next[s];
                    if(mask.observed[r.index])conflict[s]=true;
                    mask.observed.set(r.index);
                    mask.hidden.set(r.index,r.hide!=0||r.original==0);
                }
            }
            for(unsigned s=0;s<slots;s++){
                if(!ids[s].owner||conflict[s]){cached[s]={};recent[s]=0;continue;}
                auto& mask=next[s];
                // Keep a short grace period for intermittent, off-camera or partially published rows.
                if(mask.observed.any()&&(mask.observed.count()==suit.pieces[s].rows||!recent[s]||t-recent[s]>=350)){
                    cached[s]=mask;recent[s]=t;
                }else if(t-recent[s]>=500){cached[s]={};recent[s]=0;}
            }
        }
        body.mask=cached;
        for(auto& m:cached)body.observed+=unsigned(m.observed.count());
    }
};
}
