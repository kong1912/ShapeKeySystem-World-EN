#pragma once
#include "角色方案.hpp"

namespace sks::expression {
// The default upward signal has already been curved. Its endpoint is also
// the endpoint of the authored blend. Explicit control.txt ranges stay linear.
inline float automaticLimit(int ch,const Control& control){
    if(ch<catalog::ruleBase&&!upwardChannel(ch))return 1.f;
    FaceValues up{};
    up[GazeUp]=up[EyePitchPosL]=up[EyePitchPosR]=gazeLimit;
    for(const auto& b:control.signals)if(upwardChannel(b.channel))up[b.channel]=1.f;
    if(ch<catalog::ruleBase)return up[ch];
    // Only upward bindings respond to this probe. Use the same formula for
    // independent eyes and averages, including a custom range on just one eye.
    const auto& rule=catalog::rules[ch-catalog::ruleBase];
    const float limit=catalog::formulaValue(rule.formula,up);
    return limit>0?limit:1.f;
}

// Only move the authored rest, never last frame. A rest beyond the automatic
// endpoint must neither snap down nor receive additional upward travel.
inline float compose(const Key& key,float signal,float opposite,float limit){
    const float base=initialWeight(key);
    if(base==0||key.value==0)return std::clamp(signal,key.low,key.high);
    const float neutral=std::clamp(0.f,key.low,key.high);
    const float end=std::clamp(limit,key.low,key.high);
    const float rest=base>neutral?std::lerp(base,neutral,std::clamp(opposite,0.f,1.f)):base;
    // A narrow positive slider still saturates at its old threshold. A
    // negative-only key can open toward its upper endpoint without a jump.
    const float range=key.high>0?std::min(limit,key.high):limit;
    return std::lerp(rest,std::max(base,end),std::clamp(signal,0.f,range)/range);
}

// Reverse the *input semantics* on this actor. Reuse the actual formula for
// per-eye, averaged and combined mappings. Missing channels contribute zero.
struct Opposites {
    FaceValues reverse{};
    explicit Opposites(const FaceValues& signals,const FaceMask& valid){
        auto get=[&](int i){return valid[i]?signals[i]:0.f;};
        auto pair=[&](int a,int b){reverse[a]=get(b);reverse[b]=get(a);};
        pair(GazeUp,GazeDown);pair(GazeLeft,GazeRight);
        pair(LipLeft,LipRight);pair(LipUp,LipDown);
        // All paired channels in FaceSignal are serialized L then R.
        for(int i=0;i<2;++i){
            pair(EyePitchPosL+i,EyePitchNegL+i);pair(EyeYawPosL+i,EyeYawNegL+i);
            pair(InnerUpL+i,InnerDownL+i);pair(PuffL+i,CheekInL+i);
            pair(SmileL+i,FrownL+i);
            reverse[FrownL+i]=std::max(get(SmileL+i),get(MinorSmileL+i));
            reverse[BrowUpL+i]=reverse[LiftL+i]=reverse[BrowSurpL+i]=get(BrowDownL+i);
            reverse[BrowDownL+i]=std::max({get(BrowUpL+i),get(LiftL+i),get(BrowSurpL+i)});
            reverse[WideL+i]=reverse[StretchL+i]=std::max(get(NarrowL+i),get(PurseL+i));
            reverse[NarrowL+i]=reverse[PurseL+i]=std::max(get(WideL+i),get(StretchL+i));
            reverse[PressL+i]=std::max(get(Open),get(A));
            const float blink=std::max(get(BlinkL+i),get(ShutL+i));
            reverse[BlinkL+i]=reverse[ShutL+i]=get(EyeWideL+i);
            reverse[SquintL+i]=reverse[HalfL+i]=reverse[JoyL+i]=std::max(get(EyeWideL+i),blink);
            reverse[EyeWideL+i]=std::max({blink,get(HalfL+i),get(SquintL+i),get(JoyL+i)});
        }
    }
    float amount(int ch)const{
        // Minor smile is auxiliary in compound smile formulas. Do not count
        // the frown twice when the same formula already reads Smile.
        if(ch==MinorSmileL||ch==MinorSmileR)return reverse[SmileL+ch-MinorSmileL];
        if(ch>=0&&ch<SignalCount)return reverse[ch];
        if(ch<catalog::ruleBase||size_t(ch-catalog::ruleBase)>=std::size(catalog::rules))return 0;
        const int f=catalog::rules[ch-catalog::ruleBase].formula;
        // An opening eye opposes closure regardless of how the closing
        // motion is shared between blink, joy and the other lid shapes.
        if(int primary=catalog::compensatedChannel(f);primary>=0)return reverse[primary];
        // A blink used as an inhibitor of squint must not inhibit its release.
        FaceValues withoutBlink=reverse;
        withoutBlink[BlinkL]=withoutBlink[BlinkR]=0;
        return std::max(catalog::formulaValue(f,reverse),catalog::formulaValue(f,withoutBlink));
    }
};
}
