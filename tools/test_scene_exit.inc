// Synthetic selection scene. All backing storage belongs to this test.
struct ExitSceneFixture {
    uintptr_t mem=uintptr_t(VirtualAlloc(nullptr,0x230000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    uintptr_t base=mem-0x5000000,manager=mem+0x30000,players=mem+0x40000,actor=mem+0x50000,
              armor=mem+0x70000,gui=mem+0x80000,table=mem+0x90000,window=mem+0xa0000,
              retired=mem+0xb0000,second=mem+0xc0000;
    static void set(uintptr_t addr,uintptr_t v){std::memcpy(reinterpret_cast<void*>(addr),&v,sizeof(v));}
    static void flag(uintptr_t addr,unsigned v){std::memcpy(reinterpret_cast<void*>(addr),&v,sizeof(v));}
    ExitSceneFixture(){
        check(mem>0x5000000,"scene fixture allocation");
        set(base+0x50139a0,manager);set(base+0x51c4640,gui);set(base+0x500eca0,players);
        set(players,base+Scenes<>::container);set(players+0x40,base+Scenes<>::entry);
        set(players+0x48,42);set(players+0x58,actor);set(actor,base+Scenes<>::hunter);
        flag(actor+0x14,0x13);set(actor+0xc928,armor);set(armor,actor);
        flag(gui+0x268,2);flag(gui+0x26c,4);set(gui+0x278,table);
        set(table,window);set(table+8,retired);
        for(auto p:{window,second,retired}){set(p,base+Scenes<>::select);flag(p+0x14,16);}
    }
    ~ExitSceneFixture(){if(mem)VirtualFree(reinterpret_cast<void*>(mem),0,MEM_RELEASE);}
    static void protect(uintptr_t address,DWORD flags){
        DWORD old{};
        check(!!VirtualProtect(reinterpret_cast<void*>(address),4096,flags,&old),"scene test protection");
    }
};
#ifndef SKS_EXIT_BASELINE
void sceneExitTest(){
    ExitSceneFixture f;
    auto choose=[&](const ActorRef& last={},bool scan=true){return discoverActor(f.base,last,scan);};
    auto a=choose();
    check(a.preview()&&a.window==f.retired&&previewCurrent(f.base,a),"live preview");
    f.protect(f.retired,PAGE_NOACCESS);
    check(!previewCurrent(f.base,a),"retired cached window");
    auto b=choose(a,false);
    check(b.preview()&&b.window==f.window&&b.samePreview(a),"stale entry and active second window");
    f.set(f.table,0);
    check(!choose().actor&&!choose(b,false).actor,"retired only");
    f.protect(f.retired,PAGE_READWRITE|PAGE_GUARD);
    check(!choose().actor,"guarded window");
    MEMORY_BASIC_INFORMATION info{};
    check(VirtualQuery(reinterpret_cast<void*>(f.retired),&info,sizeof(info))&&(info.Protect&PAGE_GUARD),"guard consumed");
    f.protect(f.retired,PAGE_READWRITE);
    check(!!VirtualFree(reinterpret_cast<void*>(f.retired),4096,MEM_DECOMMIT),"retire window");
    check(!choose().actor,"decommitted window");
    f.set(f.table,f.window);f.set(f.table+8,f.second);f.flag(f.second+0x14,0);
    check(choose()==b,"resume surviving registration");
    for(auto page:{f.manager,f.players,f.actor,f.armor,f.gui,f.table,f.window,f.actor+0x12000}){
        f.protect(page,PAGE_NOACCESS);
        check(!choose().actor&&!choose(b,false).actor&&!previewCurrent(f.base,b),"torn-down scene accepted");
        f.protect(page,PAGE_READWRITE);
        check(choose()==b,"fresh preview after restore");
    }
    f.flag(f.actor+0x14,0x11);check(!choose().actor,"hidden avatar");
    f.flag(f.actor+0x14,0x13);f.set(f.players+0x48,43);
    check(!previewCurrent(f.base,b)&&choose().token==43,"row reused");
    f.set(f.manager+0x50,f.actor);f.protect(f.table,PAGE_NOACCESS);
    check(choose().kind==ActorKind::Local,"local has priority over stale GUI");
    f.set(f.manager+0x50,0);f.set(f.base+0x500eca0,0);
    check(!choose().actor,"missing roster");
    f.set(f.base+0x500eca0,f.players);f.set(f.base+0x50139a0,0);
    f.protect(f.table,PAGE_READWRITE);
    check(choose().preview()&&!choose({},false).actor,"title without manager and idle throttling");
    std::cout<<"PASS scene teardown, retired and guarded windows, preview handoff, recovery, local priority\n";
}
#endif
