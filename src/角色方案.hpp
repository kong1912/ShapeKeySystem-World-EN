#pragma once
#include "表情控制.hpp"
#include <windows.h>
#include <string_view>
#include <unordered_map>
#pragma comment(lib,"normaliz.lib")

namespace sks::catalog {
struct Rule {const char* profile;const char* name;const char* group;int formula,direct;const wchar_t* zh=nullptr;bool exact=false;};
struct Template {const char* id;const char* label;int first,count;int parent=-1;int signatures=0;};
struct Alternative {int slot;const char* name;int rank;};
struct Blocker {int slot,other;};
inline float responseCurve(float value,float dead,float gamma,float gain){
    value=std::max(0.f,(value-dead)/(1.f-dead));
    return (gamma==1.f?value:std::pow(value,gamma))*gain;
}
#include "内置角色表.inc"
// In memory only. Disk bindings identify formulas by (profile, channel name).
constexpr int ruleBase=1000;
inline int templateIndex(std::string_view id){
    for(int i=0;i<int(std::size(templates));++i)if(templates[i].id==id)return i;
    return -1;
}
inline int lookup(std::string_view id,std::string_view name){
    int p=templateIndex(id);if(p<0)return -1;
    const auto& t=templates[p];
    for(int i=t.first;i<t.first+t.count;++i)if(rules[i].name==name)return i;
    return -1;
}
inline int source(int slot){
    const auto& r=rules[slot];
    return r.direct>=0?r.direct:r.formula>=0?ruleBase+slot:-1;
}
// Identify the layer contributed by a binding when another formula needs to
// account for its movement. A smile lid is gated by blink, unlike direct Joy.
inline int layerChannel(int source){
    if(source<ruleBase)return source<SignalCount?source:-1;
    if(size_t(source-ruleBase)>=std::size(rules))return -1;
    switch(rules[source-ruleBase].formula){
    case mizukiJoyL: return JoyL;
    case mizukiJoyR: return JoyR;
    default: return -1;
    }
}
inline std::wstring fold(std::string_view name,bool exact=false){
    if(name.empty())return {};
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name.data(),int(name.size()),nullptr,0);
    if(n<=0)return {};
    std::wstring input(n,0);MultiByteToWideChar(CP_UTF8,0,name.data(),int(name.size()),input.data(),n);
    int cap=NormalizeString(NormalizationKC,input.data(),n,nullptr,0);
    std::wstring result(std::max(0,cap),0);
    int size=cap>0?NormalizeString(NormalizationKC,input.data(),n,result.data(),cap):0;
    if(size>0)result.resize(size);else result=std::move(input);
    std::erase_if(result,[](wchar_t c){return c==L'_'||c==L'-'||iswspace(c);});
    // Disjoint namespaces so an insensitive alias cannot shadow an exact hit.
    if(exact)result.insert(result.begin(),wchar_t(1));
    else for(auto& c:result)if(c>=L'A'&&c<=L'Z')c+=L'a'-L'A';
    return result;
}
using Candidates=std::vector<std::wstring>;
inline Candidates lookupNames(std::string_view name){
    Candidates keys;
    auto add=[&](std::string_view s){
        keys.push_back(fold(s,true));keys.push_back(fold(s));
        auto pos=s.find_last_not_of("0123456789");
        if(pos!=s.npos&&pos>=3&&pos+1<s.size()&&s[pos-3]=='_'&&
           (s[pos-2]|32)=='l'&&(s[pos-1]|32)=='o'&&(s[pos]|32)=='d')
            for(bool exact:{true,false})keys.push_back(fold(s.substr(0,pos-3),exact));
    };
    add(name);
    auto first=name.find('.'),last=name.rfind('.');
    if(first!=name.npos)add(name.substr(first+1));
    if(last!=first)add(name.substr(last+1));
    return keys;
}
struct Hit {int slot,rank;};
using Index=std::unordered_map<std::wstring,Hit>;
inline const auto& indices(){
    static const auto value=[]{
        std::array<Index,std::size(templates)> indices;
        for(int p=0;p<int(indices.size());++p){
            auto& map=indices[p];const auto& t=templates[p];
            for(int i=t.first;i<t.first+t.count;++i)map[fold(rules[i].name,rules[i].exact)]={i,0};
            for(const auto& a:alternatives)if(a.slot>=t.first&&a.slot<t.first+t.count)
                map.try_emplace(fold(a.name,rules[a.slot].exact),Hit{a.slot,a.rank});
        }
        return indices;
    }();
    return value;
}
struct Match {
    std::map<std::string,int,std::less<>> keys;
    int count=0,drivable=-1,signatures=0;
    int score()const{return drivable<0?count:drivable;}
};
using Matches=std::array<Match,std::size(templates)>;
inline Matches matchNames(const std::vector<std::string_view>& keys){
    Matches out{};
    std::vector<Candidates> names;
    for(auto key:keys)names.push_back(lookupNames(key));
    for(int p=0;p<int(out.size());++p){
        auto& match=out[p];const auto& idx=indices()[p];
        std::map<int,int> best;
        std::vector<Hit> hits(names.size(),{-1,0});
        for(size_t i=0;i<names.size();++i)for(const auto& k:names[i]){
            auto it=idx.find(k);if(it==idx.end())continue;
            hits[i]=it->second;auto [pos,added]=best.emplace(hits[i].slot,hits[i].rank);
            pos->second=std::min(pos->second,hits[i].rank);break;
        }
        std::set<int> drop;
        for(auto b:blockers)if(best.contains(b.other))drop.insert(b.slot);
        std::set<int> unique;
        for(size_t i=0;i<hits.size();++i){
            auto [slot,rank]=hits[i];
            if(slot<0||rank!=best.at(slot)||drop.contains(slot))continue;
            match.keys.emplace(keys[i],slot);unique.insert(slot);
        }
        match.count=int(unique.size());
        const auto& t=templates[p];
        if(t.signatures)for(int i:unique)if(i>=t.first+t.count-t.signatures)++match.signatures;
        match.drivable=int(std::count_if(unique.begin(),unique.end(),[](int i){return source(i)>=0;}));
    }
    return out;
}
inline Matches matchMesh(const Mesh& mesh){
    if(!mesh.relative)return {};
    std::vector<std::string_view> names;
    for(size_t i=1;i<mesh.keys.size();++i)names.push_back(mesh.keys[i].name);
    return matchNames(names);
}
inline int suggested(const Matches& matches,int minimum=2,int preferred=-1){
    // An extension competes with its parent only on positive evidence.
    // Score the shared family even when the extension disables some channels.
    int best=-1,high=-1;
    for(int p=0;p<int(matches.size());++p){
        const int n=matches[p].score();
        if(n<minimum)continue;
        const auto& t=templates[p];
        int score=n;
        if(t.parent>=0){
            if(matches[p].signatures<2)continue;
            score=std::max(score,matches[t.parent].score()+matches[p].signatures);
        }
        if(score>high||(score==high&&(p==preferred||
           (best!=preferred&&std::string_view(t.id)=="arkit")))){best=p;high=score;}
    }
    return best;
}
}
