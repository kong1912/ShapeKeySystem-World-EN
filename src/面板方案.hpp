#pragma once
#include "自动表情权重.hpp"
#include "装备名称.hpp"
#include "同名形态键.hpp"
#include "键名库.hpp"
#include "联机状态.hpp"
#include <iomanip>
#include <deque>
#include <optional>
#include <set>
#include <memory>
#include <mutex>
#include <windows.h>

namespace sks {
using RowId=std::pair<std::string,uint32_t>;
struct MotionCue {unsigned motion;float frame;};
struct RowSettings {
    std::string character,signature;bool reviewed=false;
    std::optional<MotionCue> tongueCue;
    Weights manual;
    Weights following; // Resolved master values, never serialized as per-mesh pins.
    std::map<std::string,int> bindings; // -1 explicitly disables the inherited automatic signal.
    std::optional<float> time;
    void releaseManual(){manual.clear();following.clear();time.reset();}
    std::set<std::string> suppressed; // Derived from this outfit only. Never serialized.
};
inline constexpr int blinkMin=50,blinkMax=450;
inline float blinkResponse(float v,int percent){
    // Keep slight lid motion intact when boosting. No time filter, so a wink
    // never recruits the other eye or changes the timing of the source clip.
    if(percent==100)return v;
    const float gain=float(percent)*.01f;
    if(percent<100)return v*gain;
    constexpr float knee=.2f;
    return v<=knee?v:std::min(1.f,knee+(v-knee)*gain);
}
struct Profile {
    std::string mode; // empty follows control.txt
    std::map<RowId,RowSettings> rows;
    std::map<linked::Id,float> masters;
    std::map<std::string,int> blink;
    std::string blinkScope; // Resolved per outfit, not serialized.
    int blinkPercent()const{
        auto it=blink.find(blinkScope);
        return it==blink.end()?100:it->second;
    }
    void setBlink(const std::string& scope,int value){
        check((scope=="@custom"||scope=="@mixed"||catalog::templateIndex(scope)>=0)
              &&value>=blinkMin&&value<=blinkMax,"invalid blink adjustment");
        if(value==100)blink.erase(scope);else blink[scope]=value;
    }
};
inline bool panelMode(const std::string& mode){
    return mode.empty()||mode=="auto"||mode=="manual"||mode=="play"||mode=="motion"||mode=="off";
}
inline bool retiredProfile(std::string_view id){return id=="re9_minimal"||id=="re9_mmd";}
inline Profile readProfile(const std::filesystem::path& path){
    Profile result;
    if(!std::filesystem::exists(path))return result;
    std::ifstream f(path,std::ios::binary);std::string line;
    check(bool(std::getline(f,line)),"empty profile");
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    check(line=="WorldShapeKeys 1"||line=="WorldShapeKeys 2"||line=="WorldShapeKeys 3"||line=="WorldShapeKeys 4","invalid profile header");
    RowSettings* row=nullptr;
    std::string cmd;
    while(f>>cmd){
        auto& s=f;std::string name;
        if(cmd=="mode"){
            check(bool(s>>std::quoted(result.mode))&&panelMode(result.mode),"invalid profile mode");
        }else if(cmd=="linked"){
            std::string scope;float v{};
            check(line=="WorldShapeKeys 4"&&bool(s>>std::quoted(scope)>>std::quoted(name)>>v)&&
                  !scope.empty()&&scope.size()<256&&!name.empty()&&name.size()<64&&std::isfinite(v),"invalid linked weight");
            result.masters[{scope,name}]=v;
        }else if(cmd=="blink"){
            int v{};check(bool(s>>std::quoted(name)>>v),"invalid blink setting");
            result.setBlink(name,v);
        }else if(cmd=="mesh"){
            RowId id;check(bool(s>>std::quoted(id.first)>>id.second)&&!id.first.empty(),"invalid profile mesh");
            row=&result.rows[id];
        }else if(cmd=="identity"){
            check(row&&bool(s>>std::quoted(row->signature)>>row->reviewed),"invalid mesh identity");
        }else if(cmd=="character"){
            check(row&&bool(s>>std::quoted(name)),"invalid character");
            if(retiredProfile(name)){row->character.clear();continue;}
            check(catalog::templateIndex(name)>=0,"invalid character");row->character=name;
        }else if(cmd=="rule"){
            std::string id,channel;
            check(row&&bool(s>>std::quoted(name)>>std::quoted(id)>>std::quoted(channel))&&!name.empty(),"invalid rule");
            if(retiredProfile(id)){row->bindings.erase(name);continue;}
            int slot=catalog::lookup(id,channel);
            check(slot>=0&&catalog::source(slot)>=0,"unknown rule");row->bindings[name]=catalog::source(slot);
        }else if(cmd=="tongue"){
            MotionCue cue{};
            check(row&&bool(s>>cue.motion>>cue.frame)&&cue.motion<=0x7fffffff&&std::isfinite(cue.frame)&&cue.frame>=0,"invalid tongue cue");
            row->tongueCue=cue;
        }else if(cmd=="time"){
            float value{};check(row&&bool(s>>value)&&std::isfinite(value),"invalid absolute time");row->time=value;
        }else if(cmd=="weight"){
            float value{};check(row&&bool(s>>std::quoted(name)>>value)&&!name.empty()&&std::isfinite(value),"invalid manual weight");
            row->manual[name]=value;
        }else if(cmd=="bind"){
            int ch{};check(row&&bool(s>>std::quoted(name)>>ch)&&!name.empty()&&ch>=-1&&ch<SignalCount,"invalid binding");
            row->bindings[name]=ch;
        }else throw std::runtime_error("invalid profile line");
    }
    check(f.eof(),"profile read failed");return result;
}
inline void saveProfile(const Profile& profile,const std::filesystem::path& path){
    auto temp=path;temp+=L".tmp";
    std::ofstream f(temp,std::ios::binary|std::ios::trunc);
    check(bool(f),"open profile failed");f<<std::setprecision(std::numeric_limits<float>::max_digits10);
    f<<"WorldShapeKeys "<<(!profile.masters.empty()?4:profile.blink.empty()?2:3)<<"\nmode "<<std::quoted(profile.mode)<<"\n";
    for(auto& [id,v]:profile.masters)
        f<<"linked "<<std::quoted(id.first)<<" "<<std::quoted(id.second)<<" "<<v<<"\n";
    for(auto& [scope,v]:profile.blink)f<<"blink "<<std::quoted(scope)<<" "<<v<<"\n";
    for(const auto& [id,row]:profile.rows){
        if(row.manual.empty()&&row.bindings.empty()&&row.character.empty()&&!row.time&&!row.tongueCue)continue;
        f<<"mesh "<<std::quoted(id.first)<<" "<<id.second<<"\n";
        f<<"identity "<<std::quoted(row.signature)<<" "<<row.reviewed<<"\n";
        if(!row.character.empty())f<<"character "<<std::quoted(row.character)<<"\n";
        if(row.tongueCue)f<<"tongue "<<row.tongueCue->motion<<" "<<row.tongueCue->frame<<"\n";
        if(row.time)f<<"time "<<*row.time<<"\n";
        for(const auto& [name,value]:row.manual)f<<"weight "<<std::quoted(name)<<" "<<value<<"\n";
        for(const auto& [name,ch]:row.bindings){
            if(ch>=catalog::ruleBase){
                const auto& rule=catalog::rules[ch-catalog::ruleBase];
                f<<"rule "<<std::quoted(name)<<" "<<std::quoted(rule.profile)<<" "<<std::quoted(rule.name)<<"\n";
            }else f<<"bind "<<std::quoted(name)<<" "<<ch<<"\n";
        }
    }
    f.close();check(bool(f),"profile write failed");
    check(MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE,"profile replace failed");
}
struct InputPose {
    std::string mode="off";
    Weights base;float absolute{};bool hasTime=false;
    std::map<std::string,int> automatic; // Provenance for inherited control.txt signals only.
    FaceValues signals{};FaceMask available{};bool face{};
    std::array<float,2> blinkPeaks{};
    unsigned motion=UINT_MAX;float frame{};
    RowId previewRow{};float preview=0;std::set<RowId> previewRows;
};
// Local UI only. Keep a trailing second of maxima at worker frequency rather
// than sampling at the panel timer. Never feed these values into a pose.
struct BlinkMeter {
    std::deque<std::pair<uint64_t,float>> eyes[2];
    uint64_t generation{},revision{};
    void sample(InputPose& input,uint64_t tick,uint64_t rig,uint64_t rev){
        const bool live=input.face&&input.mode=="auto";
        for(int i=0;i<2;++i){
            auto& q=eyes[i];
            const bool valid=live&&input.available[BlinkL+i];
            if(!valid||rig!=generation||rev!=revision)q.clear();
            input.blinkPeaks[i]=0;
            if(!valid)continue;
            const float value=input.signals[BlinkL+i];
            while(!q.empty()&&tick-q.front().first>=1000)q.pop_front();
            while(!q.empty()&&q.back().second<=value)q.pop_back();
            q.emplace_back(tick,value);
            input.blinkPeaks[i]=q.front().second;
        }
        generation=rig;revision=rev;
    }
};
inline float tongueWeight(const InputPose& input,const RowSettings* edit,const RowId& row){
    if(input.mode!="auto"||!edit)return 0;
    float v=input.preview>0&&(input.previewRow==row||input.previewRows.contains(row))?input.preview:0;
    if(edit->tongueCue&&edit->tongueCue->motion==input.motion){
        float t=std::clamp(1.f-std::abs(input.frame-edit->tongueCue->frame)/10.f,0.f,1.f);
        v=std::max(v,t*t*(3-2*t));
    }
    return v;
}
inline std::optional<float> signalValue(int ch,const InputPose& input,float tongue,const RowSettings* row=nullptr){
    if(ch==TongueCue)return tongue;
    if(ch>=catalog::ruleBase){
        int f=catalog::rules[ch-catalog::ruleBase].formula;
        if(!input.face||!catalog::formulaReady(f,input.available))return {};
        // A trimmed export may omit the smile lids or brow furrow. Subtract
        // only layers that can actually contribute on this particular mesh.
        if(int primary=catalog::compensatedChannel(f);primary>=0&&row){
            FaceValues layers{};
            layers[primary]=input.signals[primary];
            for(const auto& [name,source]:row->bindings){
                int axis=catalog::layerChannel(source);
                if(axis>=0&&input.available[axis]&&!row->suppressed.contains(name))
                    layers[axis]=input.signals[axis];
            }
            return catalog::formulaValue(f,layers);
        }
        return catalog::formulaValue(f,input.signals);
    }else if(ch>=0&&input.available[ch])return input.signals[ch];
    return {};
}
// The mirror reports final key weights, not the source signal. Resolve the
// three meters once per outfit/profile revision, including aliases and split LODs.
using MeterKeys=std::array<const Key*,3>;
inline MeterKeys legacyMeters(const Mesh& mesh){
    MeterKeys keys{};
    if(mesh.relative)for(size_t i=1;i<mesh.keys.size();++i){
        auto& k=mesh.keys[i];
        if(k.name=="eye_close_L")keys[0]=&k;
        if(k.name=="eye_close_R")keys[1]=&k;
        if(k.name=="mouth_a1")keys[2]=&k;
    }
    return keys;
}
inline MeterKeys expressionMeters(const Mesh& mesh,const RowSettings* row,const Control& control){
    MeterKeys keys{};
    if(!mesh.relative)return keys;
    // Probe the actual binding function. A bilateral blink can feed both
    // meters, but an independent eye takes precedence over a shared channel.
    auto responds=[](int ch,FaceSignal signal){
        if(ch<catalog::ruleBase)return ch==signal;
        FaceValues probe{};probe[signal]=1;
        return catalog::formulaValue(catalog::rules[ch-catalog::ruleBase].formula,probe)>0;
    };
    const Key* both=nullptr;
    for(size_t i=1;i<mesh.keys.size();++i){
        const auto& k=mesh.keys[i];
        int ch=-2;
        if(row){
            if(row->suppressed.contains(k.name))continue;
            if(auto it=row->bindings.find(k.name);it!=row->bindings.end())ch=it->second;
        }
        if(ch==-2)for(auto& b:control.signals)if(b.name==k.name)ch=int(b.channel);
        if(ch<0)continue;
        bool left=ch==ShutL||responds(ch,BlinkL),right=ch==ShutR||responds(ch,BlinkR);
        if(left&&right)both=&k;
        else if(left&&!keys[0])keys[0]=&k;
        else if(right&&!keys[1])keys[1]=&k;
        if(!keys[2]&&(ch==A||responds(ch,Open)))keys[2]=&k;
    }
    for(size_t i=0;i<2;++i)if(!keys[i])keys[i]=both;
    auto fallback=legacyMeters(mesh);
    for(size_t i=0;i<3;++i)if(!keys[i])keys[i]=fallback[i];
    return keys;
}
inline int assignedTemplate(const RowSettings* row,const catalog::Matches& matches){
    if(!row)return -1;
    if(!row->character.empty())return catalog::templateIndex(row->character);
    int legacy=0;
    for(const auto& [name,slot]:matches[0].keys){
        auto it=row->bindings.find(name);
        if(it!=row->bindings.end()&&it->second==catalog::source(slot))++legacy;
    }
    return legacy>=3?0:-1;
}
inline int applyCharacter(RowSettings& row,const catalog::Matches& matches,int next,const Control& control){
    int old=assignedTemplate(&row,matches),count=0;
    if(old>=0&&old!=next)for(const auto& [name,slot]:matches[old].keys){
        auto it=row.bindings.find(name);
        if(it!=row.bindings.end()&&it->second==catalog::source(slot))row.bindings.erase(it);
    }
    for(const auto& [name,slot]:matches[next].keys){
        int ch=catalog::source(slot);if(ch<0)continue;
        row.bindings[name]=ch;++count;
    }
    if(next!=0)for(const auto& b:control.signals){
        if((b.name=="eye_close_L"||b.name=="eye_close_R"||b.name=="mouth_a1")&&matches[0].keys.contains(b.name))
            row.bindings.try_emplace(b.name,-1);
    }
    row.character=catalog::templates[next].id;row.reviewed=true;
    return count;
}
struct RowPose {
    Weights weights;std::set<std::string> enabled;
    float time{};
};
inline RowPose resolvePose(const InputPose& input,const RowSettings* edit,const Control& control,float tongue=0,const Mesh* m=nullptr){
    RowPose out{input.base,{},input.hasTime||!m?input.absolute:m->time};
    if(input.mode=="off")return out;
    for(const auto& [name,_]:input.base)out.enabled.insert(name);
    if(edit&&edit->time)out.time=*edit->time;
    if(input.mode=="auto"){
        if(edit)for(const auto& [key,ch]:edit->bindings){
            if(auto it=control.manual.find(key);it!=control.manual.end()){
                out.weights[key]=it->second;out.enabled.insert(key);
                continue;
            }
            out.weights.erase(key);out.enabled.erase(key);
            if(edit->suppressed.contains(key))continue;
            if(auto v=signalValue(ch,input,tongue,edit)){out.weights[key]=*v;out.enabled.insert(key);}
        }
        // The same input may drive several meshes with different rest values.
        // Never bake a mesh's offset into the shared input, profile or leases.
        if(m&&m->relative&&!out.weights.empty()){
            std::optional<expression::Opposites> opposing;
            for(size_t i=1;i<m->keys.size();++i){
                const auto& k=m->keys[i];
                if(k.mute){
                    if(k.low<=0&&k.high>=0)continue;
                }else if(k.value==0)continue;
                auto it=out.weights.find(k.name);
                if(it==out.weights.end()||control.manual.contains(k.name)||(edit&&edit->manual.contains(k.name)))continue;
                int ch=-1;
                if(edit)if(auto b=edit->bindings.find(k.name);b!=edit->bindings.end())ch=b->second;
                if(ch<0)if(auto b=input.automatic.find(k.name);b!=input.automatic.end())ch=b->second;
                if(ch<0)continue;
                if(k.mute){
                    // Zero is outside this muted slider. Clamping an idle
                    // automatic signal would silently enable a nonzero pose.
                    if(it->second==0){out.weights.erase(it);out.enabled.erase(k.name);}
                    continue;
                }
                if(!opposing)opposing.emplace(input.signals,input.available);
                it->second=expression::compose(k,it->second,opposing->amount(ch),expression::automaticLimit(ch,control));
            }
        }
    }
    if(edit)for(const auto& [key,value]:edit->following){out.weights[key]=value;out.enabled.insert(key);}
    if(edit)for(const auto& [key,value]:edit->manual){out.weights[key]=value;out.enabled.insert(key);}
    return out;
}
struct SlotView {
    std::string path;std::shared_ptr<const Model> model;bool drawable=false;uint64_t epoch=0;bool resolved=false;
    bool operator==(const SlotView&) const=default;
};
struct EquippedRow {
    int part;
    RowId id;
    const Mesh* mesh; // owned by Outfit::slots
    catalog::Matches matches;
    std::string meshLabel,equipmentLabel,signature;
    std::vector<std::pair<std::string,int>> excluded;
};
inline std::string meshSignature(const Mesh& m);
struct Outfit {
    linked::Index channels;
    std::array<SlotView,5> slots{};
    std::vector<EquippedRow> rows;
    catalog::Matches combined;
    size_t keyCount=0;
    bool savePreview=false;
    explicit Outfit(const std::array<SlotView,5>& worn={}):slots(worn){
        std::vector<std::string_view> names;
        for(int part=0;part<int(slots.size());++part){
            const auto& slot=slots[part];if(!slot.model)continue;
            const auto armor=armorLabel(slot.path);
            std::map<std::string_view,size_t> materialUses;
            for(const auto& m:slot.model->meshes)if(m.keys.size()>1)++materialUses[m.materialName];
            for(const auto& m:slot.model->meshes){
                if(m.keys.size()<2)continue;
                auto meshName=m.materialName;
                if(meshName.empty())meshName="未命名网格 "+std::to_string(m.ordinal+1);
                else if(materialUses[meshName]>1)meshName+=" #"+std::to_string(m.ordinal+1);
                auto label=armor.name+"  ·  "+meshName;
                if(!armor.id.empty())label+="  ·  "+armor.id;
                rows.push_back({part,{slot.path,m.ordinal},&m,catalog::matchMesh(m),meshName,label,meshSignature(m)});
                keyCount+=m.keys.size()-1;
                for(size_t i=1;i<m.keys.size();++i){
                    const auto& k=m.keys[i];
                    if(m.relative)names.push_back(k.name);
                    channels.add({rows.size()-1,i},slot.path,k.name,k.low,k.high,m.relative&&labels::header(k.name).empty());
                }
            }
        }
        combined=rows.size()==1?rows.front().matches:catalog::matchNames(names);
        // One alias and exclusion decision for the whole outfit. Keep all copies of a winning key.
        if(rows.size()>1)for(auto& row:rows)for(size_t p=0;p<combined.size();++p){
            auto& local=row.matches[p];std::set<int> matchedSlots;
            std::erase_if(local.keys,[&](const auto& kv){
                if(!combined[p].keys.contains(kv.first)){
                    row.excluded.emplace_back(kv.first,kv.second);return true;
                }
                matchedSlots.insert(kv.second);return false;
            });
            local.count=int(matchedSlots.size());
            local.drivable=int(std::count_if(matchedSlots.begin(),matchedSlots.end(),[](int i){return catalog::source(i)>=0;}));
        }
    }
    int savedChoice(const Profile& profile) const{
        int choice=-1;
        for(const auto& row:rows){
            auto it=profile.rows.find(row.id);if(it==profile.rows.end())continue;
            int p=assignedTemplate(&it->second,row.matches);
            if(p<0||!combined[p].score())continue;
            if(choice>=0&&p!=choice)return -2;
            choice=p;
        }
        return choice;
    }
    int defaultChoice(const Profile& profile) const{
        int saved=savedChoice(profile);
        return saved!=-1?saved:catalog::suggested(combined);
    }
};
#include "方案迁移.inc"
struct PanelData {
    std::mutex lock;
    std::atomic<bool> wantNetwork{};
    std::atomic<int> uiMode{0}; // Published by the panel worker, consumed by the runtime log.
    std::shared_ptr<const OnlineStatus> network;
    std::shared_ptr<const Outfit> outfit=std::make_shared<Outfit>();
    std::shared_ptr<const Profile> profile=std::make_shared<Profile>();
    std::shared_ptr<const Control> control=std::make_shared<Control>();
    std::wstring health=L"等待驱动";
    uint64_t revision=0,reloadRequest=0;
    uint64_t neutralRequest=0,previewStart=0;RowId previewRow{};std::set<RowId> previewRows;
    uint64_t localId{},localRevision{};
    InputPose live;std::filesystem::path file;bool dirty=false,loadFailed=false;
    std::shared_ptr<const Profile> effective=profile,saved=profile;
    // Caller holds lock; recalculated only on equipment, configuration or user edits.
    void resolve(){
        ++revision;
        // Stamp legacy rows on first observation, without persisting defaults or touching the user's file.
        std::shared_ptr<Profile> identified;
        for(auto& r:outfit->rows){
            auto found=profile->rows.find(r.id);
            if(found==profile->rows.end()||!found->second.signature.empty())continue;
            if(!identified)identified=std::make_shared<Profile>(*profile);
            identified->rows.at(r.id).signature=r.signature;
        }
        if(identified)profile=identified;
        effective=std::make_shared<Profile>(outfitDefaults(*profile,*outfit,*control));
    }
};
struct SaveSnapshot {
    uint64_t revision;
    std::shared_ptr<const Profile> profile;
    std::filesystem::path path;
    bool failed;
};
inline SaveSnapshot captureSave(PanelData& data){
    return {data.revision,data.effective,data.file,data.loadFailed};
}
inline bool commitSave(PanelData& data,const SaveSnapshot& s){
    data.saved=s.profile;
    if(data.revision!=s.revision){data.dirty=true;return false;}
    data.profile=s.profile;data.dirty=false;data.loadFailed=false;return true;
}
inline bool hasManual(const Mesh& m,const Key& k,const RowSettings* r){
    return r&&(m.relative?(r->manual.contains(k.name)||r->following.contains(k.name)):r->time.has_value());
}
void startPanel(PanelData& data);
}
