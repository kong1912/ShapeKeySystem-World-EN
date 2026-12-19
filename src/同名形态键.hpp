#pragma once
#include "形态模型.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace sks::linked {
// An index is built for one outfit/actor at a time. Never use translated
// display names, material names, or the looser expression template aliases.
using Id=std::pair<std::string,std::string>;
inline std::string scope(std::string path){
    for(auto& c:path)if(c=='\\')c='/';else if(c>='A'&&c<='Z')c+=32;
    if(path.starts_with("pl/f_equip/")||path.starts_with("pl/m_equip/")){
        auto end=path.find('/',11);
        if(end!=std::string::npos&&end>11)path.resize(end);
    }
    return path; // Unknown layouts stay local to their exact model.
}
inline std::string name(std::string_view raw){
    auto i=raw.find_last_not_of("0123456789");
    if(i!=raw.npos&&i>=4&&i+1<raw.size()&&raw[i-3]=='_'&&
       (raw[i-2]|32)=='l'&&(raw[i-1]|32)=='o'&&(raw[i]|32)=='d')
        raw=raw.substr(0,i-3);
    return std::string(raw);
}
inline Id id(const std::string& path,std::string_view raw){return {scope(path),name(raw)};}
// Presence check only. A relative parent can supply a displacement even when
// the child has no rows. A v2 normal-only key is also a real effect.
inline bool noDelta(const Mesh& m,size_t index){
    if(!m.relative||!index||index>=m.keys.size())return false;
    auto& k=m.keys[index];
    if(k.parent>=m.keys.size())return false;
    auto& parent=m.keys[k.parent];
    return k.rows.empty()&&parent.rows.empty()&&k.normals.empty()&&parent.normals.empty();
}
struct Member {
    size_t row,key;
    bool operator==(const Member&)const=default;
};
struct Group {
    Id id;
    std::vector<Member> members;
    float low{},high{};
    bool merged()const{return members.size()>1;}
};
struct Index {
    std::map<Id,size_t> byName;
    std::vector<Group> groups;
    void add(Member member,const std::string& path,std::string_view raw,float low,float high,bool relative){
        auto i=groups.size();
        Id key;
        if(relative&&!path.empty()){
            key=id(path,raw);
            i=byName.try_emplace(key,i).first->second;
        }
        if(i==groups.size())groups.push_back({std::move(key),{},low,high});
        auto& g=groups[i];
        g.members.push_back(member);
        g.low=std::min(low,g.low);g.high=std::max(high,g.high);
    }
};
struct Summary {
    size_t pins{},count{};
    float value{};
    bool mixed=false;
    void add(float v,bool pinned){
        if(count&&std::abs(value-v)>1.e-5f)mixed=true;
        if(!count||(!pinned&&pins==count))value=v;
        ++count;if(pinned)++pins;
    }
    bool allPinned()const{return count&&pins==count;}
};
}
