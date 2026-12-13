#pragma once
#include "原生表情.hpp"

namespace sks {
inline float ramp(float v,float onset,float full){return std::clamp((v-onset)/(full-onset),0.f,1.f);}

// Input channels retain their saved IDs and user calibration. Composite outputs
// are separate sources so old three- and 23-channel profiles keep their meaning.
inline void composeShinano(RawFace& out,const FaceValues& w){
    auto& ok=out.valid;
    for(int side=0;side<2;++side){
        bool l=side==0;
        auto blink=l?BlinkL:BlinkR,smile=l?SmileL:SmileR,outer=l?BrowUpL:BrowUpR,inner=l?InnerUpL:InnerUpR;
        const auto& d=out.detail[side];
        float wide=NAN;
        if(std::isfinite(d.upper)&&std::isfinite(d.lower)){
            wide=ramp(d.upper-d.lower,.085f,.52f);out.set(l?EyeWideL:EyeWideR,wide);
        }
        if(ok[blink]){
            float b=w[blink],remaining=b;
            if(ok[smile]&&std::isfinite(d.cheekUp)){
                float joy=b*std::min(w[smile],ramp(d.cheekUp,.025f,.27f));
                out.set(l?JoyL:JoyR,joy);remaining-=joy*.90f;
            }
            // Dominant lid excursions on pl106: tight/half/joy carry about
            // 25%, 19%, 90% of the closed-lid displacement respectively.
            if(std::isfinite(d.lower)){
                float tight=std::min(remaining/.25f,ramp(d.lower,.025f,.23f)*(1-b));
                out.set(l?SquintL:SquintR,tight);remaining-=tight*.25f;
            }
            if(std::isfinite(d.upper)){
                float half=std::min(std::max(0.f,remaining)/.19f,ramp(-d.upper,.08f,.48f)*4*b*(1-b));
                out.set(l?HalfL:HalfR,half);remaining-=half*.19f;
            }
            out.set(l?ShutL:ShutR,std::clamp(remaining,0.f,1.f));
        }
        if(ok[outer]){
            float lift=std::max(w[outer],ok[inner]?.5f*w[inner]:0.f);
            float surprised=std::isfinite(wide)?std::min(wide,lift):0.f;
            if(std::isfinite(wide))out.set(l?BrowSurpL:BrowSurpR,surprised);
            out.set(l?LiftL:LiftR,lift-.5f*surprised);
        }
        if(std::isfinite(d.cheekOut))out.set(l?PuffL:PuffR,ramp(d.cheekOut,.035f,.35f));
        if(ok[Open]&&std::isfinite(d.lipPress))
            out.set(l?PressL:PressR,ramp(d.lipPress,.035f,.30f)*(1-w[Open]));
    }

    // A/U/O/I/E describe visible lip geometry. The opening budget is shared
    // with the round and stretched poses; preserve independent corner asymmetry.
    const bool width=ok[WideL]&&ok[WideR],narrow=ok[NarrowL]&&ok[NarrowR];
    const float jaw=ok[Open]?w[Open]:0.f;
    float round=0.f,spread=0.f;
    if(narrow&&ok[Open]){
        round=std::min(w[NarrowL],w[NarrowR]);
        float forward=.5f*(out.detail[0].lipForward+out.detail[1].lipForward);
        if(std::isfinite(forward))round*=.65f+.35f*ramp(forward,0.f,.27f);
        out.set(U,round*(1-jaw));out.set(O,round*jaw);
    }
    if(width&&ok[Open]){
        spread=std::min(w[WideL],w[WideR])*(1-round);
        out.set(IShape,spread*(1-jaw));out.set(E,spread*jaw);
    }
    if(ok[Open])out.set(A,jaw*std::max(0.f,1-round-spread));
    if(ok[WideL])out.set(StretchL,std::max(0.f,w[WideL]-spread));
    if(ok[WideR])out.set(StretchR,std::max(0.f,w[WideR]-spread));
    if(ok[NarrowL])out.set(PurseL,std::max(0.f,w[NarrowL]-round));
    if(ok[NarrowR])out.set(PurseR,std::max(0.f,w[NarrowR]-round));
}
}
