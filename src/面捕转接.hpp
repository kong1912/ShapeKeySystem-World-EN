#pragma once
#include "面捕输入.hpp"

namespace sks::combo {
// Phone coefficients are already normalized. Keep this data out of the game's
// neutral calibration, the remote actors and the user's saved bindings.
struct CameraPose {
    FaceValues weights{};
    FaceMask valid{};
    void set(int i,float x){valid.set(i);weights[i]=x;}
    explicit CameraPose(const std::array<float,52>& frame){
        // Resolve names once. The bridge wire order is Capture::names().
        static const auto inputSlots=[]{
            std::array<int,SignalCount> slots{};slots.fill(-1);
            const auto& names=Capture::names();
            auto assign=[&](const char* name,std::initializer_list<int> targets){
                auto it=std::find(names.begin(),names.end(),S("in.")+name);
                if(it!=names.end())for(int i:targets)slots[i]=int(it-names.begin());
            };
            assign("eyeBlinkLeft",{BlinkL,ShutL});assign("eyeBlinkRight",{BlinkR,ShutR});
            assign("eyeWideLeft",{EyeWideL});assign("eyeWideRight",{EyeWideR});
            assign("eyeSquintLeft",{SquintL});assign("eyeSquintRight",{SquintR});
            assign("browDownLeft",{BrowDownL});assign("browDownRight",{BrowDownR});
            assign("browInnerUp",{InnerUpL,InnerUpR});
            assign("browOuterUpLeft",{BrowUpL,LiftL});assign("browOuterUpRight",{BrowUpR,LiftR});
            assign("noseSneerLeft",{SneerL});assign("noseSneerRight",{SneerR});
            assign("cheekSquintLeft",{CheekLiftL,JoyL});assign("cheekSquintRight",{CheekLiftR,JoyR});
            assign("cheekPuff",{PuffL,PuffR});
            assign("mouthSmileLeft",{SmileL});assign("mouthSmileRight",{SmileR});
            assign("mouthFrownLeft",{FrownL});assign("mouthFrownRight",{FrownR});
            assign("mouthDimpleLeft",{DimpleL});assign("mouthDimpleRight",{DimpleR});
            assign("mouthStretchLeft",{WideL,StretchL});assign("mouthStretchRight",{WideR,StretchR});
            assign("mouthPressLeft",{PressL});assign("mouthPressRight",{PressR});
            assign("mouthUpperUpLeft",{UpperLipL});assign("mouthUpperUpRight",{UpperLipR});
            assign("mouthLowerDownLeft",{LowerLipL});assign("mouthLowerDownRight",{LowerLipR});
            assign("mouthFunnel",{FunnelL,FunnelR,sks::U});assign("mouthPucker",{PuckerL,PuckerR,PurseL,PurseR});
            assign("mouthLeft",{LipLeft});assign("mouthRight",{LipRight});
            assign("mouthShrugUpper",{LipUp});assign("mouthShrugLower",{ChinUp});
            assign("mouthRollUpper",{RollTopL,RollTopR});assign("mouthRollLower",{RollBottomL,RollBottomR});
            assign("jawOpen",{Open,A});assign("tongueOut",{TongueCue});
            assign("eyeLookUpLeft",{EyePitchPosL});assign("eyeLookUpRight",{EyePitchPosR});
            assign("eyeLookDownLeft",{EyePitchNegL});assign("eyeLookDownRight",{EyePitchNegR});
            assign("eyeLookOutLeft",{EyeYawPosL});assign("eyeLookInRight",{EyeYawPosR});
            assign("eyeLookInLeft",{EyeYawNegL});assign("eyeLookOutRight",{EyeYawNegR});
            return slots;
        }();
        for(int i=0;i<SignalCount;++i)if(inputSlots[i]>=0&&inputSlots[i]<int(frame.size()))set(i,frame[inputSlots[i]]);
        set(O,weights[Open]*weights[FunnelL]);
        for(int i:{EyePitchPosL,EyePitchPosR,EyeYawPosL,EyeYawPosR}){
            int opposite=i+2;
            float delta=weights[i]-weights[opposite];
            weights[i]=std::max(0.f,delta);weights[opposite]=std::max(0.f,-delta);
        }
        set(GazeUp,(weights[EyePitchPosL]+weights[EyePitchPosR])*.5f);
        set(GazeDown,(weights[EyePitchNegL]+weights[EyePitchNegR])*.5f);
        set(GazeLeft,(weights[EyeYawPosL]+weights[EyeYawPosR])*.5f);
        set(GazeRight,(weights[EyeYawNegL]+weights[EyeYawNegR])*.5f);
    }
    std::optional<float> resolve(int slot)const{
        if(slot<0||size_t(slot)>=std::size(catalog::rules))return {};
        const auto& rule=catalog::rules[slot];
        if(rule.direct>=0&&valid[rule.direct])return weights[rule.direct];
        if(rule.formula>=0&&catalog::formulaReady(rule.formula,valid))
            return catalog::formulaValue(rule.formula,weights);
        return {};
    }
};
}
