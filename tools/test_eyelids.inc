// Synthetic Steam 421810 layout. No live module, game files or face records.
void eyelidTest(){
    using namespace sks::eyelids;
    {
        auto settings=dedicatedSettings({.25f,-.5f,.6f,-.9f});
        auto map=Map::prepare(settings.actual,settings.reference);
        check(settings.enabled()&&map&&!map->identity,"dedicated eye spacing");
        auto open=map->apply({.25f,-.5f,.6f,-.9f});
        auto wink=map->apply({-.2f,-.2f,.6f,-.9f});
        auto half=map->apply({.25f,-.125f,.15f,-.6f});
        check(open&&wink&&half&&std::abs(open->gap(true)-1.43f)<1e-5f&&
              std::abs(open->gap(false)-1.4f)<1e-5f&&wink->gap(true)==0&&wink->gap(false)==open->gap(false)&&
              std::abs(half->gap(true)-.715f)<1e-5f&&std::abs(half->gap(false)-.7f)<1e-5f&&
              open->gap(true,true)==.75f,"independent lids, single wink, partial and original");
        check(!dedicatedSettings({.25f,.5f,.6f,-.9f}).enabled()&&
              !dedicatedSettings({.25f,-.5f,NAN,-.9f}).enabled(),"implausible bind pose");
    }
    const auto base=uintptr_t(GetModuleHandleW(nullptr));
    Bytes unit(0x1200),model(0x200),tracks(0xb0),table(24+393*32),rates(1600*16),rest(393*16);
    std::array<Bytes,4> keys;
    constexpr size_t edit=0xf40;
    constexpr unsigned rows[]={76,88,115,127};
    auto addr=[](const Bytes& bytes){return uintptr_t(bytes.data());};
    put(unit,0,base+0x3451520);put(unit,0x998,uintptr_t(123));
    put(unit,edit,base+0x34514a0);put(unit,edit+8,addr(tracks));put(unit,edit+16,addr(rates));
    put(unit,edit+48,addr(rest));put(unit,edit+56,393u);put(unit,edit+0x114,1u);
    put(unit,edit+0x11a,uint8_t(3));put(tracks,0xa8,addr(table));put(table,6,uint16_t(393));
    put(model,0xb0,132u);
    strcpy_s(reinterpret_cast<char*>(model.data()+12),120,R"(pl\f_face\face000\mod\f_face000)");
    for(unsigned j=0;j<4;j++){
        unsigned i=rows[j],d=24+32*i;
        float b=(j&1)?-.808655f:.356329f;
        keys[j].resize(501*12);
        for(unsigned k=0;k<=500;k++)put(keys[j],k*12+4,b);
        put(keys[j],206*12+4,b+.25f);
        put(rest,16*i+4,b);
        put(table,d,addr(keys[j]));put(table,d+12,501u*12);put(table,d+16,1u);put(table,d+20,1u);put(table,d+28,bones[j]);
        auto k=11+200*(1+j%2);
        put(rates,16*k+4,1.f);
        put(rates,16*(k+103)+4,1.2f);
        put(rates,16*(k+105)+4,j%2?.5f:1.2f);
    }
    FacePose f;auto& id=f.rig;
    id={123,addr(unit),addr(model),567,678,132};f.eyeLayout=true;
    check(f.prepareEyes(id)&&f.eyeMap.identity&&f.eyeSettings.path==Path::native,"reference identity");
    unit[edit+0x11a]=5;
    check(!f.canPresentFace(id)&&f.prepareEyes(id)&&!f.eyeMap.identity,"edit change with identical pose");
    auto y=f.eyeMap.apply({.5f,-.2f,.4f,-.3f});
    check(y&&y->raw[0]==.5f&&std::abs(y->reference[0]-.25f)<1e-5f&&y->gap(true)!=y->gap(false),"per-bone scales");
    auto bad=f.eyeSettings.actual;bad.scale[1]=0;
    check(!Map::prepare(bad,bad)&&!f.eyeMap.apply({NAN,0,0,0}),"invalid scale or sample");
    static Reply reply;
    static int status=WMP_FACE_OK;
    reply={sizeof(Reply),WMP_FACE_ABI_V1,{sizeof(Request),1,id.actor,id.face,id.model,id.skeleton,id.pose,id.count,0},
        99,124,1,1,addr(tracks),addr(rates),addr(rest),WMP_FACE_DONOR_V1,1};
    reply.edit118[2]=3;
    testProvider=[](const Request*,Reply* out,uint32_t size)->int32_t{
        if(size!=sizeof(Reply)||out->abi!=WMP_FACE_ABI_V1)return WMP_FACE_INCOMPATIBLE;
        *out=reply;return status;
    };
    check(!f.canPresentFace(id)&&f.prepareEyes(id)&&f.eyeMap.identity&&f.eyeSettings.source==124,"provider donor");
    auto first=f.generation;
    FacePose::Snapshot snap{};
    check(f.stableEyes(id,f.firstEyes,snap),"matched final sample");
    ++reply.publication;
    check(!f.stableEyes(id,f.firstEyes,snap)&&f.prepareEyes(id)&&f.generation==first,"publication boundary");
    reply.target.pose=++id.pose;
    check(f.prepareEyes(id)&&f.generation==first,"rotating pose");
    reply.finalY[1]=.25f;
    check(f.prepareEyes(id)&&!f.stableEyes(id,f.firstEyes,snap),"published final Y mismatch");
    reply.finalY[1]=0;
    RawFace out;f.accepted.set(BlinkL,.5f);f.lastAccepted=FacePose::Clock::now();
    check(f.hold(id,out),"same source hold");
    f.hasConfirmed=true;
    const auto confirmed=f.lastAccepted;
    status=WMP_FACE_UPDATING;
    check(!f.prepareEyes(id)&&!f.stableEyes(id,f.firstEyes,snap),"writer cannot publish a sample");
    check(f.hold(id,out)&&out.value[BlinkL]==.5f&&f.strength==1&&f.canPresentFace(id)&&
        f.lastAccepted==confirmed&&f.generation==first&&f.commits==0,"reuse confirmed donor during update only");
    auto foreign=id;foreign.actor++;
    check(!f.canPresentFace(foreign),"busy foreign actor");
    foreign=id;foreign.skeleton++;
    check(!f.canPresentFace(foreign),"busy foreign skeleton");
    foreign=id;foreign.pose=0;
    check(!f.canPresentFace(foreign),"busy absent pose");
    put(unit,edit+16,addr(rates)+16);
    check(!f.canPresentFace(id),"busy resource change");
    put(unit,edit+16,addr(rates));
    status=WMP_FACE_UNCERTAIN;
    check(!f.canPresentFace(id)&&!f.hold(id,out),"ambiguous publication");
    status=WMP_FACE_UPDATING;
    f.lastAccepted=FacePose::Clock::now()-std::chrono::milliseconds(65);
    check(!f.hold(id,out)&&!f.canPresentFace(id),"writer timeout");
    status=WMP_FACE_OK;
    ++reply.revision;
    check(!f.hold(id,out)&&f.prepareEyes(id)&&!f.accepted.valid.any()&&f.generation==first+1,"revision invalidation");
    ++reply.source;
    check(!f.canPresentFace(id)&&f.prepareEyes(id)&&f.generation==first+2,"donor change");
    ++reply.instance;
    check(!f.canPresentFace(id)&&f.prepareEyes(id)&&f.generation==first+3,"instance change");
    reply.target.owner=777;
    check(!f.prepareEyes(id),"foreign target");
    reply.target.owner=id.actor;
    reply.tracks++;
    check(!f.prepareEyes(id),"foreign resource");
    reply.tracks--;status=WMP_FACE_UPDATING;
    check(!f.prepareEyes(id)&&!f.canPresentFace(id),"unpublished");
    status=WMP_FACE_MISSING;
    check(f.prepareEyes(id)&&f.eyeMap.identity&&f.eyeSettings.path==Path::unknown,"missing snapshot");
    status=WMP_FACE_OK;
    reply.mode=WMP_FACE_NATIVE_V1;reply.source=id.actor;
    check(f.prepareEyes(id)&&f.eyeSettings.path==Path::snapshot,"native snapshot");
    status=WMP_FACE_UPDATING;
    f.accepted.set(BlinkL,.5f);f.hasConfirmed=true;f.lastAccepted=FacePose::Clock::now();
    check(!f.canPresentFace(id),"busy native edit changed");
    unit[edit+0x11a]=3;
    check(f.canPresentFace(id),"busy native unchanged");
    unit[edit+0x11a]=5;
    status=WMP_FACE_OK;
    testProvider=nullptr;
    check(f.prepareEyes(id)&&!f.eyeMap.identity,"module removal");
    put(table,24+32*rows[0]+12,12u);
    check(f.prepareEyes(id)&&f.eyeMap.identity&&f.eyeSettings.path==Path::unsupported,"short table");
    put(table,24+32*rows[0]+12,501u*12);
    strcpy_s(reinterpret_cast<char*>(model.data()+12),120,R"(pl\m_face\face000\mod\m_face000)");
    put(unit,edit+0x114,0u);unit[edit+0x11a]=0;
    check(f.prepareEyes(id)&&f.eyeMap.identity&&f.eyeSettings.path==Path::native,"male reference");
    f.eyeLayout=false;
    check(f.prepareEyes(id)&&f.eyeSettings.path==Path::original,"unverified face");
    std::cout<<"PASS eye mapping, identity, source revisions, publication, hold, fallback and rig separation\n";
}
