#pragma once
#include "组合预设.hpp"

namespace sks::combo {
// Shape keys carry no semantic class in either MHWKEYS version. Only opt in
// a separate clothing/body mesh. Face evidence vetoes the entire row, even
// for a key with a plausible clothing name (relative parents share a basis).
inline bool equipmentName(const S& name){
    for(auto word:{"body","cloth","outfit","dress","sleeve","skirt","shirt","pants","stocking",
        "underwear","armor","glove","jacket","boot","shoe","heel","cape","belt","corset",
        "chest","breast","hip","waist","thigh","elbow","knee","ankle","shoulder","wrist","foot",
        "upper_arm","lower_arm","upper_leg","lower_leg","costume","衣","裙","靴","裤","腰","胸","身体","手套"}){
        auto p=name.find(word);
        if(p!=S::npos&&(!p||name[p-1]<'a'||name[p-1]>'z'))return true;
    }
    return false;
}
inline bool faceName(const S& name){
    for(auto word:{"face","facial","eye","brow","blink","vrc.","viseme","pupil","iris","mouth",
        "lip","cheek","nose","tongue","jaw","smile","frown","teeth","lash","wink","瞳","脸","面部",
        "顔","眉","眼","嘴","舌","唇","视线","表情","眨","笑","頬","まぶた","まゆ","口"})
        if(name.find(word)!=S::npos)return true;
    return false;
}
inline bool equipmentMesh(const Mesh& m){
    if(!m.indices||!m.count||m.keys.size()<2)return false;
    auto material=canonical(m.materialName);
    if(faceName(material))return false;
    bool positive=equipmentName(material);
    for(size_t i=1;i<m.keys.size();++i){
        auto& k=m.keys[i];
        const auto name=canonical(k.name);
        if(faceName(name))return false;
        for(auto& alias:catalog::lookupNames(k.name))
            for(auto& index:catalog::indices())if(index.contains(alias))return false;
        if(!positive&&(!m.relative||labels::header(k.name).empty())&&!equipmentName(name))return false;
    }
    return true;
}
inline bool equipmentDelta(const Mesh& m,size_t i){
    const auto& k=m.keys[i];
    if(m.relative&&(k.parent==i||k.low>=k.high||!labels::header(k.name).empty()))return false;
    auto enabled=[&](U v){return k.mask<0||m.masks[k.mask][v]>0;};
    auto changed=[&](const Key& a){
        for(auto& d:a.rows)if(enabled(d.index)&&d.v!=Vec3{})return true;
        if(!k.staticNormals)for(auto& d:a.normals)if(enabled(d.index))return true;
        return false;
    };
    return changed(k)||(m.relative&&changed(m.keys[k.parent]));
}
inline bool hasEquipment(const Mesh& m){
    if(!equipmentMesh(m))return false;
    for(size_t i=1;i<m.keys.size();++i)if(equipmentDelta(m,i))return true;
    return false;
}
inline bool blocked(const WSK_Key& k){
    return (k.flags&WSK_NO_FACE_INPUT)&&!(k.flags&WSK_EQUIPMENT);
}
}
