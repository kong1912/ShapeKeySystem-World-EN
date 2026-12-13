#pragma once
#include "原生表情.hpp"
#include "姿态发布检查.hpp"
#include <cstdint>

namespace sks::npc {
// In 421810 the two story/elder layouts put the facial groups directly
// below head 4. 415 and 417 are optional neck helpers. Never reinterpret
// a partial overlap of function numbers on a body or an Otomo skeleton.
struct FaceLayout {
    using Ids=std::array<int,119>;
    unsigned count{};
    bool compatible{},flat{},feline{};
    // Otomo uses a different topology. 352 (right eyeball) is absent
    // on the 68-joint layout. All of its tracked controls parent to 4.
    static bool felineId(int k){
        return (k>=300&&k<=314)||(k>=320&&k<=332)||(k>=340&&k<=352)||
               (k>=360&&k<=371)||(k>=399&&k<=413)||k==418;
    }
    static int group(int id){
        if(id>=300&&id<=313)return 418;
        if((id>=315&&id<=326)||id==360)return 314;
        if((id>=328&&id<=339)||id==361)return 327;
        if(id>=341&&id<=359)return 340;
        if(id==372||(id>=374&&id<=402))return 373;
        return 4;
    }
    static bool pivot(int id){return id==314||id==327||id==340||id==373||id==418;}
    bool parentMatches(unsigned id,int parent,unsigned expected)const{
        if(!compatible||id<300||id>418)return false;
        if(feline)return expected==4&&parent==4&&felineId(id);
        if(group(id)!=int(expected))return false;
        return parent==(flat?4:int(expected));
    }
    void check(const Ids& index,const Ids& parent,bool unique){
        count=unsigned(std::count_if(index.begin(),index.end(),[](int i){return i>=0;}));
        compatible=feline=false;flat=index[14]<0;
        if(unique&&(count==69||count==68)){
            for(int k=300;k<=418;++k){
                bool present=index[k-300]>=0;
                if(present!=(felineId(k)&&(count!=68||k!=352)))return;
                if(present&&parent[k-300]!=4)return;
            }
            feline=flat=compatible=true;return;
        }
        if(!unique||!(count==119||count==114||count==112))return;
        for(int id=300;id<=418;id++){
            auto at=id-300;
            if(flat&&pivot(id)){if(index[at]>=0)return;continue;}
            if(flat&&(id==415||id==417)){
                if(count==112){if(index[at]>=0)return;continue;}
                if(index[at]<0||(parent[at]!=3&&parent[at]!=4))return;
                continue;
            }
            if(index[at]<0||parent[at]!=(flat?4:group(id)))return;
        }
        compatible=true;
    }
};
// Adapt the three absolute distances to the existing hunter signal convention.
// All other translations are centered independently per actor by NeutralAxis.
// Only the reference moves gradually. A one-frame blink or syllable passes intact.
struct Reference {
    std::array<float,81> observations{};
    unsigned n{};
    float bind{},value{},goal{};
    void reset(float v){n=0;bind=value=goal=v;}
    void observe(float v,bool eye){
        if(n>=observations.size())return;
        if(eye?(v<.55f*bind||v>2.25f*bind):(v<bind-.59f||v>bind+.43f))return;
        observations[n++]=v;
        if(n==1||n%8==0||n==observations.size()){
            auto rank=observations.begin()+(n-1)*(eye?7:2)/10;
            std::nth_element(observations.begin(),rank,observations.begin()+n);
            goal=eye?std::clamp(*rank,.56f*bind,2.1f*bind):std::clamp(*rank,bind-.50f,bind+.34f);
            if(n==1&&(eye?v>=bind*.68f:std::abs(v-bind)<.27f))value=goal;
        }
    }
    void step(){value+=std::clamp(goal-value,-.009f,.009f);}
    bool moving()const{return std::abs(goal-value)>.00001f;}
};
struct Calibration {
    Reference left,right,jaw;
    Point3 hinge{}; // rest translation of the Otomo jaw pivot 399
    float radius{},drop{};
    std::array<Point3,10> rest{};
    static constexpr int anchors[]={321,325,334,338,381,388,384,385,308,310};
    static constexpr int otomoAnchors[]={323,330,343,350,369,404,367,371,301,306};
    float scale=1;
    bool animated{},feline{};
    unsigned quietLids{};
    bool squintReference{};
    unsigned id(unsigned i)const{return feline?otomoAnchors[i]:anchors[i];}
    bool reset(){
        float l=rest[0][1]-rest[1][1],r=rest[2][1]-rest[3][1],j=rest[4][1]-rest[5][1];
        float width=rest[6][0]-rest[7][0];
        for(auto& pt:rest)for(auto c:pt)if(!std::isfinite(c)||std::abs(c)>40)return false;
        if(feline){
            if(!(l>.2f&&l<6&&r>.2f&&r<6&&j>.5f&&j<4.5f&&width>5&&width<15&&
                 rest[0][0]>0&&rest[2][0]<0))return false;
            for(auto c:hinge)if(!std::isfinite(c)||std::abs(c)>40)return false;
            radius=rest[5][2]-hinge[2];
            drop=rest[5][1]-hinge[1];
            if(!(radius>4&&radius<32&&std::abs(drop)<radius))return false;
        }else if(!(l>.12f&&l<4&&r>.12f&&r<4&&j>-2&&j<2&&width>1&&width<14))return false;
        left.reset(l);right.reset(r);jaw.reset(j);animated=false;quietLids=0;squintReference=false;
        scale=std::clamp((feline?8.38f:5.05f)/width,.72f,1.3f);
        return true;
    }
    template<class Pose> bool atRest(const Pose& pose)const{
        for(unsigned i=0;i<rest.size();++i)
            if(!nearPoint(rest[i],pose[id(i)-300].xyz,.00001f))return false;
        return true;
    }
    // Project a point on the resting chin through the live mandible. On
    // these rigs 404 is a skin correction that moves UP as the jaw opens.
    // Adding its signed delta to the pitch cancels genuine speech. Use the
    // hinge translation and rotation once, in units of that actor's lever arm.
    float mandible(float pitch,float y)const{
        if(!feline||!std::isfinite(pitch)||!std::isfinite(y)||radius<=0)return NAN;
        const float down=hinge[1]-y+radius*std::sin(pitch)+drop*(1.f-std::cos(pitch));
        return .38f+std::clamp(down/radius-.025f,0.f,.60f)*3.6f;
    }
    bool moving()const{return left.moving()||right.moving()||jaw.moving();}
    void adapt(float& l,float& r,float& j,bool changed){
        if(!(std::isfinite(l)&&std::isfinite(r)&&std::isfinite(j)))return;
        if(changed){
            left.observe(l,true);right.observe(r,true);
            if(!feline)jaw.observe(j,false);
        }
        left.step();right.step();jaw.step();
        l=l*(1.43f/std::max(left.value,.15f));
        r=r*(1.40f/std::max(right.value,.15f));
        if(!feline)j=.38f+(j-jaw.value)*scale;
    }
};
}
