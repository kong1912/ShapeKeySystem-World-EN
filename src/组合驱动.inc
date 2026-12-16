// One roster transaction. Failed frames cannot leave an old target addressable.
struct CombineSweep {
    combo::Registry& registry=combo::service();
    int exceptions=std::uncaught_exceptions();
    CombineSweep(){
        if(registry.rescan.exchange(false)){
            registry.reload();
            std::lock_guard guard(panel.lock);++panel.reloadRequest;
        }
        ++registry.frame;
    }
    ~CombineSweep(){
        if(std::uncaught_exceptions()>exceptions)++registry.frame;
        registry.sweep();
    }
};
static float actorHealth(const ActorRef& ref){
    if(ref.preview()||ref.nonPlayer()||!presentActor(ref))return -1;
    __try {
        auto stats=field<uintptr_t>(ref.actor,0x7630);
        if(!stats)return -1;
        auto hp=field<float>(stats,0x64),max=field<float>(stats,0x60);
        if(std::isfinite(hp)&&hp>=0&&max>0&&max<100000&&stats==field<uintptr_t>(ref.actor,0x7630)&&presentActor(ref))
            return std::clamp(hp/max*100.f,0.f,100.f);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return -1;
}
static void bindCombos(Driver& d,uint64_t scan,uintptr_t anchor,uintptr_t token){
    auto& db=combo::service();
    d.combination={};d.animateCombo=false;
    if(!db.requested||!d.hasKeys())return;
    try{
        auto& who=d.subject;
        CombineMount m{who,d.encounter,anchor,token,scan,d.mounted.id};
        for(unsigned i=0;i<5;i++)if(d.parts[i].ready){
            auto& s=d.parts[i];
            m.epochs[i]=s.epoch;m.models[i]=s.active.id.model;m.attachments[i]=s.active.id.part;
        }
        std::lock_guard guard(db.lock);
        auto it=db.actors.find(m.id);
        if(it==db.actors.end()||m!=d.mounted){
            if(it!=db.actors.end())db.actors.erase(it);
            combo::Snapshot fresh;auto& a=fresh.actor;
            a.actor=who.actor;a.record=who.peer()?who.record:anchor;a.token=who.peer()?who.token:token;
            a.face=who.nonPlayer()?who.character.face:d.face.rig.face;
            a.slot=who.peer()?unsigned((who.record-who.players-0x40)/0x740):UINT_MAX;
            a.npc=who.nonPlayer()?who.character.number:0;
            a.kind=who.nonPlayer()?(who.character.cinematic()?WSK_CINEMATIC:WSK_NPC):
                who.peer()?WSK_PEER:who.preview()?WSK_PREVIEW:WSK_LOCAL;
            a.status=WSK_PENDING;a.healthPercent=-1;a.motion=UINT_MAX;
            for(unsigned i=0;i<5;i++)if(d.parts[i].ready){
                auto& p=d.parts[i].active;
                for(auto& row:p.rows)fresh.add(*row.mesh,i,p.id.path,p.id.part,p.id.model);
            }
            fresh.initialize(db.library);
            m.id=++db.sequence;a.target={m.id,++db.revision};
            it=db.actors.emplace(m.id,std::move(fresh)).first;
            d.mounted=m;d.reusable=false;
        }
        auto& node=it->second;
        d.combination=node.actor.target;
        node.actor.face=who.nonPlayer()?who.character.face:d.face.rig.face;
        node.seen=db.frame;
        d.animateCombo=node.dirty||node.active||!node.leases.empty()||node.automatic||node.audition;
    }catch(...){d.combination={};}
}
static void planCombos(Driver& d,InputPose& input,uint64_t now){
    if(!d.combination.id)return;
    auto& db=combo::service();
    static combo::Capture camera; // pose worker only
    bool health=false,motion=false,capture=false;
    {
        std::lock_guard guard(db.lock);
        auto a=db.lookup(d.combination);if(!a)return;
        if(a->auditionPending)++db.revision;
        a->begin(now);health=a->needsHealth;motion=a->needsMotion;
        capture=!d.subject.remote()&&a->loaded&&a->loaded->capture;
    }
    if(capture)camera.poll(d.combination.id,now,db.dir.parent_path()/L"mocap/live.json");
    else if(!d.subject.remote())camera={};
    float hp=health?actorHealth(d.subject):-1;
    if(motion&&input.motion==UINT_MAX&&!d.subject.nonPlayer()&&!d.subject.preview()){
        unsigned id{};float frame{};
        if(nativeMotion(d.subject,id,frame)&&(!d.subject.peer()||(id&&id!=65535))){input.motion=id;input.frame=frame;}
    }
    std::lock_guard guard(db.lock);
    if(auto a=db.lookup(d.combination)){
        auto old=combo::S(a->actor.preset);
        a->planFrame(input,now,hp,capture?&camera:nullptr);
        if(old!=a->actor.preset)++db.revision;
    }
}
static void acceptCombos(Driver& d,bool ok){
    if(!d.combination.id)return;
    auto& db=combo::service();std::lock_guard guard(db.lock);
    auto n=db.lookup(d.combination);if(!n)return;
    for(unsigned i=0;i<5;i++){
        auto& s=d.parts[i];
        if((s.ready?s.epoch:0)!=d.mounted.epochs[i])ok=false;
        if(s.ready)for(auto& row:s.active.rows)if(!row.evaluated)ok=false;
    }
    if(!ok){db.actors.erase(d.combination.id);++db.revision;}
    else n->actor.status=n->paused?WSK_DISABLED:
        d.subject.nonPlayer()&&(!d.faceWindow.used||!d.face.npcRig.compatible||!d.expected.face)?WSK_UNAVAILABLE:
        n->tie&&!n->loaded?WSK_CONFLICT:WSK_OK;
}
