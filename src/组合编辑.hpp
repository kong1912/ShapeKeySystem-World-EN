#pragma once
#include "组合接口.hpp"
#include <commctrl.h>
#include <commdlg.h>
#include <thread>
#pragma comment(lib,"comdlg32.lib")

namespace sks::combo::studio {
using W=std::wstring;
inline W wide(const S& u){
    if(u.empty())return {};
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,u.data(),int(u.size()),nullptr,0);
    W v(n,0);MultiByteToWideChar(CP_UTF8,0,u.data(),int(u.size()),v.data(),n);return v;
}
inline S utf(const W& u){
    if(u.empty())return {};
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,u.data(),int(u.size()),nullptr,0,nullptr,nullptr);
    S v(n,0);WideCharToMultiByte(CP_UTF8,0,u.data(),int(u.size()),v.data(),n,nullptr,nullptr);return v;
}
inline S quote(const S& str){std::ostringstream f;f<<std::quoted(str);return f.str();}
inline S number(float value){std::ostringstream f;f<<std::setprecision(8)<<value;return f.str();}
inline void atomicSave(const fs::path& path,const S& data,bool local){
    auto config=parse(data);
    auto folder=path.parent_path();
    if(local){
        auto& db=service();
        check(fs::equivalent(folder,db.dir),"wrong folder");
        for(auto& f:fs::directory_iterator(folder))if(f.path().extension()==L".wsk"&&f.is_regular_file()){
             auto other=parse(loadText(f.path()));
             bool same=_wcsicmp(f.path().filename().c_str(),path.filename().c_str())==0;
             check((other.name==config.name)==same,"name collision");
        }
    }
    auto temp=path;temp+=L".tmp-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
    auto fp=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    check(fp!=INVALID_HANDLE_VALUE,"write failed");
    DWORD written{};
    bool ok=WriteFile(fp,data.data(),DWORD(data.size()),&written,nullptr)&&written==data.size()&&FlushFileBuffers(fp);
    CloseHandle(fp);
    if(!ok||!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(temp.c_str());throw std::runtime_error("cannot save");
    }
}
inline std::atomic<HWND> window{};
inline std::atomic_bool opening{};
inline constexpr char player[]="WorldShapeKeys.Editor";
enum Id {
    Who=100,Refresh,Scan,Filter,List,Detail,Live,Weight,Precise,Apply,Follow,Initial,All,Take,
    Config,Load,Select,Groups,Options,Scale,Choose,Off,Return,Title,GroupName,OptionName,
    New,AddGroup,AddOption,AddKey,Merge,Alias,Note,Label,Doc,Preview,Stop,Undo,Redo,
    Save,Import,Export,Info,StartRec,Signal,Map,Min,Max,Rule,Poke,Inputs,Help,CaptureAll,Diagnostic
};
struct View {
    HWND w{};HFONT font{};HBRUSH bg{};int dpi=96;
    std::vector<WSK_Actor> actors;std::vector<WSK_Key> keys;std::vector<WSK_Entry> entries;
    std::vector<U> visible;
    std::vector<S> sources;
    WSK_Target target{};
    bool ready=false,dirty=false;
    T seen{},recStart{};
    S record,recordSelector;
    U recordKey{};
    std::vector<W> history,future;
    bool waitingForChoice=false;
    int px(int n)const{return MulDiv(n,dpi,96);}
    HWND h(int id)const{return GetDlgItem(w,id);}
    LRESULT msg(int id,U code,WPARAM a=0,LPARAM b=0)const{return SendMessageW(h(id),code,a,b);}
    int index(int id)const{return int(msg(id,CB_GETCURSEL));}
    W value(int id)const{W a(GetWindowTextLengthW(h(id))+1,0);a.resize(GetWindowTextW(h(id),a.data(),int(a.size())));return a;}
    void set(int id,const W& a){SetWindowTextW(h(id),a.c_str());}
    void status(const W& a){set(Info,a);}
    void add(int id,const W& a){msg(id,CB_ADDSTRING,0,(LPARAM)a.c_str());}
    void child(int id,const wchar_t* type,const wchar_t* text,int x,int y,int width,int ht,DWORD style=0){
        HWND item=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,px(x),px(y),px(width),px(ht),w,(HMENU)INT_PTR(id),nullptr,nullptr);
        check(item!=nullptr,"control");
        SendMessageW(item,WM_SETFONT,(WPARAM)font,0);
    }
    void label(int id,const wchar_t* text,int x,int y,int width){child(id,L"STATIC",text,x,y,width,24,SS_CENTERIMAGE|SS_ENDELLIPSIS|SS_NOPREFIX);}
    void field(int id,const wchar_t* text,int x,int y,int width){child(id,L"EDIT",text,x,y,width,25,WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL);}
    void btn(int id,const wchar_t* text,int x,int y,int width){child(id,L"BUTTON",text,x,y,width,26,WS_TABSTOP);}
    void box(int id,int x,int y,int width){child(id,L"COMBOBOX",L"",x,y,width,290,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);}
    void init(){
        font=CreateFontW(-px(14),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
        bg=CreateSolidBrush(RGB(242,246,249));
        label(0,L"当前实例",14,12,64);box(Who,82,12,250);btn(Refresh,L"刷新",340,11,60);btn(Scan,L"重扫",410,11,60);
        box(Config,491,12,184);btn(Select,L"临时切换",681,11,85);btn(Load,L"读入草稿",771,11,86);btn(Help,L"帮助",862,11,62);
        label(0,L"查找",14,52,44);field(Filter,L"",60,52,211);btn(Take,L"收回全部控制",277,51,123);
        child(List,L"LISTBOX",L"",14,84,386,270,LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_BORDER|WS_VSCROLL|WS_HSCROLL|WS_TABSTOP);
        msg(List,LB_SETHORIZONTALEXTENT,px(1080));
        label(Detail,L"",14,358,386);label(Live,L"",14,384,386);
        child(Weight,TRACKBAR_CLASSW,L"",14,414,283,30,TBS_HORZ|TBS_NOTICKS|WS_TABSTOP);
        msg(Weight,TBM_SETRANGE,1,MAKELONG(0,1000));field(Precise,L"0",302,414,98);
        btn(Apply,L"精确调值",14,450,87);btn(Initial,L"模型默认",107,450,87);btn(Follow,L"恢复跟随",200,450,91);btn(All,L"清除试调",298,450,102);
        label(0,L"别名",14,486,45);field(Alias,L"",60,486,111);field(Note,L"",178,486,134);btn(Label,L"加备注",319,485,81);
        box(Signal,14,520,160);btn(Map,L"加映射",180,519,81);btn(Poke,L"按住互动",267,519,133);
        field(Min,L"0",14,555,69);field(Max,L"1",89,555,69);btn(Rule,L"加范围条件",165,554,103);btn(StartRec,L"录制选中键",274,554,126);
        label(0,L"用下方强度联动选项内的键",421,49,226);field(Scale,L"1",787,49,137);
        box(Groups,421,79,148);box(Options,576,79,168);btn(Choose,L"应用",751,78,55);btn(Off,L"关闭",810,78,55);btn(Return,L"归还",869,78,55);
        child(Inputs,TRACKBAR_CLASSW,L"",421,108,503,24,TBS_HORZ|TBS_NOTICKS|WS_TABSTOP);
        msg(Inputs,TBM_SETRANGE,1,MAKELONG(0,1000));msg(Inputs,TBM_SETPOS,1,1000);
        label(0,L"作者草稿",421,138,73);field(Title,L"我的组合",495,138,124);field(GroupName,L"造型",625,138,92);field(OptionName,L"造型一",723,138,110);btn(New,L"新建",839,137,85);
        btn(AddGroup,L"追加键组",421,172,88);btn(AddOption,L"追加选项",514,172,89);btn(AddKey,L"加入当前键",608,172,111);
        child(Merge,L"BUTTON",L"联动所有同名键",732,172,192,26,BS_AUTOCHECKBOX|WS_TABSTOP);
        child(Doc,L"EDIT",L"",421,207,503,262,ES_MULTILINE|ES_WANTRETURN|ES_AUTOVSCROLL|WS_HSCROLL|WS_VSCROLL|WS_BORDER|WS_TABSTOP);
        msg(Doc,EM_SETLIMITTEXT,1048576);
        btn(Preview,L"预览草稿",421,478,98);btn(Stop,L"停止预览",525,478,99);btn(Undo,L"撤销",630,478,67);btn(Redo,L"重做",704,478,67);btn(Import,L"导入文件",778,478,146);
        btn(Save,L"保存到个人预设",421,514,150);btn(Export,L"另存为作者文件",578,514,151);
        label(0,L"保存后点「重扫」加载",735,515,189);
        btn(CaptureAll,L"加入已试调键",421,553,129);
        label(Diagnostic,L"选择左侧信号查看输入",560,553,364);
        label(Info,L"正在读取实例…",14,595,910);
        sources={"base","blink","breath","hp","hurt","heal","motion","frame","combat","in.touch","in.capture","face","preview"};
        for(auto& s:sources)add(Signal,wide(s));
        for(auto& spec:signalSpecs){sources.push_back(spec.name);add(Signal,spec.label);}
        for(auto& input:Capture::names()){sources.push_back(input);add(Signal,wide(input));}
        msg(Signal,CB_SETCURSEL,0);ready=true;refresh();SetTimer(w,1,100,nullptr);
    }
    static W part(U index){static const wchar_t* parts[]={L"头部",L"身体",L"手臂",L"腰部",L"腿部"};return parts[index];}
    WSK_Key* selected(){
        U i=U(msg(List,LB_GETCURSEL));return i<visible.size()?&keys[visible[i]]:nullptr;
    }
    void selectKey(){
        auto k=selected();if(!k){set(Detail,L"");set(Live,L"");return;}
        set(Detail,part(k->part)+L"  #"+std::to_wstring(k->mesh)+L"  "+wide(k->material)+L"  "+wide(k->note));
        set(Alias,wide(k->alias));set(Note,wide(k->note));
        set(Precise,wide(number(k->current)));
        float norm=k->high>k->low?std::clamp((k->current-k->low)/(k->high-k->low),0.f,1.f):0;
        msg(Weight,TBM_SETPOS,1,int(norm*1000));
    }
    void filter(){
        W q=value(Filter);CharLowerBuffW(q.data(),DWORD(q.size()));
        msg(List,WM_SETREDRAW,FALSE);msg(List,LB_RESETCONTENT);visible.clear();
        for(U i=0;i<keys.size();++i){
            auto& k=keys[i];W str=part(k.part)+L" · "+wide(k.category)+L"  "+wide(*k.alias?k.alias:k.name);
            if(*k.alias)str+=L"  /  "+wide(k.name);
            str+=L"    "+wide(k.material)+L"   #"+std::to_wstring(k.mesh)+L"  "+wide(k.path)+L"  "+wide(k.note);
            if(!q.empty()){auto test=str;CharLowerBuffW(test.data(),DWORD(test.size()));if(test.find(q)==W::npos)continue;}
            msg(List,LB_ADDSTRING,0,(LPARAM)str.c_str());visible.push_back(i);
        }
        msg(List,LB_SETCURSEL,0);msg(List,WM_SETREDRAW,TRUE);InvalidateRect(h(List),nullptr,TRUE);selectKey();
    }
    void options(){
        msg(Options,CB_RESETCONTENT);
        auto group=utf(value(Groups));int sel=0;
        for(auto& e:entries)if(group==e.group){
            if(e.type==WSK_LIST_OPTION){
                if(e.selected)sel=int(msg(Options,CB_GETCOUNT));add(Options,wide(e.option));
            }else if(e.type==WSK_LIST_GROUP){
                set(Scale,wide(number(e.scale)));msg(Inputs,TBM_SETPOS,1,int(e.scale*1000));
                if(e.status!=WSK_OK)status(L"选项状态 "+std::to_wstring(e.status)+L"  缺少 "+std::to_wstring(e.missing)+L" 项");
            }
        }
        msg(Options,CB_SETCURSEL,sel);
    }
    void loadActor(){
        int cur=index(Who);
        U preserve=selected()&&cur>=0&&cur<int(actors.size())&&actors[cur].target.id==target.id?selected()->id:0;
        target=cur>=0&&cur<int(actors.size())?actors[cur].target:WSK_Target{};
        keys.clear();entries.clear();msg(Config,CB_RESETCONTENT);msg(Groups,CB_RESETCONTENT);
        if(target.id){
            int n=list<WSK_Key>(target,nullptr,0);if(n>0){keys.resize(n);if(list(target,keys.data(),n)!=n)keys.clear();}
            int m=list<WSK_Entry>(target,nullptr,0);if(m>0){entries.resize(m);if(list(target,entries.data(),m)!=m)entries.clear();}
        }
        filter();
        if(preserve)for(U i=0;i<visible.size();++i)if(keys[visible[i]].id==preserve){msg(List,LB_SETCURSEL,i);selectKey();break;}
        int select=0;
        for(auto& e:entries){
            if(e.type==WSK_LIST_PRESET){if(e.selected)select=int(msg(Config,CB_GETCOUNT));add(Config,wide(e.preset));}
            if(e.type==WSK_LIST_GROUP)add(Groups,wide(e.group));
        }
        msg(Config,CB_SETCURSEL,select);msg(Groups,CB_SETCURSEL,0);
        status(target.id?L"已连接  ·  "+std::to_wstring(keys.size())+L" 项  ·  生效预设 "+wide(actors[cur].preset):L"等待装备带形态键的模型，可先导入预设");
        options();
    }
    void refresh(){
        seen=apiRevision();int n=enumerate(nullptr,0);actors.resize(std::max(0,n));
        if(n>0&&enumerate(actors.data(),n)!=n){seen=0;return;}
        msg(Who,CB_RESETCONTENT);int sel=(target.id||waitingForChoice)?-1:0;
        for(auto& a:actors){
            W label=a.kind==WSK_PREVIEW?L"选档":a.kind==WSK_LOCAL?L"猎人":a.kind==WSK_PEER?L"队友 "+std::to_wstring(a.slot+1):
                (a.kind==WSK_NPC?L"NPC ":L"演出 ")+std::to_wstring(a.npc);
            if(a.target.id==target.id)sel=int(msg(Who,CB_GETCOUNT));
            add(Who,label+L"  ·  实例 "+std::to_wstring(a.target.id)+L"  ·  "+std::to_wstring(a.keyCount)+L" 项");
        }
        if(sel<0){waitingForChoice=true;recordKey=0;set(StartRec,L"录制选中键");}
        msg(Who,CB_SETCURSEL,sel);loadActor();
        auto& db=service();std::lock_guard guard(db.lock);
        if(!db.error.empty())status(L"预设加载失败，保留原有内容  ·  "+wide(db.error));
    }
    float numeric(int id){
        auto val=value(id);wchar_t* end{};auto x=wcstof(val.c_str(),&end);
        check(end!=val.c_str()&&!*end&&std::isfinite(x),"invalid number");return x;
    }
    void send(WSK_Edit e){
        e.priority=100;e.ttlMs=2000;
        WSK_Result result{};int rc=submit(player,target,&e,1,&result);
        status(rc<0?L"实例已变更，请重新选择":result.status==WSK_CONFLICT?L"已由其他来源控制":
           result.status==WSK_PARTIAL?L"部分键缺失，保留有效项":result.status==WSK_DISABLED?L"当前已暂停":
           result.status<0?L"目标不存在或数值超出范围":e.release?L"已归还":L"本次试调生效，关闭窗口后归还");
    }
    void adjust(float v){
        auto k=selected();if(!k)return;
        WSK_Edit e{};e.op=WSK_VALUE;e.key=k->id;e.value=std::clamp(v,k->low,k->high);e.exitMs=100;e.curve=1;
        send(e);set(Precise,wide(number(e.value)));
        if(k->high>k->low)msg(Weight,TBM_SETPOS,1,int(1000*(e.value-k->low)/(k->high-k->low)));
    }
    S selector(){
        auto k=selected();check(k,"no key");
        if(msg(Merge,BM_GETCHECK)==BST_CHECKED)return "-1 * * "+quote(k->name);
        check(!(k->flags&WSK_AMBIGUOUS),"duplicate mesh signature");
        return std::to_string(k->part)+" "+quote(k->path)+" "+quote(k->signature)+" "+quote(k->name);
    }
    void doc(S text,bool append=false,bool clean=false){
        W old=value(Doc);
        if(history.size()>=20)history.erase(history.begin());history.push_back(old);future.clear();
        W out=append?old:L"";
        if(append&&!out.empty()&&out.back()!=L'\n')out+=L"\r\n";
        for(auto ch:wide(text)){
            if(ch==L'\r')continue;
            if(ch==L'\n')out+=L'\r';out+=ch;
        }
        set(Doc,out);msg(Doc,EM_SETSEL,-1,-1);msg(Doc,EM_SCROLLCARET);dirty=!clean;
    }
    S draft(){auto data=utf(value(Doc));std::erase(data,'\r');return data;}
    void audition(bool enable){
        std::shared_ptr<Preset> p=enable?std::make_shared<Preset>(parse(draft())):nullptr;
        auto& db=service();std::lock_guard guard(db.lock);
        auto a=db.lookup(target);check(a,"missing actor");
        check(!p||a->matches(*p),"wrong equipment or actor");
        a->nextAudition=p;a->auditionPending=true;a->dirty=true;
        std::erase_if(a->leases,[](auto& item){item.second.erase(player);return item.second.empty();});
        status(enable?L"已预览草稿。键组和选项可在右上方切换。":L"已退出草稿预览");
    }
    void file(int action){
        bool importing=action==Import;
        fs::create_directories(service().dir);
        S data;W name;
        if(!importing){
            data=draft();auto p=parse(data);name=wide(p.name)+L".wsk";
            check(name.find_first_of(L"/\\:*?\"<>|")==W::npos,"bad file name");
        }
        wchar_t path[4096]{};wcscpy_s(path,name.c_str());
        OPENFILENAMEW of{sizeof(of)};of.hwndOwner=w;of.lpstrFile=path;of.nMaxFile=4096;
        of.lpstrInitialDir=service().dir.c_str();of.lpstrDefExt=L"wsk";
        of.lpstrFilter=L"形态预设 (*.wsk)\0*.wsk\0\0";
        of.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(importing?OFN_FILEMUSTEXIST:OFN_OVERWRITEPROMPT);
        if(!(importing?GetOpenFileNameW(&of):GetSaveFileNameW(&of)))return;
        if(importing){
            data=loadText(path);auto p=parse(data);doc(data);set(Title,wide(p.name));status(L"已导入草稿，点预览确认。需要自动加载时保存到个人预设。");
        }else{
            fs::path dest(path);check(dest.extension()==L".wsk","use .wsk");
            atomicSave(dest,data,action==Save||fs::equivalent(dest.parent_path(),service().dir));dirty=false;
            status(L"已保存到 "+dest.wstring());
        }
    }
    void releaseView(){
        keep(player,target,0,true);
        auto& db=service();std::lock_guard guard(db.lock);
        if(auto a=db.lookup(target);a&&(a->audition||a->auditionPending)){
            a->nextAudition.reset();a->auditionPending=true;a->dirty=true;
        }
        recordKey=0;set(StartRec,L"录制选中键");
    }
    void timer(){
        if(apiRevision()!=seen&&GetCapture()!=h(Weight)&&GetCapture()!=h(Inputs))refresh();
        if(!target.id)return;
        keep(player,target,2000,false);
        if(auto k=selected();k&&getKey(target,k->id,k)>=0){
            W who=*k->owner?wide(k->owner):(k->flags&WSK_MANUAL)?L"手动":L"跟随";
            wchar_t buf[300]{};swprintf_s(buf,L"%.3f → %.3f    [%.2f, %.2f]    %s",k->current,k->target,k->low,k->high,who.c_str());set(Live,buf);
        }
        if(index(Signal)>=0){
            const S& sig=sources.at(index(Signal));int i=nativeIndex(sig);
            W info=wide(sig)+L"  ·  —";
            {
                auto& db=service();std::lock_guard guard(db.lock);
                if(auto a=db.lookup(target)){
                    if(i>=0&&a->available[i])info=wide(sig+"  =  "+number(a->values[i]));
                    if(a->inputs.contains(sig))info=wide(sig+"  =  "+number(a->inputs.at(sig)));
                    if(sig=="base"&&selected())info=wide("base  =  "+number(selected()->base));
                    if(sig=="hp"&&a->actor.healthPercent>=0)info=wide("HP  "+number(a->actor.healthPercent)+" %");
                    if((sig=="motion"||sig=="frame")&&a->actor.motion!=UINT_MAX)
                        info=wide(std::to_string(a->actor.motion)+"  /  "+number(a->actor.frame));
                }
            }
            set(Diagnostic,info);
        }
        if(recordKey){
            WSK_Key k{};
            if(getKey(target,recordKey,&k)<0){recordKey=0;set(StartRec,L"录制选中键");return;}
            auto dt=tick()-recStart;
            if(dt)record+=" "+std::to_string(dt)+" "+number(k.current);
            if(dt>=60000)command(StartRec,BN_CLICKED);
        }
        if(msg(Poke,BM_GETSTATE)&BST_PUSHED)touch(true);
        else if(touched)touch(false);
    }
    bool touched=false;
    void touch(bool active){
        if(active==touched)return;
        WSK_Edit e{};e.op=WSK_INPUT;put(e.name,"in.touch");e.value=1;e.release=!active;
        send(e);touched=active;
    }
    void command(int id,int code){
        if(!ready)return;
        if(id==Filter&&code==EN_CHANGE){filter();return;}
        if(id==Doc&&code==EN_CHANGE){dirty=true;return;}
        if(id==List&&code==LBN_SELCHANGE){selectKey();return;}
        if(id==Who&&code==CBN_SELCHANGE){waitingForChoice=false;releaseView();loadActor();return;}
        if(id==Groups&&code==CBN_SELCHANGE){options();return;}
        if(code!=BN_CLICKED)return;
        auto k=selected();
        WSK_Edit e{};e.enterMs=180;e.exitMs=180;e.curve=1;
        switch(id){
        case Help:
            MessageBoxW(w,L"试调：选择实例，按部位、网格或别名搜索，拖动左侧滑块。关闭窗口归还控制。\n\n制作：从左侧选择键，填写右侧的预设名、组名、选项名，再点新建。调值后点加入当前键。可追加多个键、选项或独立键组。点击预览草稿，右侧上方可切换造型和联动强度。\n\n新建默认绑定所选装备。WSK1 行依次为名称、角色范围、模型路径和自动优先级，0 表示只手动启用。group 行为组名、默认选项、强度、进出毫秒、曲线。减号表示默认不选。\n\n加映射使用左侧选中的输入，增益、偏移和平滑毫秒可在草稿里编辑。in.touch 配合按住互动。录制会把当前键的时间轨道追加到草稿。保存后重扫会归还临时控制。",L"组合编辑",MB_OK);break;
        case Refresh:refresh();break;
        case Scan:rescan();status(L"已申请重扫，装备代次将更新");break;
        case Apply:adjust(numeric(Precise));break;
        case Initial:if(k)adjust(k->initial);break;
        case Follow:if(k){e.op=WSK_VALUE;e.release=1;e.key=k->id;send(e);}break;
        case All:releaseView();status(L"已退出本窗口的试调与草稿预览");break;
        case Take:{
            auto& db=service();std::lock_guard guard(db.lock);
            if(auto a=db.lookup(target)){a->leases.clear();status(L"已收回当前实例的全部来源。其他插件可再次申请。");}
            break;
        }
        case Select:e.op=WSK_PRESET;put(e.name,utf(value(Config)));send(e);break;
        case Choose:case Off:case Return:
            if(value(Groups).empty()||(id==Choose&&value(Options).empty()))break;
            e.op=WSK_GROUP;put(e.name,utf(value(Groups)));if(id==Choose)put(e.option,utf(value(Options)));
            e.release=id==Return;e.value=id==Choose?numeric(Scale):0;send(e);break;
        case New:case AddGroup:case AddOption:{
            S title=utf(value(Title)),group=utf(value(GroupName)),option=utf(value(OptionName));
            check(!title.empty()&&!group.empty()&&!option.empty(),"missing name");
            S line;
            if(id==New){
                check(k,"select a model");
                line="WSK1 "+quote(title)+" local "+quote(k->path)+" 10\n";
            }
            if(id!=AddOption)line+="group "+quote(group)+" "+quote(option)+" 1 180 180 1\n";
            doc(line+"option "+quote(option)+"\n",id!=New);break;
        }
        case CaptureAll:{
            S rows;std::vector<WSK_Key> copy(keys.size());
            if(list(target,copy.data(),U(copy.size()))!=int(copy.size()))break;
            for(auto& item:copy)if(!strcmp(item.owner,player)&&!(item.flags&WSK_AMBIGUOUS))
                rows+="key "+std::to_string(item.part)+" "+quote(item.path)+" "+quote(item.signature)+" "+quote(item.name)+" "+number(item.target)+"\n";
            check(!rows.empty(),"no edited keys");doc(rows,true);break;
        }
        case AddKey:doc("key "+selector()+" "+number(numeric(Precise))+"\n",true);break;
        case Label:if(k)doc("label "+quote(k->name)+" "+quote(utf(value(GroupName)))+" "+quote(utf(value(Alias)))+" "+
                         quote(value(Note).empty()?"-":utf(value(Note)))+"\n",true);break;
        case Map:doc("map "+selector()+" "+sources.at(index(Signal))+" 1 0 0\n",true);break;
        case Rule:check(index(Signal)!=0,"select an input other than base");doc("when "+sources.at(index(Signal))+" "+number(numeric(Min))+" "+number(numeric(Max))+"\n",true);break;
        case Preview:case Stop:audition(id==Preview);break;
        case Undo:case Redo:{
            auto& in=id==Undo?history:future;auto& out=id==Undo?future:history;
            if(!in.empty()){out.push_back(value(Doc));set(Doc,in.back());in.pop_back();dirty=true;}
            break;
        }
        case Load:{
            auto& db=service();S text,name=utf(value(Config));
            {std::lock_guard guard(db.lock);auto i=db.library.files.find(name);check(i!=db.library.files.end(),"no preset");text=i->second;}
            doc(text,false,true);set(Title,wide(name));break;
        }
        case StartRec:
            if(!recordKey&&k){
                record="track "+selector()+" 0 0 0 "+number(k->current);
                recStart=tick();recordKey=k->id;set(StartRec,L"停止并插入");
            }else if(recordKey){
                if(tick()>recStart){WSK_Key item{};if(getKey(target,recordKey,&item)>=0)
                    doc(record+" "+std::to_string(tick()-recStart+1)+" "+number(item.current)+"\n",true);}
                recordKey=0;set(StartRec,L"录制选中键");
            }
            break;
        case Import:case Save:case Export:file(id);break;
        }
    }
};
inline LRESULT CALLBACK handle(HWND hwnd,UINT m,WPARAM a,LPARAM b){
    View* v=(View*)GetWindowLongPtrW(hwnd,GWLP_USERDATA);
    try{
        if(m==WM_CREATE){
            v=(View*)((CREATESTRUCTW*)b)->lpCreateParams;v->w=hwnd;
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,(LONG_PTR)v);v->init();return 0;
        }
        if(v)switch(m){
        case WM_CTLCOLORSTATIC:SetTextColor((HDC)a,RGB(39,66,80));SetBkMode((HDC)a,TRANSPARENT);return (LRESULT)v->bg;
        case WM_ERASEBKGND:{RECT rc{};GetClientRect(hwnd,&rc);FillRect((HDC)a,&rc,v->bg);return TRUE;}
        case WM_COMMAND:v->command(LOWORD(a),HIWORD(a));return 0;
        case WM_TIMER:v->timer();return 0;
        case WM_HSCROLL:
            if((HWND)b==v->h(Weight)){
                if(auto k=v->selected())v->adjust(std::lerp(k->low,k->high,float(v->msg(Weight,TBM_GETPOS))/1000));
            }else if((HWND)b==v->h(Inputs)){
                v->set(Scale,wide(number(float(v->msg(Inputs,TBM_GETPOS))/1000)));v->command(Choose,BN_CLICKED);
            }return 0;
        case WM_CLOSE:
            if(v->dirty&&MessageBoxW(hwnd,L"草稿还未保存，确定放弃并关闭？",L"组合编辑",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return 0;
            DestroyWindow(hwnd);return 0;
        case WM_DESTROY:KillTimer(hwnd,1);v->releaseView();SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);PostQuitMessage(0);return 0;
        }
    }catch(const std::exception& e){
        if(m==WM_CREATE)return -1;
        if(v)v->status(L"操作未完成，检查草稿或当前选择  ·  "+wide(e.what()));
        return 0;
    }catch(...){return m==WM_CREATE?-1:0;}
    return DefWindowProcW(hwnd,m,a,b);
}
inline void run(){
    View view;
    try{
        RECT area{};SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        view.dpi=std::clamp(std::min({int(GetDpiForSystem()),int(area.right-area.left)*96/960,int(area.bottom-area.top)*96/690}),64,216);
        auto mod=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.hInstance=mod;wc.lpszClassName=L"WorldShapeKeys.Combo.V1";
        wc.lpfnWndProc=handle;wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));RegisterClassW(&wc);
        constexpr DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
        RECT r{0,0,view.px(940),view.px(628)};AdjustWindowRectEx(&r,style,FALSE,0);
        HWND h=CreateWindowExW(0,wc.lpszClassName,L"形态键系统    /    组合编辑",style,CW_USEDEFAULT,CW_USEDEFAULT,
             r.right-r.left,r.bottom-r.top,nullptr,nullptr,mod,&view);
        if(h){
            window=h;ShowWindow(h,SW_SHOW);
            MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){
                if(!IsDialogMessageW(h,&m)){TranslateMessage(&m);DispatchMessageW(&m);}
            }
        }
    }catch(...){}
    window=nullptr;if(view.bg)DeleteObject(view.bg);if(view.font)DeleteObject(view.font);
    opening=false;
}
inline void open(){
    if(HWND hwnd=window.load()){ShowWindowAsync(hwnd,SW_RESTORE);SetForegroundWindow(hwnd);return;}
    if(!opening.exchange(true))try{std::thread(run).detach();}catch(...){opening=false;}
}
}
