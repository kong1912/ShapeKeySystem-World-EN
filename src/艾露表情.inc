    // Only entered for the two complete 421810 Otomo layouts. These are
    // physical distances in the source head frame. A numeric overlap with
    // a human joint does not imply the same function or units.
    float jawPitch()const{
        float v[3]{};
        return eyeDirection(399,4,v)?std::atan2(-v[1],v[2]):NAN;
    }
    void measureOtomo(RawFace& r,bool changed){
        auto xy=[&](unsigned id,unsigned axis){return position(id,4,axis);};
        auto y=[&](unsigned id){return xy(id,1);};
        auto x=[&](unsigned id){return xy(id,0);};
        float l=y(323)-y(330),right=y(343)-y(350);
        float jaw=npcScale.mandible(jawPitch(),y(399));
        const bool single=npcRig.count==68; // verified: no 352, scarred right eye
        npcScale.adapt(l,right,jaw,changed);
        // Project the working eye onto both target lids. A permanently
        // scarred source eyelid is anatomy, not a second blink signal.
        if(single)right=l*(signalSpecs[BlinkR].zero/signalSpecs[BlinkL].zero);
        r.set(BlinkL,l);r.set(BlinkR,right);r.set(Open,jaw);
        float a[3],b[3];
        if(eyeDirection(332,4,a)){
            if(single)gaze(r,a,a);
            else if(eyeDirection(352,4,b))gaze(r,a,b);
        }
        calibration.advance(r,changed);
        // Some Otomo keep their eyes shut throughout an entire interaction.
        // For them, learn the secondary controls only from repeated calm-jaw
        // observations. Never use that pose to redefine an open eyelid.
        if(changed&&!single&&calibration.credible<61&&l<.32f&&right<.32f&&jaw<=.49f){
            if(npcScale.quietLids<80)++npcScale.quietLids;
            if(npcScale.quietLids==80&&(!calibration.credible||npcScale.squintReference)){
                ++calibration.credible;calibration.take=true;npcScale.squintReference=true;
            }
        }else if(changed&&!npcScale.squintReference&&(l>=.32f||right>=.32f))npcScale.quietLids=0;
        calibration.settling|=npcScale.moving();
        axes([&](auto& axis){axis.begin(calibration);});
        for(int side=0;side<2;++side){
            const bool left=side==0;
            const float sign=left?1.f:-1.f;
            auto corner=left?367u:371u;
            auto outer=left?301u:306u;
            auto inner=left?302u:305u;
            auto top=(left||single)?323u:343u;
            auto low=(left||single)?330u:350u;
            auto cheek=left?309u:314u;
            auto* axis=neutral.data()+side*5;
            // Normalize distances by the actor's actual eye and mouth width.
            float scale=.60f*npcScale.scale;
            axis[0].measure(r,y(outer)*scale,left?BrowUpL:BrowUpR,left?BrowDownL:BrowDownR);
            axis[1].measure(r,(y(inner)-y(outer))*scale,left?InnerUpL:InnerUpR,left?InnerDownL:InnerDownR);
            axis[2].measure(r,y(corner)*scale,left?SmileL:SmileR,left?FrownL:FrownR);
            axis[3].measure(r,(x(corner)-x(369))*sign*scale,left?WideL:WideR,left?NarrowL:NarrowR);
            axis[4].measure(r,(x(304)-x(inner))*sign*scale,left?BringL:BringR);
            auto& detail=r.detail[side];auto& base=expressionNeutral[side];
            float lid=1.4f/std::clamp((left||single)?npcScale.left.value:npcScale.right.value,1.5f,5.f);
            detail.upper=base[0].centered(y(top))*lid;
            detail.lower=base[1].centered(y(low))*lid;
            detail.cheekUp=base[2].centered(y(cheek))*scale;
            detail.cheekOut=base[3].centered(sign*x(cheek))*scale;
            detail.lipPress=-base[4].centered(y(left?368:370)-y(left?402:406))*scale;
            detail.lipForward=base[5].centered(xy(left?368:370,2))*scale;
            r.set(left?CheekLiftL:CheekLiftR,detail.cheekUp);
            r.set(left?CheekInL:CheekInR,-detail.cheekOut);
            r.set(left?LidLiftL:LidLiftR,detail.lower);
            eyeSignals(r,left,(left||single)?332:352,4);
        }
    }
