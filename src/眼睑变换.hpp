#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <cstdint>

// Arithmetic on copied samples only. Caller verifies ownership/phase and
// supplies the transforms actually used on this publication and a compatible
// reference from the same rig. IDs are fixed; indexes within the rig are not.
namespace sks::eyelids {
using Four=std::array<float,4>;
inline constexpr std::array<unsigned,4> bones{321,325,334,338};
struct Transform {
    Four rest,scale,offset;
    bool valid()const noexcept {
        for(unsigned j=0;j<4;++j)
            if(!std::isfinite(rest[j])||!std::isfinite(offset[j])||
               !std::isfinite(scale[j])||scale[j]<=1.e-4f)return false;
        return true;
    }
    bool operator==(const Transform&)const=default;
};
struct Sample {
    Four raw,reference;
    float gap(bool left,bool original=false)const noexcept {
        const auto& v=original?raw:reference;
        unsigned k=left?0u:2u;
        return v[k]-v[k+1];
    }
};
struct Map {
    bool identity=true;
    std::array<double,4> mul{},bias{};
    static std::optional<Map> prepare(const Transform& source,const Transform& reference)noexcept{
        if(!source.valid()||!reference.valid())return std::nullopt;
        Map r;
        if(source==reference)return r;
        r.identity=false;
        for(unsigned k=0;k<4;++k){
            double a=double(reference.scale[k])/source.scale[k];
            double b0=source.rest[k]*(1.-source.scale[k])+source.offset[k];
            double b1=reference.rest[k]*(1.-reference.scale[k])+reference.offset[k];
            r.mul[k]=a;r.bias[k]=b1-a*b0;
        }
        return r;
    }
    std::optional<Sample> apply(const Four& input)const noexcept{
        Sample r{input,input};
        for(unsigned k=0;k<4;++k){
            if(!(std::abs(input[k])<40.f))return std::nullopt;
            if(!identity){
                double v=mul[k]*input[k]+bias[k];
                if(!(std::abs(v)<40.))return std::nullopt;
                r.reference[k]=float(v);
                if(!(std::abs(r.reference[k])<40.f))return std::nullopt;
            }
        }
        return r;
    }
};
}