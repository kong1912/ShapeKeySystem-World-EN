#pragma once
#include "模型部位.hpp"
#include <algorithm>
#include <iterator>
#include <string>
#include <string_view>

namespace sks {
struct ArmorLabel {std::string name,id;};
inline ArmorLabel armorLabel(std::string path){
    // WorldDiff uses the set directory verbatim, including gender-specific f_pl / m_pl IDs.
    std::replace(path.begin(),path.end(),'/','\\');
    for(auto& c:path)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    if(independentFacePath(path))return {"独立脸模",path.substr(path.rfind('\\')+1)};
    constexpr std::string_view femaleRoot="pl\\f_equip\\",maleRoot="pl\\m_equip\\";
    bool female=path.starts_with(femaleRoot);
    if(!female&&!path.starts_with(maleRoot))return {"未知套装",{}};
    size_t start=femaleRoot.size(),end=path.find('\\',start);
    if(end==std::string::npos||end==start)return {"未知套装",{}};
    std::string id=path.substr(start,end-start);
    struct Entry {std::string_view id,female,male;};
    static constexpr Entry entries[]={
#include "套装中文名.inc"
    };
    auto it=std::lower_bound(std::begin(entries),std::end(entries),id,
        [](const Entry& entry,std::string_view key){return entry.id<key;});
    if(it==std::end(entries)||it->id!=id)return {"未收录套装",id};
    return {std::string(female?it->female:it->male),id};
}
}
