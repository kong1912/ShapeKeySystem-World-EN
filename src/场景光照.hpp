#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace sks::mirror {
// Numeric fields from CBLight, CBLightParameters, CBRenderFrame and CBMhMaterialGlobal.
// No game pointers or command-list objects go to the window thread.
struct Lamp {
    float position[4],direction[4];
    uint32_t fields[4];
    float color[4];
    float shadow[16],projection[16],params[4];
    uint32_t atlas[4];
    unsigned kind()const{return fields[0]&255;}
    unsigned channel()const{return (fields[0]>>8)&255;}
    bool valid()const{
        if(kind()<1||kind()>3)return false;
        for(float v:position)if(!std::isfinite(v)||std::abs(v)>2e6f)return false;
        for(float v:direction)if(!std::isfinite(v)||std::abs(v)>1e5f)return false;
        for(float v:color)if(!std::isfinite(v)||std::abs(v)>1.e11f)return false;
        float factors[3]{};memcpy(factors,fields+1,sizeof factors);
        for(float v:factors)if(!std::isfinite(v)||std::abs(v)>1.e10f)return false;
        if(kind()!=2){
            float n=direction[0]*direction[0]+direction[1]*direction[1]+direction[2]*direction[2];
            if(n<.8f||n>1.2f)return false;
        }
        return kind()==1||position[3]>.001f;
    }
};
static_assert(sizeof(Lamp)==224);
struct LightData {
    uint32_t offset{},count{},primary{},flags{};
    float controls[4]{};
    float sh[7][4]{};
    float matrices[32]{};
    uint32_t ranges[8]{};
};
static_assert(sizeof(LightData)==304);
struct SceneLight {
    LightData data{};
    uint32_t timing[20]{};
    float global[8]{};
    std::array<Lamp,256> params{};
    bool valid()const{
        if(!data.count||data.count>256||data.offset>256-data.count)return false;
        for(float v:global)if(!std::isfinite(v)||std::abs(v)>1.e5f)return false;
        for(float v:data.controls)if(!std::isfinite(v)||std::abs(v)>1.e5f)return false;
        for(auto& l:data.sh)for(float v:l)if(!std::isfinite(v)||std::abs(v)>1e4f)return false;
        for(unsigned i=0;i<data.count;++i)if(!params[i].valid())return false;
        return true;
    }
};
}
