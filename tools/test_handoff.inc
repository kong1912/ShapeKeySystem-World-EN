namespace mountTest {
struct Slot {
    bool ready{};uint64_t epoch{};
    struct Part {Equipped id;std::vector<int> rows;uint64_t generation{};std::shared_ptr<Model> model;} active;
};
#include "组合装配.inc"
void run(){
    for(bool detailed:{false,true}){
        Slot s{};s.ready=true;s.epoch=1;s.active.id.model=123;s.active.id.part=234;
        auto describe=[&]{return CombinePiece::describe(s,detailed);};
        auto empty=describe();
        for(int i=0;i<120;++i){
            s.ready=!s.ready;++s.epoch;
            check(describe()==empty,"unkeyed piece invalidated sibling leases");
        }
        s.active.rows.push_back(1);auto keyed=describe();
        check(keyed!=empty,"first keyed row ignored");
        ++s.epoch;check(describe()!=keyed,"keyed remount kept stale leases");
        s.ready=false;check(describe()==empty,"missing keyed slot retained");
    }
}
}
// A user gesture and a stored manual value have different precedence. Drive
// the actual lease path and check the vertex as well as the published weight.
void handoffTest(){
    mountTest::run();
    Mesh m{};m.relative=true;m.count=1;m.stride=12;m.neutral.resize(12);
    m.keys.resize(34); // also exercise the sparse publication path after release
    for(size_t i=1;i<m.keys.size();++i){
        auto& k=m.keys[i];k.name="key"+std::to_string(i);k.high=1;k.mask=-1;
    }
    auto& k=m.keys[1];k.value=1;k.rows.push_back({0,{8,0,0}});
    EquippedRow row{};row.part=2;row.mesh=&m;row.id={"pl/test",0};row.signature=meshSignature(m);
    for(unsigned kind:{WSK_LOCAL,WSK_PREVIEW}){
        combo::Snapshot a;a.actor.kind=kind;a.actor.status=WSK_OK;
        a.add(m,2,row.id.first,1,2);a.initialize({});
        auto& published=a.keys[0];
        InputPose input;input.mode="auto";
        RowSettings edit;
        uint64_t now=100;
        auto request=[&](unsigned id,float value,int expected,bool release=false){
            WSK_Edit e{};e.op=WSK_VALUE;e.key=id;e.priority=25;e.ttlMs=1000;
            e.exitMs=100;e.value=value;e.release=release;
            WSK_Result r{};
            check(combo::applyEdit(a,"WorldDiff",e,r,now)==expected,"direct edit status");
        };
        auto frame=[&](float expected){
            a.begin(now);a.planFrame(input,now,-1);
            auto pose=resolvePose(input,&edit,{},0,&m);
            a.mix(2,0,pose,&edit,now);
            Bytes vb;evaluateInto(vb,m,pose.weights,pose.time,&pose.enabled);
            check(at<float>(vb,0)==8*expected&&published.initial==1&&published.current==expected,
                  "panel / API / vertex disagreement");
        };
        frame(1);
        edit.following[k.name]=.25f; // restored profile, no new gesture
        request(1,1,WSK_PENDING);request(2,.5f,WSK_PENDING);frame(1);
        auto wrong=row;wrong.signature+="x";a.panelEdit(wrong,1,true);frame(1);
        a.panelEdit(row,1,true);check(!a.controlledValue(row,1),"stale thumb after release");
        edit.following.clear();frame(1); // a frame already in flight
        edit.following[k.name]=0;
        for(int i=0;i<180;++i){
            now+=16;frame(0);
            if(i%10==0){request(1,1,WSK_CONFLICT);request(2,.5f,WSK_PENDING);}
            check(a.keys[1].current==.5f&&!published.owner[0]&&published.target==0&&
                  (published.flags&WSK_MANUAL)&&!(published.flags&WSK_BLENDING),"renewal or unrelated key");
        }
        edit.following[k.name]=.375f;a.panelEdit(row,1,true);frame(.375f);
        request(1,0,WSK_PENDING);frame(0);
        check(a.controlledValue(row,1)==0,"new external zero");
        edit.following.clear();edit.manual[k.name]=.625f;a.panelEdit(row,1,false);frame(.625f);
        edit.manual.clear();edit.following[k.name]=.375f;frame(0); // older master
        a.panelEdit(row,1,true);frame(.375f);
        edit.following.clear();frame(0); // Follow returns to the live external value
        request(1,1,WSK_OK,true);frame(0);now+=50;frame(.5f);now+=50;frame(1);
        request(2,0,WSK_OK,true);frame(1);now+=150;frame(1);frame(1);frame(1);
        check(!published.owner[0]&&!(published.flags&WSK_MANUAL),"stale manual after return");
    }
    std::cout<<"PASS exported 1, explicit zero, panel and WSK handoff, heartbeat, follow, sparse publication\n";
}
