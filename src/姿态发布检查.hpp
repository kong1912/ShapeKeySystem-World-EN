#pragma once
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>

namespace sks {
using PivotMask=std::bitset<5>;
using Point3=std::array<float,3>;
inline bool nearPoint(const Point3& a,const Point3& b,float eps){
    for(unsigned i=0;i<3;++i)if(!(std::abs(a[i]-b[i])<=eps))return false;
    return true;
}
// These five native pivots carry the customized face offsets. Learn only
// stationary, non-bind pivots. A stalled animation writer can remain in its
// bind/reset phase for longer than the two ordinary consistency reads.
struct PivotGuard {
    PivotMask learned{},pending{};
    std::array<unsigned,5> steady{};
    std::array<Point3,5> last{};
    uint64_t pendingSince{};unsigned changedPoses{};
    bool accept(PivotMask present,PivotMask atBind,const std::array<Point3,5>& values,
                bool poseChanged,uint64_t now,bool& appearanceChanged){
        appearanceChanged=false;
        PivotMask reset=learned&present&atBind;
        if(reset.any()){
            if(reset!=pending){pending=reset;pendingSince=now;changedPoses=0;}
            else if(poseChanged)++changedPoses;
            // A live change of appearance can legitimately replace a previous
            // offset by bind. Require progression through distinct stable poses.
            if(now-pendingSince<160||changedPoses<4)return false;
            learned.reset();steady={};appearanceChanged=true;
        }
        pending.reset();
        for(unsigned i=0;i<5;++i){
            if(!present[i]||atBind[i]){steady[i]=0;continue;}
            if(!nearPoint(values[i],last[i],.0001f))steady[i]=0;
            last[i]=values[i];if(steady[i]<12)++steady[i];
            if(steady[i]==12)learned.set(i);
        }
        return true;
    }
};
}
