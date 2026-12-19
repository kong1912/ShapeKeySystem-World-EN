#pragma once
#include "信浓表情组合.hpp"
#include "面板方案.hpp"

namespace sks {
inline void deriveSignals(RawFace& raw,const FaceValues& w){
    composeShinano(raw,w);
    for(int side=0;side<2;++side){
        const auto narrow=side?NarrowR:NarrowL,smile=side?SmileR:SmileL;
        if(raw.valid[narrow]&&raw.valid[Open]){
            const float round=w[narrow],jaw=w[Open];
            raw.set(side?FunnelR:FunnelL,round*jaw);
            raw.set(side?PuckerR:PuckerL,round*(1.f-jaw));
        }
        if(raw.valid[smile]&&std::isfinite(raw.detail[side].cheekUp))
            raw.set(side?MinorSmileR:MinorSmileL,w[smile]*faceWeight(raw.detail[side].cheekUp,.025f,.27f));
    }
}
// The corrected domain drives all automatic consumers. Explicit ranges
// were authored against uncorrected measurements, including composite axes.
inline void automaticSignals(RawFace& raw,const RawFace* original,const Profile& profile,
                             const Control& config,InputPose& input,Weights& w){
    RawFace legacy;
    const bool separate=original&&!config.signals.empty();
    if(separate){
        legacy=*original;
        FaceValues old{};
        for(int i=0;i<BrowSurpL;++i)if(legacy.valid[i])
            old[i]=defaultSignalWeight(i,legacy.value[i]);
        for(const auto& b:config.signals)if(b.channel<BrowSurpL&&legacy.valid[b.channel])
            old[b.channel]=faceWeight(legacy.value[b.channel],b.zero,b.full);
        deriveSignals(legacy,old);
    }
    auto normalize=[&](int begin,int end){
        for(int i=begin;i<end;++i)if(raw.valid[i]){
            auto v=defaultSignalWeight(i,raw.value[i]);
            input.signals[i]=(i==BlinkL||i==BlinkR)?blinkResponse(v,profile.blinkPercent()):v;
        }
        const auto& units=separate?legacy:raw;
        for(const auto& b:config.signals)if(int(b.channel)>=begin&&int(b.channel)<end){
            if(!units.valid[b.channel]){
                raw.valid.reset(b.channel);input.signals[b.channel]=0;continue;
            }
            float weight=faceWeight(units.value[b.channel],b.zero,b.full);
            raw.valid.set(b.channel);
            input.signals[b.channel]=weight;
            if(!config.manual.contains(b.name)){
                w[b.name]=weight;input.automatic[b.name]=int(b.channel);
            }
        }
    };
    normalize(0,BrowSurpL);
    deriveSignals(raw,input.signals);
    normalize(BrowSurpL,SignalCount);
    input.available=raw.valid;
}
}
