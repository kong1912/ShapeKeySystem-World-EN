#pragma once
#include <string_view>
namespace sks {
// Logical channels. The face is controller slot 7, never an index into armor tables.
inline constexpr unsigned armorSlots=5,faceSlot=armorSlots,modelSlots=faceSlot+1;
inline bool independentFacePath(std::string_view path){
    constexpr std::string_view pattern=R"(pl\?_face\face###\mod\?_face###)";
    if(path.size()!=pattern.size())return false;
    char sex=0;
    for(size_t i=0;i<path.size();++i){
        char c=path[i];
        if(c>='A'&&c<='Z')c=char(c-'A'+'a');
        if(c=='/')c='\\';
        if(pattern[i]=='?'){
            if((c!='f'&&c!='m')||(sex&&c!=sex))return false;
            sex=c;
        }else if(pattern[i]=='#'){
            if(c<'0'||c>'9')return false;
        }else if(c!=pattern[i])return false;
    }
    return path.substr(pattern.find('#'),3)==path.substr(path.size()-3);
}
}
