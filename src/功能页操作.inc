void suspend(){
    if(suspended)return;
    suspended=true;KillTimer(w,1);releaseView();touched=false;
}
void resume(){
    if(!suspended)return;
    suspended=false;refresh();SetTimer(w,1,100,nullptr);
}
void remember(Memory& mem){
    mem={value(Doc),value(GroupName),value(OptionName),value(Title),dirty};
}
void restore(const Memory& mem){
    if(!mem.text.empty()){
        set(Doc,mem.text);set(Title,mem.title);set(GroupName,mem.group);set(OptionName,mem.option);
        dirty=mem.dirty;
        syncHeader();
    }
}
S inputName()const{
    return page==Mocap?Capture::names().at(index(Signal)):sources.at(index(Signal));
}
U whole(int id,int low,int high){
    auto x=numeric(id);
    check(x>=low&&x<=high&&std::floor(x)==x,"integer out of range");return U(x);
}
S scope()const{
    constexpr const char* scopes[]={"local","peer","npc","cinema","all"};
    auto i=index(Scope);return scopes[i>=0&&i<5?i:0];
}
void syncHeader(){
    try{
        auto p=parse(draft());set(Title,wide(p.name));set(Priority,std::to_wstring(p.priority));
        int i=p.scope=="all"?4:p.scope=="cinema"?3:p.scope=="npc"?2:p.scope=="peer"?1:p.scope=="local"?0:-1;
        msg(Scope,CB_SETCURSEL,i);
        if(!p.groups.empty()){
            auto& g=p.groups.back();set(GroupName,wide(g.name));set(OptionName,wide(g.options.back().name));
        }
    }catch(...){}
}
S header(){
    auto k=selected();check(k,"select key");
    auto title=utf(value(Title));check(!title.empty()&&utf8(title),"preset name");
    check(index(Scope)>=0,"choose scope");
    return "WSK1 "+quote(title)+" "+scope()+" "+quote(k->path)+" "+std::to_string(whole(Priority,0,100))+"\n";
}
S groupStart(bool conditional=false){
    auto group=utf(value(GroupName)),option=utf(value(OptionName));
    check(!group.empty()&&!option.empty()&&utf8(group)&&utf8(option)&&option!="-","group name");
    return "group "+quote(group)+" "+(conditional?"-":quote(option))+" 1 180 180 1\noption "+quote(option)+"\n";
}
void appendAction(const S& action,bool capture=false){
    bool empty=value(Doc).empty();
    S prefix=empty?header()+groupStart():"";
    if(!empty){
        std::istringstream text(draft());S line,type;bool grouped=false;
        while(std::getline(text,line)){std::istringstream f(line);if(f>>type&&type=="group"){grouped=true;break;}}
        if(!grouped)prefix=groupStart();
    }
    if(capture)prefix+="capture\n";
    doc(prefix+action,true);status(L"已写入草稿，点击预览查看效果");
}
void makeCondition(bool extra){
    auto input=inputName();
    check(input!="base"&&numeric(Min)<=numeric(Max),"check input and bounds");
    S rule="when "+input+" "+number(numeric(Min))+" "+number(numeric(Max))+"\n";
    S text=draft();
    if(extra){
        auto p=parse(text);
        check(!p.groups.empty()&&!p.groups.back().options.back().when.empty(),"create a rule first");
        auto& g=p.groups.back();
        check(g.initial!=g.options.back().name,"default option is always active");
        check(!g.options.back().any||index(Combine)==1,"already uses any");
        doc((index(Combine)==1?S("any\n"):S{})+rule,true);
    }else{
        S prefix=text.empty()?header():"";
        int i=1;
        if(!text.empty()){
            auto p=parse(text);while(named(p.groups,"条件"+std::to_string(i))!=p.groups.end())i++;
        }
        S name="条件"+std::to_string(i);
        S rows="group "+quote(name)+" - 1 180 180 1\noption 触发\n";
        if(index(Combine)==1)rows+="any\n";
        rows+=rule+"key "+selector()+" "+number(numeric(Precise))+"\n";
        parse(text+"\n"+prefix+rows);doc(prefix+rows,true);
    }
    status(L"规则已加入草稿。预览后满足条件才会生效");
}
void makeTrack(){
    auto k=selected();check(k,"select key");U duration=whole(Duration,2,3600000);
    bool loop=index(Loop)==1;
    S line="track "+selector()+" "+std::to_string(loop?duration:0)+" "+std::to_string(index(Curve))+
           " 0 "+number(k->initial)+" "+std::to_string(loop?duration/2:duration)+" "+number(numeric(Precise));
    if(loop)line+=" "+std::to_string(duration)+" "+number(k->initial);
    appendAction(line+"\n");
}
void mapping(bool all){
    S rows,params=" "+number(numeric(Gain))+" "+number(numeric(Bias))+" "+number(numeric(Smooth))+"\n";
    if(all){
        for(auto& s:Capture::names()){
            auto name=s.substr(3);
            if(std::any_of(keys.begin(),keys.end(),[&](auto& k){return name==k.name;}))
                rows+="map -1 * * "+quote(name)+" "+s+params;
        }
        if(rows.empty()){status(L"没有同名 ARKit 键，请逐项选择通道和目标键");return;}
    }else rows="map "+selector()+" "+inputName()+params;
    appendAction(rows,page==Mocap);
}
void rebind(){
    auto text=draft();auto p=parse(text);
    size_t first=0;
    while(first<text.size()){
        auto end=text.find('\n',first);
        auto content=text.find_first_not_of(" \t",first);
        if(content<end&&text[content]!='#')break;
        if(end==S::npos)break;
        first=end+1;
    }
    auto line=text.find('\n',first);
    S replaced=text.substr(0,first)+header()+(line==S::npos?S{}:text.substr(line+1));
    parse(replaced);doc(replaced);status(L"已将草稿绑定到所选键的装备，保存后重扫生效");
}
void updateSignal(){
    if((page!=Drivers&&page!=Rules&&page!=Mocap)||index(Signal)<0)return;
    const S sig=inputName();int i=nativeIndex(sig);
    std::optional<float> sample;bool valid=false,local=false,capture=false;
    {
        auto& db=service();std::lock_guard guard(db.lock);
        if(auto a=db.lookup(target)){
            local=a->actor.kind<=WSK_PREVIEW;
            capture=a->loaded&&a->loaded->capture;
            if(i>=0&&a->available[i])sample=a->values[i];
            if(a->inputs.contains(sig))sample=a->inputs.at(sig);
            if(sig=="base"&&selected())sample=selected()->base;
            if(sig=="hp"&&a->actor.healthPercent>=0)sample=a->actor.healthPercent;
            if(sig=="preview")sample=float(a->actor.kind==WSK_PREVIEW);
            if(sig=="face")sample=float(a->actor.face!=0);
            if(a->hp>=0&&(sig=="hurt"||sig=="heal"))sample=float(a->lastTick<(sig=="hurt"?a->hurtUntil:a->healUntil));
            if(a->actor.motion!=UINT_MAX){
                if(sig=="motion")sample=float(a->actor.motion);
                if(sig=="frame")sample=a->actor.frame;
            }
            if(sig=="breath")sample=.5f-.5f*std::cos(float((a->lastTick-a->started)%4200)*.0014959965f);
            if(sig=="blink"){
                auto age=(a->lastTick-a->started+(target.id%13)*192)%4700;
                sample=age<190?std::sin(float(age)*.0165347f):0.f;
            }
            valid=std::all_of(Capture::names().begin(),Capture::names().end(),[&](auto& key){return a->inputs.contains(key);});
        }
    }
    set(Diagnostic,wide(sig)+L"   ·   "+(sample?wide(number(*sample)):L"暂无输入"));
    if(page==Mocap)set(CaptureInfo,!local?L"面捕仅用于本机猎人和选档":!capture?L"添加映射并预览后启用面捕":valid?L"已接收 52 路系数":L"等待新的 52 路数据");
}
