void linkedTest(const fs::path& out){
    const std::string head="pl/f_equip/pl105_0000/helm/mod/f_helm105_0000";
    const std::string arm="pl/f_equip/pl105_0000/arm/mod/f_arm105_0000";
    const std::string other="pl/f_equip/pl106_0000/arm/mod/f_arm106_0000";
    const auto id=linked::id(head,"Eye");
    check(id==linked::id("PL\\F_EQUIP\\PL105_0000\\BODY\\mod\\foo","Eye_lOd12"),"linked path and LOD");
    for(auto name:{"eye","Eye.LOD0","Eye_LOD","Eye_LOD1.001","Eye LOD5","Eye.L","Eye_R","Eye2","Eye_LOD2x"})
        check(linked::id(arm,name)!=id,"preserve raw spelling");
    for(auto path:{"pl/m_equip/pl105_0000/helm","pl/f_equip/pl105_0001/arm","pl/f_equip/pl105_00001/body"})
        check(linked::id(path,"Eye")!=id,"set boundary");
    check(linked::id("custom/a","Eye")!=linked::id("custom/b","Eye"),"unknown model boundary");
    auto mesh=[](unsigned i,std::string name,float hi=1.f){
        Mesh m{};m.ordinal=i;m.materialName="mat"+std::to_string(i);m.relative=true;m.keys.resize(2);
        Key& k=m.keys[1];k.name=name;k.low=-.5f;k.high=hi;k.value=.2f;
        return m;
    };
    auto empty=mesh(0,"empty");
    check(linked::noDelta(empty,1),"empty copy");
    empty.keys[0].rows.emplace_back();
    check(!linked::noDelta(empty,1),"parent displacement");
    empty.keys[0].rows.clear();empty.keys[1].normals.emplace_back();
    check(!linked::noDelta(empty,1),"v2 normal-only key");
    auto time=mesh(3,"Eye");time.relative=false;time.keys[1].frame=10;
    auto a=std::make_shared<Model>();a->meshes={mesh(0,"Eye",.4f),mesh(1,"Eye_LOD1"),mesh(2,"eye"),time};
    auto b=std::make_shared<Model>();b->meshes={mesh(5,"Eye")};
    std::array<SlotView,modelSlots> slots{};
    slots[0]={head,a,true};slots[2]={arm,b,true};slots[3]={other,b,true};
    check(combo::table(WSK_ABI,sizeof(WSK_API))->features&WSK_INDEPENDENT_FACE,"independent face feature");
    static_assert(modelSlots==6&&faceSlot==5);
    auto facePreset=combo::parse("WSK1 test local * 0\ngroup g a 1 0 0 0\noption a\nkey 5 * * Eye 0.5\n");
    check(facePreset.groups.at(0).options.at(0).keys.at(0).part==faceSlot,"independent face preset");
    const char* face=R"(pl\f_face\face004\mod\f_face004)";
    check(independentFacePath(face)&&independentFacePath("PL/M_FACE/FACE999/MOD/M_FACE999")&&
          !independentFacePath("pl/f_face/face004/mod/f_face003")&&!independentFacePath("pl/f_face/face004/mod/m_face004")&&
          !independentFacePath("pl/f_face/face004/mod/f_face004.bak")&&!independentFacePath(head),"face resource grammar");
    {
        auto withFace=slots;withFace[faceSlot]={face,b,true};
        Outfit full(withFace);
        check(full.rows.back().part==faceSlot&&full.rows.back().equipmentLabel.find("f_face004")!=std::string::npos&&
              full.channels.groups.size()==5,"real helmet and independent face coexist");
    }
    Outfit outfit(slots);
    auto& g=outfit.channels.groups.at(outfit.channels.byName.at(id));
    check(outfit.channels.groups.size()==4&&g.members.size()==3&&g.low==-.5f&&g.high==1.f,"merged members");
    linked::Summary summary;summary.add(0,true);summary.add(.75f,false);summary.add(.4f,false);
    check(summary.value==.75f&&summary.mixed&&summary.pins==1&&!summary.allPinned(),"representative value");
    Profile p;
    p.mode="manual";p.masters[id]=.75f;
    p.rows[{head,1}].manual["Eye_LOD1"]=0;
    p.rows[{head,3}].time=0.f;
    auto file=out/L"linked.txt";
    saveProfile(p,file);
    auto restored=readProfile(file);
    check(restored.masters==p.masters,"linked profile round trip");
    auto solved=outfitDefaults(restored,outfit,Control{});
    auto weight=[&](const Profile& profile,size_t i){
        const auto& r=outfit.rows.at(i);auto j=profile.rows.find(r.id);
        InputPose input;input.mode="manual";
        auto pose=resolvePose(input,j==profile.rows.end()?nullptr:&j->second,Control{},0,r.mesh);
        return effectiveWeight(r.mesh->keys[1],pose.weights,&pose.enabled);
    };
    check(weight(solved,0)==.4f&&weight(solved,1)==0&&weight(solved,4)==.75f,"per-mesh clamp and zero pin");
    check(weight(solved,2)==.2f&&weight(solved,5)==.2f&&solved.rows.at({head,3}).time==0,"case, outfit, time isolation");
    auto remote=outfitDefaults(solved,outfit,Control{},false);
    check(remote.masters.empty()&&weight(remote,0)==.2f&&weight(remote,1)==.2f&&weight(remote,4)==.2f&&
          !remote.rows.at({head,3}).time,"local edits never leak to peers");
    solved.rows.at({head,1}).manual.clear();solved=outfitDefaults(solved,outfit,Control{});
    check(weight(solved,1)==.75f,"unpin returns to master");
    solved.masters.clear();solved=outfitDefaults(solved,outfit,Control{});
    check(weight(solved,1)==.2f&&weight(solved,4)==.2f,"master release returns to authored values");
    p.masters.clear();saveProfile(p,file);
    auto old=outfitDefaults(readProfile(file),outfit,Control{});
    check(weight(old,1)==0&&weight(old,0)==.2f,"legacy unaffected");
    for(unsigned kind:{WSK_LOCAL,WSK_PREVIEW,WSK_PEER,WSK_NPC,WSK_CINEMATIC}){
        combo::Snapshot snap;snap.actor.kind=kind;
        for(auto& row:outfit.rows)snap.add(*row.mesh,row.part,row.id.first,1,2);
        snap.initialize(combo::Library{});
        check(snap.keys.size()==6&&snap.duplicates==2&&snap.times==1,"physical API stays intact");
        std::string h="WSK1 t all * 0\ngroup g a 1 0 0 0\noption a\n";
        auto preset=combo::parse(h+"key 0 "+head+" "+meshSignature(a->meshes[0])+" Eye 0\n"+
            "key -1 "+head+" @set Eye .7\nkey -1 * * Eye .1\n"+
            "option b\ntrack -1 "+arm+" @set Eye 0 0 0 0 500 1\n"+
            "option c\nmap -1 "+arm+" @set Eye in.test 1 0 0\n");
        snap.compile(&preset);
        auto& options=preset.groups[0].options;
        auto& entries=snap.links.at(&options[0]).keys;
        check(entries.size()==4,"exact, linked and wildcard");
        for(auto [n,c]:entries)check(c->amount==(n==1?0.f:n==6?.1f:.7f),"exact priority and global fallback");
        for(size_t i:{1,2}){
            auto& resolved=snap.links.at(&options[i]);
            check(!resolved.missing&&resolved.keys.size()==3,"linked map and track");
            for(auto [n,c]:resolved.keys)check(combo::matchesChannel(*c,snap.keys[n-1]),"same preflight");
        }
    }
    size_t profiles=0,keys=0;
    for(auto& t:catalog::templates){
        auto model=std::make_shared<Model>();Mesh base{};base.relative=true;base.keys.resize(1);
        for(int i=t.first;i<t.first+t.count;++i){
            auto& k=base.keys.emplace_back();k.name=catalog::rules[i].name;k.high=1;
        }
        auto copy=base;copy.ordinal=1;
        for(size_t i=1;i<copy.keys.size();++i)copy.keys[i].name+="_LOD2";
        model->meshes={base,copy};
        std::array<SlotView,modelSlots> wear{};wear[1]={arm,model,true};Outfit test(wear);
        auto slot=catalog::templateIndex(t.id);
        for(auto& [name,index]:test.rows[0].matches[slot].keys){
            check(test.rows[1].matches[slot].keys.at(name+"_LOD2")==index,"automatic signal for split mesh");
            auto& channels=test.channels;
            check(channels.groups.at(channels.byName.at(linked::id(arm,name))).members.size()==2,"template grouping");
            ++keys;
        }
        ++profiles;
    }
    std::cout<<"PASS same-name groups: "<<profiles<<" profiles, "<<keys<<" matched pairs, 5 actor types, pins, profile, scopes, tracks and maps\n";
}
