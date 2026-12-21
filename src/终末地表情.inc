// Endfield extends the ARKit mapping. Never take over ef_O or the extra
// ef_Eye shapes: their authored rest values and explicit controls still apply.
enum : int { efA=114,efE,efI,efU,efSmileL,efSmileR,efFrownL,efFrownR,efSneerL,efSneerR,
             efPuff,efPuffL,efPuffR,efSquintL,efSquintR,efWideL,efWideR,efCheekL,efCheekR };
inline bool endfieldReady(int f,const FaceMask& ok){
    if(f<efA||f>efCheekR)return false;
    if(f<=efU)return ok[Open]&&(f==efA||((ok[WideL]||ok[WideR])&&f!=efU)||
        (f==efU&&(ok[FunnelL]||ok[FunnelR]||ok[PuckerL]||ok[PuckerR])));
    if(f==efPuff)return ok[PuffL]||ok[PuffR];
    if(f<=efSneerR){
        constexpr int pairs[]={SmileL,FrownL,SneerL};
        return ok[pairs[(f-efSmileL)/2]+(f-efSmileL)%2];
    }
    constexpr int pairs[]={PuffL,SquintL,EyeWideL,CheekLiftL};
    return ok[pairs[(f-efPuffL)/2]+(f-efPuffL)%2];
}
inline float endfieldValue(int f,const FaceValues& s){
    if(f<efA||f>efCheekR)return 0;
    auto avg=[&](int i){return .5f*(s[i]+s[i+1]);};
    if(f>=efSquintL){
        int side=(f-efSquintL)%2;
        const float open=1-s[BlinkL+side];
        if(f>=efCheekL)return s[CheekLiftL+side]*open;
        if(f>=efWideL)return std::min(s[EyeWideL+side]*open,1.2f*(1-avg(InnerUpL)));
        return s[SquintL+side]*open;
    }
    // Wide is the total native stretch, before Shinano's vowel decomposition.
    const float jaw=s[Open],stretch=avg(WideL),round=std::max(avg(FunnelL),avg(PuckerL));
    const float i=stretch*(1-jaw),u=std::min(.9f*round*(1-stretch),std::max(0.f,1-jaw-i));
    if(f==efA)return jaw*(1-stretch);
    if(f==efE)return jaw*stretch;
    if(f==efI)return i;
    if(f==efU)return u;
    float room=std::max(0.f,1-jaw-i-u);
    auto pair=[&](int channel,int minor=-1){
        float peak=0;
        for(int j=0;j<2;j++)peak=std::max(peak,s[channel+j]+(minor<0?0.f:.5f*s[minor+j]));
        room=std::max(0.f,room-peak);
    };
    if(f<=efSmileR)return std::min(room,s[SmileL+f-efSmileL]+.5f*s[MinorSmileL+f-efSmileL]);
    pair(SmileL,MinorSmileL);
    if(f<=efFrownR)return std::min(room,s[FrownL+f-efFrownL]);
    pair(FrownL);
    const float limit=std::min(room,std::max(0.f,.6f-.7f*u));
    if(f<=efSneerR)return std::min(limit,s[SneerL+f-efSneerL]);
    room-=std::min(limit,std::max(s[SneerL],s[SneerR]));
    return std::min(room,f==efPuff?avg(PuffL):s[PuffL+f-efPuffL]);
}
