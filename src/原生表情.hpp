#pragma once
#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>

namespace sks {
// Profiles persist these indices. Append new channels after the existing IDs.
enum FaceSignal { BlinkL, BlinkR, Open, BrowUpL, BrowUpR, BrowDownL, BrowDownR, InnerUpL, InnerUpR, GazeUp, GazeDown, GazeLeft, GazeRight, SmileL, SmileR, FrownL, FrownR, WideL, WideR, NarrowL, NarrowR, BringL, BringR,
    BrowSurpL, BrowSurpR, SquintL, SquintR, EyeWideL, EyeWideR, JoyL, JoyR, HalfL, HalfR, PuffL, PuffR, U, O, IShape, E, PressL, PressR, ShutL, ShutR, LiftL, LiftR, A, StretchL, StretchR, PurseL, PurseR, TongueCue,
    EyeYawPosL, EyeYawPosR, EyeYawNegL, EyeYawNegR, EyePitchPosL, EyePitchPosR, EyePitchNegL, EyePitchNegR, UpperLipL, UpperLipR, LowerLipL, LowerLipR, RollTopL, RollTopR, RollBottomL, RollBottomR, SneerL, SneerR, CheekLiftL, CheekLiftR, CheekInL, CheekInR, DimpleL, DimpleR, InnerDownL, InnerDownR, LidLiftL, LidLiftR, FunnelL, FunnelR, PuckerL, PuckerR, MinorSmileL, MinorSmileR, LipUp, LipDown, LipLeft, LipRight, ChinUp, SignalCount };
struct SignalSpec {const char* name;const wchar_t* label;float zero,full;};
inline constexpr std::array<SignalSpec,SignalCount> signalSpecs{{
    {"blink_L",L"左眼闭合",1.300f,0.000f},
    {"blink_R",L"右眼闭合",1.270f,0.000f},
    {"mouth_open",L"张嘴",0.520f,2.200f},
    {"brow_up_L",L"左眉抬起",0.055f,0.820f},
    {"brow_up_R",L"右眉抬起",0.055f,0.820f},
    {"brow_down_L",L"左眉压低",0.055f,0.820f},
    {"brow_down_R",L"右眉压低",0.055f,0.820f},
    {"brow_inner_up_L",L"左眉头挑起",0.075f,0.850f},
    {"brow_inner_up_R",L"右眉头挑起",0.075f,0.850f},
    {"gaze_up",L"向上看",1.200f,13.000f},
    {"gaze_down",L"向下看",1.200f,13.000f},
    {"gaze_L",L"向角色左侧看",1.200f,17.000f},
    {"gaze_R",L"向角色右侧看",1.200f,17.000f},
    {"smile_L",L"左嘴角上扬",0.045f,0.530f},
    {"smile_R",L"右嘴角上扬",0.045f,0.530f},
    {"frown_L",L"左嘴角下压",0.045f,0.530f},
    {"frown_R",L"右嘴角下压",0.045f,0.530f},
    {"stretch_L",L"左嘴角外拉",0.040f,0.430f},
    {"stretch_R",L"右嘴角外拉",0.040f,0.430f},
    {"narrow_L",L"左嘴角内收",0.040f,0.430f},
    {"narrow_R",L"右嘴角内收",0.040f,0.430f},
    {"brow_bring_L",L"左眉头向内收拢",0.065f,0.450f},
    {"brow_bring_R",L"右眉头向内收拢",0.065f,0.450f},
    {"brow_surprise_L",L"左惊讶眉",0.f,1.f},
    {"brow_surprise_R",L"右惊讶眉",0.f,1.f},
    {"squint_L",L"左眼收紧",0.f,1.f},
    {"squint_R",L"右眼收紧",0.f,1.f},
    {"eye_wide_L",L"左眼睁大",0.f,1.f},
    {"eye_wide_R",L"右眼睁大",0.f,1.f},
    {"joy_L",L"左笑眼",0.f,1.f},
    {"joy_R",L"右笑眼",0.f,1.f},
    {"half_L",L"左眼半合",0.f,1.f},
    {"half_R",L"右眼半合",0.f,1.f},
    {"cheek_puff_L",L"左腮外鼓",0.f,1.f},
    {"cheek_puff_R",L"右腮外鼓",0.f,1.f},
    {"vowel_u",L"撮唇 U",0.f,1.f},
    {"vowel_o",L"圆口 O",0.f,1.f},
    {"vowel_i",L"横展小开口 I",0.f,1.f},
    {"vowel_e",L"横展开口 E",0.f,1.f},
    {"lip_press_L",L"左侧抿唇",0.f,1.f},
    {"lip_press_R",L"右侧抿唇",0.f,1.f},
    {"shinano_blink_L",L"信浓 · 左闭眼",0.f,1.f},
    {"shinano_blink_R",L"信浓 · 右闭眼",0.f,1.f},
    {"shinano_brow_L",L"信浓 · 左抬眉",0.f,1.f},
    {"shinano_brow_R",L"信浓 · 右抬眉",0.f,1.f},
    {"vowel_a",L"开口 A",0.f,1.f},
    {"shinano_wide_L",L"信浓 · 左嘴角外拉",0.f,1.f},
    {"shinano_wide_R",L"信浓 · 右嘴角外拉",0.f,1.f},
    {"shinano_narrow_L",L"信浓 · 左嘴角内收",0.f,1.f},
    {"shinano_narrow_R",L"信浓 · 右嘴角内收",0.f,1.f},
    {"tongue_cue",L"伸舌 · 自定动作或试播",0.f,1.f},
    {"EyeYawPosL",L"左眼球向角色左侧",1.2f,17.f},
    {"EyeYawPosR",L"右眼球向角色左侧",1.2f,17.f},
    {"EyeYawNegL",L"左眼球向角色右侧",1.2f,17.f},
    {"EyeYawNegR",L"右眼球向角色右侧",1.2f,17.f},
    {"EyePitchPosL",L"左眼球向上",1.2f,13.f},
    {"EyePitchPosR",L"右眼球向上",1.2f,13.f},
    {"EyePitchNegL",L"左眼球向下",1.2f,13.f},
    {"EyePitchNegR",L"右眼球向下",1.2f,13.f},
    {"UpperLipL",L"左上唇抬高",.035f,.46f},
    {"UpperLipR",L"右上唇抬高",.035f,.46f},
    {"LowerLipL",L"左下唇压低",.035f,.55f},
    {"LowerLipR",L"右下唇压低",.035f,.55f},
    {"RollTopL",L"左上唇内卷估计",.035f,.35f},
    {"RollTopR",L"右上唇内卷估计",.035f,.35f},
    {"RollBottomL",L"左下唇内卷估计",.035f,.35f},
    {"RollBottomR",L"右下唇内卷估计",.035f,.35f},
    {"SneerL",L"左鼻翼上提",.035f,.35f},
    {"SneerR",L"右鼻翼上提",.035f,.35f},
    {"CheekLiftL",L"左脸颊抬起",.025f,.27f},
    {"CheekLiftR",L"右脸颊抬起",.025f,.27f},
    {"CheekInL",L"左吸腮",.035f,.35f},
    {"CheekInR",L"右吸腮",.035f,.35f},
    {"DimpleL",L"左嘴角后收",.035f,.35f},
    {"DimpleR",L"右嘴角后收",.035f,.35f},
    {"InnerDownL",L"左眉头压低",.075f,.85f},
    {"InnerDownR",L"右眉头压低",.075f,.85f},
    {"LidLiftL",L"左下眼睑上提",.025f,.23f},
    {"LidLiftR",L"右下眼睑上提",.025f,.23f},
    {"FunnelL",L"左张口收圆估计",0.f,1.f},
    {"FunnelR",L"右张口收圆估计",0.f,1.f},
    {"PuckerL",L"左合口前撮估计",0.f,1.f},
    {"PuckerR",L"右合口前撮估计",0.f,1.f},
    {"MinorSmileL",L"左轻微提嘴角估计",0.f,1.f},
    {"MinorSmileR",L"右轻微提嘴角估计",0.f,1.f},
    {"LipUp",L"双唇上移",.035f,.45f},
    {"LipDown",L"双唇下移",.035f,.45f},
    {"LipLeft",L"双唇左移",.035f,.43f},
    {"LipRight",L"双唇右移",.035f,.43f},
    {"ChinUp",L"下唇上提",.035f,.48f},
}};
using FaceValues=std::array<float,SignalCount>;
using FaceMask=std::bitset<SignalCount>;
struct SideDetail {
    float upper=NAN,lower=NAN,cheekUp=NAN,cheekOut=NAN,lipPress=NAN,lipForward=NAN;
};
struct RawFace {
    std::array<SideDetail,2> detail;
    FaceValues value{};FaceMask valid{};
    void set(FaceSignal ch,float v){
        if(std::isfinite(v)){value[ch]=v;valid.set(ch);}
    }
};
// Calibration follows an individual face, independent of equipment and pose buffers.
// An unchanged publication is one observation, even if it lasts several minutes.
// Direct blink, jaw and gaze measurements never wait for this reference.
struct NeutralProgress {
    unsigned valid{},credible{};
    bool take{},settling{};
    void advance(const RawFace& r,bool changed){
        const auto finite=[&](FaceSignal c){return r.valid[c]&&std::isfinite(r.value[c]);};
        take=false;settling=false;
        if(!finite(BlinkL)||!finite(BlinkR)||!finite(Open)){
            if(r.valid.any()&&valid<80)++valid;
            return;
        }
        if(valid<80)++valid;
        if(changed&&credible<61&&r.value[BlinkL]>=.96f&&r.value[BlinkR]>=.96f&&
           r.value[Open]>=-.30f&&r.value[Open]<=.79f){
            ++credible;take=true;
        }
    }
    bool busy() const{return valid<80||settling;}
};
struct NeutralAxis {
    std::array<float,61> samples{};unsigned count=0;float center=0,target=0;
    bool started{},published{};
    unsigned valid{};bool include=true,moving{};
    void begin(const NeutralProgress& p){valid=p.valid;include=p.take;moving=false;}
    float centered(float v){
        if(!std::isfinite(v)||std::abs(v)>40.f)return NAN;
        if(!started){started=true;center=target=v;}
        const bool add=include&&count<samples.size();
        if(add)samples[count++]=v;
        auto n=valid?valid:count;
        if(n<61)return NAN;
        // A still or atypical opening frame is a provisional reference. Finish
        // calibration from later credible poses, with a bounded correction per tick.
        if(count&&(!published||(add&&(count==1||count%5==0||count==61)))){
            auto mid=samples.begin()+count/2;
            std::nth_element(samples.begin(),mid,samples.begin()+count);target=*mid;
        }
        if(!published){published=true;center=target;}
        else if(center!=target){
            center+=std::clamp(target-center,-.010f,.010f);
            moving=std::abs(target-center)>.000001f;
        }
        float scale=valid?std::min(1.f,float(n-60)/16.f):1.f;
        return (v-center)*scale;
    }
    void measure(RawFace& out,float v,FaceSignal positive,int negative=-1){
        float delta=centered(v);out.set(positive,delta);
        if(negative>=0)out.set(static_cast<FaceSignal>(negative),-delta);
    }
};
inline float faceWeight(float raw,float zero,float full){
    return std::clamp((raw-zero)/(full-zero),0.f,1.f);
}
// Round .20 + .22 once so a Blender rest of .42 stays exactly still.
inline constexpr float gazeLimit=.42f;
inline constexpr bool upwardChannel(int channel){
    return channel==GazeUp||channel==EyePitchPosL||channel==EyePitchPosR;
}
// Apply the upward gaze curve once, before clipping, per-eye mixing and fade.
// Explicit control.txt ranges keep their original linear response.
inline float defaultSignalWeight(int channel,float raw){
    const auto& spec=signalSpecs[channel];
    if(upwardChannel(channel)){
        // Preserve small glances through 3.56°. Keep 13° and 23° distinguishable.
        constexpr float knee=.20f,room=.22f;
        const float excess=(raw-spec.zero)/(spec.full-spec.zero)-knee;
        if(excess>0)return knee+room*excess/(room+excess);
    }
    return faceWeight(raw,spec.zero,spec.full);
}
}
